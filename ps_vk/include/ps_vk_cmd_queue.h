#pragma once
/*
 * ps_vk_cmd_queue.h — Double-buffered SPSC Command Packet Queue for Wave 2.
 *
 * Moves Vulkan command recording (vkCmdBind*, vkCmdPush*, vkCmdDraw*) off the
 * game thread onto a dedicated pinned worker thread (second-fastest big core),
 * overlapping game simulation with GPU command recording:
 *   frame_time = max(game_cpu, record_cpu, gpu_time)
 *
 * Controlled at runtime via rt_cfg.txt: cmd_queue=0 (sync) / cmd_queue=1 (worker).
 * Zero allocations on the hot enqueue path. All packet payloads are 8-byte aligned PODs.
 */

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

namespace ps_vk {

enum class CmdType : uint16_t {
    Nop = 0,
    BindPipeline,
    SetViewport,
    SetScissor,
    SetStencilRef,
    SetBlendConstants,
    SetDepthBias,
    BindVertexBuffer,
    BindIndexBuffer,
    BindDescUbo,
    BindDescSet1,
    PushConstants,
    Draw,
    DrawIndexed,
    BeginRenderPass,
    EndRenderPass,
    ImageBarrier,
    WriteTimestamp,
    FlushChunk,
};

struct alignas(8) CmdHeader {
    uint16_t type;
    uint16_t size; /* payload bytes following header (8-byte aligned) */
    uint32_t tag;  /* optional slot/frame tag */
};
static_assert(sizeof(CmdHeader) == 8, "CmdHeader must be 8 bytes");

struct CmdBindPipePayload {
    uint64_t pipeline;
};

struct CmdViewportPayload {
    float x, y, w, h, min_d, max_d;
};

struct CmdScissorPayload {
    int32_t  x, y;
    uint32_t w, h;
};

struct CmdU32Payload {
    uint32_t val;
};

struct CmdBlendConstPayload {
    float rgba[4];
};

struct CmdDepthBiasPayload {
    float constant_factor;
    float clamp;
    float slope_factor;
};

struct CmdBindVbPayload {
    uint32_t slot;
    uint32_t _pad;
    uint64_t buffer;
    uint64_t offset;
};

struct CmdBindIbPayload {
    uint64_t buffer;
    uint64_t offset;
    uint32_t index_type;
    uint32_t _pad;
};

struct CmdDrawPayload {
    uint32_t vertex_count;
    uint32_t instance_count;
    uint32_t first_vertex;
    uint32_t first_instance;
};

struct CmdDrawIndexedPayload {
    uint32_t index_count;
    uint32_t instance_count;
    uint32_t first_index;
    int32_t  vertex_offset;
    uint32_t first_instance;
    uint32_t _pad;
};

struct CmdBindDescUboPayload {
    uint64_t buffer;
    uint32_t vs_off;
    uint32_t vs_size;
    uint32_t ps_off;
    uint32_t ps_size;
};

struct CmdBindDescSet1Payload {
    uint64_t desc_set;
};

struct CmdPushConstPayload {
    uint32_t offset;
    uint32_t size;
    uint32_t stages;
    uint32_t _pad;
    /* followed by `size` raw bytes */
};

struct CmdBeginRpPayload {
    uint64_t render_pass;
    uint64_t framebuffer;
    int32_t  x;
    int32_t  y;
    uint32_t w;
    uint32_t h;
    uint32_t clear_count;
    /* Foundation metadata for future LOAD_OP_DONT_CARE / empty-RP / MSAA pass analysis */
    uint8_t  load_c;
    uint8_t  load_d;
    uint8_t  store_c;
    uint8_t  store_d;
    uint32_t clear_bits[5][4];
};

struct CmdImageBarrierPayload {
    uint64_t image;
    uint32_t aspect;
    uint32_t old_layout;
    uint32_t new_layout;
    uint32_t base_mip;
    uint32_t mip_count;
    uint32_t base_layer;
    uint32_t layer_count;
    uint32_t _pad;
};

struct CmdTimestampPayload {
    uint32_t query;
    uint32_t stage;
};

using CmdReplayFn = void (*)(const CmdHeader& hdr, const void* payload, void* user);

class CmdPacketQueue {
public:
    static constexpr uint32_t kNumSlots = 4;
    static constexpr size_t   kSlotBytes = 1024u * 1024u; /* 1 MB flat arena per in-flight slot */

    CmdPacketQueue() = default;
    ~CmdPacketQueue();

    CmdPacketQueue(const CmdPacketQueue&) = delete;
    CmdPacketQueue& operator=(const CmdPacketQueue&) = delete;

    /* Starts the pinned worker thread. Safe to call once; idempotent if already started. */
    void start(CmdReplayFn replay_fn, void* user);
    void stop();

    bool is_running() const { return running_.load(std::memory_order_acquire); }

    /* Reserve space for a packet in the producer's active slot.
     * Automatically submits the slot if full (zero heap growth). */
    void* enqueue_raw(CmdType type, uint32_t payload_bytes, uint32_t tag = 0);

    template <typename T>
    inline bool enqueue(CmdType type, const T& payload, uint32_t tag = 0) {
        void* p = enqueue_raw(type, uint32_t(sizeof(T)), tag);
        if (!p) return false;
        *static_cast<T*>(p) = payload;
        return true;
    }

    /* Hand off the current producer slot to the worker thread without waiting. */
    void commit();

    /* Hand off current slot and block until the worker has replayed all committed packets. */
    void flush_and_wait();

    uint64_t packets_enqueued() const { return enqueued_.load(std::memory_order_relaxed); }
    uint64_t packets_replayed() const { return replayed_.load(std::memory_order_relaxed); }
    uint64_t commits() const { return commits_.load(std::memory_order_relaxed); }

private:
    struct Slot {
        std::vector<uint8_t> data;
        size_t               used = 0;
        uint32_t             pkt_count = 0;
        bool                 ready = false;
    };

    void worker_loop();
    void pin_worker_to_big_core();
    void submit_active_slot_locked();

    Slot slots_[kNumSlots]{};
    uint32_t prod_idx_ = 0;
    uint32_t cons_idx_ = 0;

    CmdReplayFn replay_fn_ = nullptr;
    void*       user_ = nullptr;

    std::mutex              mu_;
    std::condition_variable cv_worker_;
    std::condition_variable cv_prod_;
    std::thread             worker_;
    std::atomic<bool>       running_{false};
    bool                    stop_req_ = false;
    uint64_t                seq_submitted_ = 0;
    uint64_t                seq_done_ = 0;

    std::atomic<uint64_t>   enqueued_{0};
    std::atomic<uint64_t>   replayed_{0};
    std::atomic<uint64_t>   commits_{0};
};

} // namespace ps_vk
