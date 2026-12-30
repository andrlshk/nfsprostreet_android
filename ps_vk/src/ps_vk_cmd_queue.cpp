#include "ps_vk_cmd_queue.h"

#include <android/log.h>
#include <cstdio>
#include <cstring>
#include <pthread.h>
#include <sched.h>

namespace ps_vk {

static inline size_t align8(size_t v) {
    return (v + 7u) & ~size_t(7u);
}

CmdPacketQueue::~CmdPacketQueue() {
    stop();
}

void CmdPacketQueue::pin_worker_to_big_core() {
    /* Pick the second-fastest CPU core so the worker stays on a big A77/A78 core
     * without fighting the main game thread on the prime core. */
    struct CoreFreq { int cpu; long freq; };
    CoreFreq cores[16]{};
    int n = 0;
    for (int i = 0; i < 16; ++i) {
        char path[96];
        std::snprintf(path, sizeof(path),
                      "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", i);
        FILE* f = std::fopen(path, "r");
        if (!f) break;
        long khz = 0;
        if (std::fscanf(f, "%ld", &khz) == 1 && khz > 0) {
            cores[n++] = {i, khz};
        }
        std::fclose(f);
    }
    if (n < 2) return;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (cores[j].freq > cores[i].freq) {
                CoreFreq tmp = cores[i];
                cores[i] = cores[j];
                cores[j] = tmp;
            }
        }
    }
    const int target_cpu = cores[1].cpu;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(target_cpu, &set);
    const int rc = sched_setaffinity(0, sizeof(set), &set);
    __android_log_print(ANDROID_LOG_INFO, "ps_vk",
                        "cmd_queue: worker pinned cpu=%d (freq=%ld kHz, rc=%d)",
                        target_cpu, cores[1].freq, rc);
}

void CmdPacketQueue::start(CmdReplayFn replay_fn, void* user) {
    if (running_.load(std::memory_order_acquire)) return;
    if (!replay_fn) return;
    replay_fn_ = replay_fn;
    user_ = user;
    for (uint32_t i = 0; i < kNumSlots; ++i) {
        slots_[i].data.resize(kSlotBytes);
        slots_[i].used = 0;
        slots_[i].pkt_count = 0;
        slots_[i].ready = false;
    }
    prod_idx_ = 0;
    cons_idx_ = 0;
    stop_req_ = false;
    seq_submitted_ = 0;
    seq_done_ = 0;
    running_.store(true, std::memory_order_release);
    worker_ = std::thread(&CmdPacketQueue::worker_loop, this);
}

void CmdPacketQueue::stop() {
    if (!running_.load(std::memory_order_acquire)) return;
    {
        std::lock_guard<std::mutex> lk(mu_);
        if (slots_[prod_idx_].used > 0) {
            submit_active_slot_locked();
        }
        stop_req_ = true;
    }
    cv_worker_.notify_all();
    if (worker_.joinable()) worker_.join();
    running_.store(false, std::memory_order_release);
}

void CmdPacketQueue::submit_active_slot_locked() {
    Slot& s = slots_[prod_idx_];
    if (s.used == 0) return;
    s.ready = true;
    ++seq_submitted_;
    commits_.fetch_add(1, std::memory_order_relaxed);
    prod_idx_ = (prod_idx_ + 1u) % kNumSlots;
}

void* CmdPacketQueue::enqueue_raw(CmdType type, uint32_t payload_bytes, uint32_t tag) {
    if (!running_.load(std::memory_order_acquire)) return nullptr;
    const size_t aligned_pay = align8(payload_bytes);
    const size_t total = sizeof(CmdHeader) + aligned_pay;
    if (total > kSlotBytes) return nullptr;

    Slot* cur = &slots_[prod_idx_];
    if (cur->used + total > kSlotBytes) {
        std::unique_lock<std::mutex> lk(mu_);
        submit_active_slot_locked();
        cv_worker_.notify_one();
        cv_prod_.wait(lk, [&]() { return !slots_[prod_idx_].ready || stop_req_; });
        if (stop_req_) return nullptr;
        cur = &slots_[prod_idx_];
    }

    auto* hdr = reinterpret_cast<CmdHeader*>(cur->data.data() + cur->used);
    hdr->type = uint16_t(type);
    hdr->size = uint16_t(aligned_pay);
    hdr->tag = tag;
    void* payload = cur->data.data() + cur->used + sizeof(CmdHeader);
    cur->used += total;
    ++cur->pkt_count;
    enqueued_.fetch_add(1, std::memory_order_relaxed);
    return payload;
}

void CmdPacketQueue::commit() {
    if (!running_.load(std::memory_order_acquire)) return;
    {
        std::unique_lock<std::mutex> lk(mu_);
        if (slots_[prod_idx_].used > 0) {
            submit_active_slot_locked();
        }
        cv_worker_.notify_one();
        /* Ensure the next producer slot is free before returning. */
        cv_prod_.wait(lk, [&]() { return !slots_[prod_idx_].ready || stop_req_; });
    }
}

void CmdPacketQueue::flush_and_wait() {
    if (!running_.load(std::memory_order_acquire)) return;
    std::unique_lock<std::mutex> lk(mu_);
    if (slots_[prod_idx_].used > 0) {
        submit_active_slot_locked();
    }
    const uint64_t target = seq_submitted_;
    cv_worker_.notify_one();
    cv_prod_.wait(lk, [&]() { return seq_done_ >= target || stop_req_; });
}

void CmdPacketQueue::worker_loop() {
    pthread_setname_np(pthread_self(), "ps_vk_worker");
    pin_worker_to_big_core();

    for (;;) {
        Slot* s = nullptr;
        {
            std::unique_lock<std::mutex> lk(mu_);
            cv_worker_.wait(lk, [&]() { return slots_[cons_idx_].ready || stop_req_; });
            if (!slots_[cons_idx_].ready) {
                if (stop_req_) break;
                continue;
            }
            s = &slots_[cons_idx_];
        }

        size_t off = 0;
        const size_t end = s->used;
        uint64_t count = 0;
        while (off + sizeof(CmdHeader) <= end) {
            const auto* hdr = reinterpret_cast<const CmdHeader*>(s->data.data() + off);
            const void* payload = s->data.data() + off + sizeof(CmdHeader);
            if (replay_fn_) {
                replay_fn_(*hdr, payload, user_);
            }
            off += sizeof(CmdHeader) + hdr->size;
            ++count;
        }
        replayed_.fetch_add(count, std::memory_order_relaxed);

        {
            std::lock_guard<std::mutex> lk(mu_);
            s->used = 0;
            s->pkt_count = 0;
            s->ready = false;
            cons_idx_ = (cons_idx_ + 1u) % kNumSlots;
            ++seq_done_;
        }
        cv_prod_.notify_all();
    }
}

} // namespace ps_vk
