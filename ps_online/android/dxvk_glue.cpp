/* C/C++ bridge between ps_online (C, pure AOT ARM64) and android_cpp/d3d9_bridge.cpp (DXVK Vulkan). */
#include "d3d9_bridge.h"
#include "ps_vk_d3d9_router.h"
#include <android/log.h>
#include <android/native_window.h>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dlfcn.h>
#include <mutex>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdexcept>
#include <sys/stat.h>
#include <thread>
#include <ucontext.h>
#include <vulkan/vulkan.h>

extern "C" void dxvkAndroidSetInstanceProcAddr(PFN_vkGetInstanceProcAddr entry);
extern "C" void dxvk_set_tbdr_bar(int en);
extern "C" void dxvk_set_rp_prof(int en);
extern "C" void dxvk_set_fg_on(int en);
extern "C" void dxvk_set_fg_merge(int en);
extern "C" void dxvk_set_rp_draw_dump(int en);
extern "C" void dxvk_set_rp_draw_ts(int en);
extern "C" void dxvk_set_rp_vpos_dump(int en);
extern "C" void dxvk_set_d3d9_nomut(int en);
extern "C" void dxvk_set_force_wmf(int en);
extern "C" void dxvk_take_rp_stats(uint64_t out[10]);
extern "C" void dxvk_take_fg_stats(uint64_t out[17]);
extern "C" int dxvk_take_rp_prof_report(char *buf, int cap);
extern "C" void ps_arm_fec_watch(int en);
extern "C" void ps_rearm_fec_watch(void);

extern "C" {
#include "rt.h"
void plat_fatal_log(const char *msg);
AAssetManager *plat_get_asset_manager(void);
void ps_reg_set_res(uint32_t w, uint32_t h);
void ps_reg_set_res_default(uint32_t w, uint32_t h);
double ps_get_rel_ar(void);
void gfx_prefs_tick(long frame);
bool d3d9_bridge_try_fast_state(uint32_t method, const uint32_t *args, uint32_t *out_argc);
void ps_d3d9_fill_volume_tex_1x1(uint32_t addr, uint32_t argb);
int ps_d3d9_upload_volume_dds(uint32_t d3d9_dev_addr, const uint8_t *dds, uint32_t len, uint32_t *out_tex);
}

static PFN_vkGetInstanceProcAddr g_vk_entry = nullptr;
static PsVkConfig g_psvk_cfg{};

static void psvk_reg_set_res_cb(int32_t w, int32_t h) {
    if (w > 0 && h > 0) ps_reg_set_res((uint32_t)w, (uint32_t)h);
    else if (w < 0 && h < 0) ps_reg_set_res_default((uint32_t)(-w), (uint32_t)(-h));
}
static float psvk_get_rel_ar_cb(void) {
    return (float)ps_get_rel_ar();
}
extern "C" void ps_touch_set_bb(int w, int h);
extern "C" int  ps_touch_get_ui(PsVkTouchBtn *out, int max_n);
static void psvk_gfx_prefs_tick_cb(void) {
    static long s_frame = 0;
    gfx_prefs_tick(++s_frame);
}

static void pin_current_thread_big(const char *role, int want_prime) {
    long maxf[16] = {};
    int ncpu = 0;
    long best = 0;
    for (int i = 0; i < 16; i++) {
        char path[96];
        snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", i);
        FILE *fp = fopen(path, "r");
        if (!fp) break;
        if (fscanf(fp, "%ld", &maxf[i]) == 1 && maxf[i] > best) best = maxf[i];
        fclose(fp);
        ncpu = i + 1;
    }
    if (ncpu <= 0 || best <= 0) return;
    cpu_set_t set;
    CPU_ZERO(&set);
    int picked = 0;
    for (int i = 0; i < ncpu; i++) {
        if (want_prime == 2 ? (maxf[i] >= best * 7 / 10) : (want_prime ? (maxf[i] == best) : (maxf[i] >= best * 7 / 10 && maxf[i] < best))) {
            CPU_SET(i, &set);
            picked++;
        }
    }
    if (!picked) {
        for (int i = 0; i < ncpu; i++) if (maxf[i] >= best * 7 / 10) { CPU_SET(i, &set); picked++; }
    }
    int rc = picked ? sched_setaffinity(0, sizeof set, &set) : -1;
    char msg[192];
    int p = snprintf(msg, sizeof msg, "affinity: %s ncpu=%d best=%ldkHz picked=%d rc=%d [", role, ncpu, best, picked, rc);
    for (int i = 0; i < ncpu && p < (int)sizeof msg - 16; i++)
        if (CPU_ISSET(i, &set)) p += snprintf(msg + p, sizeof msg - (size_t)p, "%d:%ld ", i, maxf[i] / 1000);
    snprintf(msg + p, sizeof msg - (size_t)p, "]");
    plat_fatal_log(msg);
}

static std::atomic<int> g_rt_pin_mode{2};      /* 1=Prime cpu7, 2=Big+Prime pool (default) */
static std::atomic<int> g_fps_limit{0};        /* 0=unlimited in race, else 30/45/60/90/120 */

/* --- Unified ADPF (APerformanceHintManager) + ANativeWindow_setFrameRate via safe dlsym --- */
namespace {
using FnGetPerfMgr    = void* (*)();
using FnCreateSess    = void* (*)(void*, const int32_t*, size_t, int64_t);
using FnUpdateTarget  = int   (*)(void*, int64_t);
using FnReportActual  = int   (*)(void*, int64_t);
using FnCloseSess     = void  (*)(void*);
using FnSetFrameRate  = int32_t (*)(ANativeWindow*, float, int8_t);

struct AdpfState {
    std::mutex mu;
    bool loaded = false;
    FnGetPerfMgr   get_mgr = nullptr;
    FnCreateSess   create_sess = nullptr;
    FnUpdateTarget update_target = nullptr;
    FnReportActual report_actual = nullptr;
    FnCloseSess    close_sess = nullptr;
    FnSetFrameRate set_frame_rate = nullptr;
    void* mgr = nullptr;
    void* sess = nullptr;
    int32_t main_tid = 0;
    int32_t render_tid = 0;
    int64_t target_ns = 16666667LL;
    float   last_hz = 0.0f;
    uint64_t prev_pres_ns = 0;
    bool logged = false;
};
AdpfState g_adpf;

static uint64_t mono_ns() {
    struct timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return uint64_t(ts.tv_sec) * 1000000000ull + uint64_t(ts.tv_nsec);
}

static void adpf_ensure_loaded_locked() {
    if (g_adpf.loaded) return;
    g_adpf.loaded = true;
    void* lib = dlopen("libandroid.so", RTLD_NOW);
    if (!lib) lib = RTLD_DEFAULT;
    g_adpf.get_mgr        = (FnGetPerfMgr)dlsym(lib, "APerformanceHint_getManager");
    g_adpf.create_sess    = (FnCreateSess)dlsym(lib, "APerformanceHint_createSession");
    g_adpf.update_target  = (FnUpdateTarget)dlsym(lib, "APerformanceHint_updateTargetWorkDuration");
    g_adpf.report_actual  = (FnReportActual)dlsym(lib, "APerformanceHint_reportActualWorkDuration");
    g_adpf.close_sess     = (FnCloseSess)dlsym(lib, "APerformanceHint_closeSession");
    g_adpf.set_frame_rate = (FnSetFrameRate)dlsym(lib, "ANativeWindow_setFrameRate");
    if (g_adpf.get_mgr && g_adpf.create_sess && g_adpf.update_target && g_adpf.report_actual && g_adpf.close_sess) {
        g_adpf.mgr = g_adpf.get_mgr();
    }
}

static int adpf_is_race_now() {
    if (!g_mem || !mem_is_committed(0xabb510u)) return 0;
    return MR32(0xabb510u) == 6u ? 1 : 0;
}

static float adpf_target_hz(int in_race) {
    const int lim = g_fps_limit.load(std::memory_order_relaxed);
    if (!in_race) return 60.0f;
    /* Keep ADPF target floor at 60 Hz so 30/45 FPS caps don't over-underclock on light frames. */
    if (lim > 0) return (lim < 60) ? 60.0f : float(lim);
    uint32_t hz = 60u;
    if (g_mem && mem_is_committed(0xabb510u)) {
        hz = 120u;
    }
    return float(hz);
}

static void adpf_apply_window_rate_locked(ANativeWindow* win, float hz) {
    if (!win || !g_adpf.set_frame_rate) return;
    if (g_adpf.last_hz == hz) return;
    g_adpf.set_frame_rate(win, hz, 0 /* ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT */);
    g_adpf.last_hz = hz;
}

static void adpf_sync_session_locked(ANativeWindow* win, int in_race) {
    adpf_ensure_loaded_locked();
    const float hz = adpf_target_hz(in_race);
    const int64_t t_ns = (hz > 0.0f) ? int64_t(1000000000.0 / double(hz)) : 16666667LL;
    adpf_apply_window_rate_locked(win, hz);
    if (!g_adpf.mgr) {
        if (!g_adpf.logged) {
            g_adpf.logged = true;
            char msg[160];
            snprintf(msg, sizeof msg, "adpf: api=0 setFrameRate=%d target=%.0fHz",
                     g_adpf.set_frame_rate ? 1 : 0, hz);
            plat_fatal_log(msg);
        }
        return;
    }
    if (!g_adpf.sess && g_adpf.main_tid > 0 && g_adpf.render_tid > 0) {
        int32_t tids[2] = {g_adpf.main_tid, g_adpf.render_tid};
        size_t n = (tids[0] == tids[1]) ? 1u : 2u;
        g_adpf.sess = g_adpf.create_sess(g_adpf.mgr, tids, n, t_ns);
        g_adpf.target_ns = t_ns;
        if (!g_adpf.logged) {
            g_adpf.logged = true;
            char msg[192];
            snprintf(msg, sizeof msg, "adpf: api=1 sess=%p setFrameRate=%d tids=[%d,%d] target=%lldns (%.0fHz)",
                     g_adpf.sess, g_adpf.set_frame_rate ? 1 : 0, tids[0], tids[1],
                     (long long)t_ns, hz);
            plat_fatal_log(msg);
        }
    } else if (g_adpf.sess && g_adpf.target_ns != t_ns) {
        g_adpf.update_target(g_adpf.sess, t_ns);
        g_adpf.target_ns = t_ns;
    }
}

static void adpf_register_tid(bool is_render, ANativeWindow* win) {
    const int32_t tid = (int32_t)pthread_gettid_np(pthread_self());
    std::lock_guard<std::mutex> lk(g_adpf.mu);
    if (is_render) g_adpf.render_tid = tid;
    else           g_adpf.main_tid = tid;
    adpf_sync_session_locked(win, adpf_is_race_now());
}

static void adpf_on_window(ANativeWindow* win) {
    std::lock_guard<std::mutex> lk(g_adpf.mu);
    adpf_ensure_loaded_locked();
    g_adpf.last_hz = 0.0f;
    if (win) adpf_apply_window_rate_locked(win, adpf_target_hz(adpf_is_race_now()));
}

static void adpf_on_present(ANativeWindow* win) {
    const uint64_t now = mono_ns();
    int in_race = adpf_is_race_now();
    {
        std::lock_guard<std::mutex> lk(g_adpf.mu);
        if (g_adpf.render_tid == 0) g_adpf.render_tid = (int32_t)pthread_gettid_np(pthread_self());
        adpf_sync_session_locked(win, in_race);
        if (g_adpf.sess && g_adpf.prev_pres_ns != 0 && now > g_adpf.prev_pres_ns) {
            int64_t dt = int64_t(now - g_adpf.prev_pres_ns);
            if (dt < 1000000LL) dt = 1000000LL;
            if (dt > 100000000LL) dt = 100000000LL;
            g_adpf.report_actual(g_adpf.sess, dt);
        }
        g_adpf.prev_pres_ns = now;
    }
    /* Menu is capped at 60 FPS (or fps_limit if lower). Race honors fps_limit (0 = unlimited). */
    const int lim = g_fps_limit.load(std::memory_order_relaxed);
    const int cap_hz = !in_race ? ((lim > 0 && lim < 60) ? lim : 60) : (lim > 0 ? lim : 0);
    if (cap_hz > 0) {
        static uint64_t s_next_cap_ns = 0;
        static int s_prev_cap_hz = 0;
        if (s_prev_cap_hz != cap_hz) {
            s_prev_cap_hz = cap_hz;
            s_next_cap_ns = 0;
        }
        const uint64_t period = 1000000000ull / uint64_t(cap_hz);
        const uint64_t cur = mono_ns();
        if (s_next_cap_ns == 0 || cur > s_next_cap_ns + period * 2ull) {
            s_next_cap_ns = cur + period;
        } else {
            if (cur < s_next_cap_ns) {
                uint64_t rem = s_next_cap_ns - cur;
                struct timespec req{};
                req.tv_sec = time_t(rem / 1000000000ull);
                req.tv_nsec = long(rem % 1000000000ull);
                nanosleep(&req, nullptr);
            }
            s_next_cap_ns += period;
        }
    }
}
} // namespace
static std::atomic<int> g_rt_backoff_en{1};    /* 0=busy-spin, 1=yield->sched_yield->50us */
static std::atomic<int> g_vb_noow_en{1};       /* 0=legacy flags=0, 1=monotonic D3DLOCK_NOOVERWRITE */
static std::atomic<int> g_vb_wrap_disc_en{1};  /* 0=legacy flags=0 on wrap, 1=D3DLOCK_DISCARD + full mirror flush */
static std::atomic<int> g_ast_cache_en{0};     /* 0=log+verify only, 1=enable memoization (disabled: side effects!) */
static std::atomic<int> g_sleep0_us{50};       /* 0=legacy sched_yield(), >0=progressive backoff to nanosleep(us) */
static std::atomic<int> g_bb_count{2};         /* 2=default (maxFrameLatency=3), 3=triple-buf (maxFrameLatency=4) */
static std::atomic<int> g_cube_swap_en{0};     /* 0=normal RT cube, 1=swap RT cube -> static DXT1 cube (A/B test) */
static std::atomic<int> g_cube_rgba8_en{1};    /* 1=decode DXT1 cubemaps to A8B8G8R8 (kills 5-bit banding in env/(1-env)) */
static std::atomic<int> g_re_on{1};            /* 1=native ps_render_engine.c, 0=fallback to lifted shards (A/B bisect) */
static std::atomic<int> g_sh_res{2};           /* g_ShadowEnable / opt 0x0e: 1=1024, 2=1600, 3=2048 */
static std::atomic<int> g_sh_lin{0};           /* 0=raw R32F POINT for manual 5-tap PCF, 1=upgrade POINT->LINEAR */
static std::atomic<int> g_turnip_en{0};        /* 0=system Vulkan (default), 1=load bundled Turnip Mesa 27 via libadrenotools */
static char g_vk_driver_name[128] = "";
static std::atomic<int> g_turbo_en{1};         /* 1=adrenotools_set_turbo(true), 0=default kgsl power policy */
static std::atomic<int> g_tbdr_bar_en{1};      /* 1=narrow renderpass barriers (no ALL_COMMANDS/0->0), 0=legacy */
static std::atomic<int> g_rp_prof_en{1};       /* 1=vkCmdWriteTimestamp per-pass GPU profiler, 0=off */
static std::atomic<int> g_fg_on{1};            /* 1=secondary-CB frame-graph w/ real storeOp DONT_CARE, 0=legacy */
static std::atomic<int> g_fg_merge{1};         /* 1=per-frame coalesce/subpass-merge inside FG, 0=off */
static std::atomic<int> g_watch_fec_en{1};     /* 1=4KB mprotect(PROT_READ) write-watch on 0x00fec280, 0=off */
static std::atomic<int> g_rp_draw_dump_en{1};  /* 1=per-draw dump for #17/#18/#25/#27 in sampled rp_prof frame */
static std::atomic<int> g_rp_draw_ts_en{0};    /* 0=off by default (bisect DEVICE_LOST), 1=per-draw tailPool timestamps */
static std::atomic<int> g_rp_vpos_dump_en{1};  /* 1=CPU shadow VB/IB for idx=6x1 geometry in menu/pause (no tailPool) */
static std::atomic<int> g_d3d9_nomut_en{0};    /* 1=skip MUTABLE_FORMAT on D3DUSAGE_RENDERTARGET (UBWC A/B) */
static std::atomic<int> g_fix_aa_m24{1};       /* 1=restore 0xaaaaaaaa m24 from m158 on root / recompute child in sub_0043a6c0 */
static std::atomic<int> g_force_wmf{0};        /* 1=upgrade FS_f5f2e95b5f3a colorWriteMask 0x7 -> 0xf (A/B test) */
static std::atomic<int> g_no_fx_cache{0};      /* 1=bypass d3dx_effect & d3d9_bridge redundant-state caches (A/B test) */
static std::atomic<int> g_fx_saverestore{1};   /* 1=full Begin/End save/restore stack in d3dx_effect.c (0=rollback) */
static std::atomic<int> g_fix_allz_bone{1};    /* 1=sanitize all_zero_3x3 bones in camBlendMatrices (0=rollback) */
static char g_tu_debug[96] = "0";              /* v0.10.9 proved UBWC ON for all RTs; 0=unset to avoid log spam */
static std::atomic<uint32_t> g_rt_idle_cnt{0};
static uint32_t g_rt_idle_streak = 0;

static pthread_mutex_t g_audio_q_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_audio_q_cv = PTHREAD_COND_INITIALIZER;
static int g_audio_in_tick = 0;
static int g_audio_quiesce = 0;
static thread_local int t_in_audio_tick = 0;
static uint32_t g_audio_quiesce_cnt = 0;

extern "C" void ps_audio_tick_enter(void) {
    if (t_in_audio_tick) return;
    pthread_mutex_lock(&g_audio_q_mtx);
    while (g_audio_quiesce) pthread_cond_wait(&g_audio_q_cv, &g_audio_q_mtx);
    ++g_audio_in_tick;
    t_in_audio_tick = 1;
    pthread_mutex_unlock(&g_audio_q_mtx);
}
extern "C" void ps_audio_tick_leave(void) {
    if (!t_in_audio_tick) return;
    pthread_mutex_lock(&g_audio_q_mtx);
    t_in_audio_tick = 0;
    if (g_audio_in_tick > 0 && --g_audio_in_tick == 0) pthread_cond_broadcast(&g_audio_q_cv);
    pthread_mutex_unlock(&g_audio_q_mtx);
}
extern "C" int ps_audio_quiesce_enter(void) {
    if (t_in_audio_tick) return 0; /* avoid self-deadlock if called from AudioThread */
    pthread_mutex_lock(&g_audio_q_mtx);
    ++g_audio_quiesce;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_nsec += 100000000L; /* 100 ms safety timeout */
    if (ts.tv_nsec >= 1000000000L) { ts.tv_sec += 1; ts.tv_nsec -= 1000000000L; }
    int timed_out = 0;
    while (g_audio_in_tick > 0) {
        if (pthread_cond_timedwait(&g_audio_q_cv, &g_audio_q_mtx, &ts) == ETIMEDOUT) { timed_out = 1; break; }
    }
    uint32_t qc = ++g_audio_quiesce_cnt;
    pthread_mutex_unlock(&g_audio_q_mtx);
    if (qc <= 16 || timed_out) {
        char msg[128];
        snprintf(msg, sizeof msg, "audio_quiesce: enter #%u timeout=%d in_tick=%d", qc, timed_out, g_audio_in_tick);
        plat_fatal_log(msg);
    }
    return 1;
}
extern "C" void ps_audio_quiesce_leave(int token) {
    if (!token) return;
    pthread_mutex_lock(&g_audio_q_mtx);
    if (g_audio_quiesce > 0 && --g_audio_quiesce == 0) pthread_cond_broadcast(&g_audio_q_cv);
    pthread_mutex_unlock(&g_audio_q_mtx);
}

static pthread_mutex_t g_job_q_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_job_q_cv = PTHREAD_COND_INITIALIZER;
static int g_job_in_tick = 0;
static int g_job_quiesce = 0;
static thread_local int t_in_job_tick = 0;
static uint32_t g_job_quiesce_cnt = 0;

extern "C" void ps_job_tick_enter(void) {
    if (t_in_job_tick) return;
    pthread_mutex_lock(&g_job_q_mtx);
    while (g_job_quiesce) pthread_cond_wait(&g_job_q_cv, &g_job_q_mtx);
    ++g_job_in_tick;
    t_in_job_tick = 1;
    pthread_mutex_unlock(&g_job_q_mtx);
}
extern "C" void ps_job_tick_leave(void) {
    if (!t_in_job_tick) return;
    pthread_mutex_lock(&g_job_q_mtx);
    t_in_job_tick = 0;
    if (g_job_in_tick > 0 && --g_job_in_tick == 0) pthread_cond_broadcast(&g_job_q_cv);
    pthread_mutex_unlock(&g_job_q_mtx);
}
extern "C" int ps_job_quiesce_enter(void) {
    if (t_in_job_tick) return 0;
    pthread_mutex_lock(&g_job_q_mtx);
    ++g_job_quiesce;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_nsec += 100000000L;
    if (ts.tv_nsec >= 1000000000L) { ts.tv_sec += 1; ts.tv_nsec -= 1000000000L; }
    int timed_out = 0;
    while (g_job_in_tick > 0) {
        if (pthread_cond_timedwait(&g_job_q_cv, &g_job_q_mtx, &ts) == ETIMEDOUT) { timed_out = 1; break; }
    }
    uint32_t qc = ++g_job_quiesce_cnt;
    pthread_mutex_unlock(&g_job_q_mtx);
    if (qc <= 16 || timed_out) {
        char msg[128];
        snprintf(msg, sizeof msg, "job_quiesce: enter #%u timeout=%d in_tick=%d", qc, timed_out, g_job_in_tick);
        plat_fatal_log(msg);
    }
    return 1;
}
extern "C" void ps_job_quiesce_leave(int token) {
    if (!token) return;
    pthread_mutex_lock(&g_job_q_mtx);
    if (g_job_quiesce > 0 && --g_job_quiesce == 0) pthread_cond_broadcast(&g_job_q_cv);
    pthread_mutex_unlock(&g_job_q_mtx);
}

static void load_rt_cfg_once(void) {
    static int loaded = 0;
    if (loaded) return;
    loaded = 1;
    ps_vk_default_config(&g_psvk_cfg);
    ps_vk_parse_cfg_file("/storage/emulated/0/nfsps/rt_cfg.txt", &g_psvk_cfg);
    FILE *fp = fopen("/storage/emulated/0/nfsps/rt_cfg.txt", "r");
    if (fp) {
        char line[128];
        while (fgets(line, sizeof line, fp)) {
            int v = 0;
            if (sscanf(line, "rt_pin=%d", &v) == 1 && (v == 1 || v == 2))
                g_rt_pin_mode.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "fps_limit=%d", &v) == 1 && (v == 0 || (v >= 15 && v <= 240)))
                g_fps_limit.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "rt_backoff=%d", &v) == 1 && (v == 0 || v == 1))
                g_rt_backoff_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "vb_noow=%d", &v) == 1 && (v == 0 || v == 1))
                g_vb_noow_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "vb_wrap_disc=%d", &v) == 1 && (v == 0 || v == 1))
                g_vb_wrap_disc_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "ast_cache=%d", &v) == 1 && (v == 0 || v == 1))
                g_ast_cache_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "sleep0_us=%d", &v) == 1 && v >= 0 && v <= 1000)
                g_sleep0_us.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "bb_count=%d", &v) == 1 && (v == 2 || v == 3))
                g_bb_count.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "cube_swap=%d", &v) == 1 && (v == 0 || v == 1))
                g_cube_swap_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "cube_rgba8=%d", &v) == 1 && (v == 0 || v == 1))
                g_cube_rgba8_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "re_on=%d", &v) == 1 && (v == 0 || v == 1))
                g_re_on.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "sh_res=%d", &v) == 1 && v >= 0 && v <= 3)
                g_sh_res.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "sh_lin=%d", &v) == 1 && (v == 0 || v == 1))
                g_sh_lin.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "turnip=%d", &v) == 1 && (v == 0 || v == 1))
                g_turnip_en.store(v, std::memory_order_relaxed);
            else if (strncmp(line, "vk_driver=", 10) == 0) {
                const char *dn = line + 10;
                size_t dl = strlen(dn);
                while (dl > 0 && (dn[dl - 1] == '\n' || dn[dl - 1] == '\r' || dn[dl - 1] == ' ')) --dl;
                if (dl > 0 && dl < sizeof(g_vk_driver_name)) {
                    memcpy(g_vk_driver_name, dn, dl);
                    g_vk_driver_name[dl] = '\0';
                    if (!strcmp(g_vk_driver_name, "system")) g_turnip_en.store(0, std::memory_order_relaxed);
                    else g_turnip_en.store(1, std::memory_order_relaxed);
                }
            }
            else if (sscanf(line, "turbo=%d", &v) == 1 && (v == 0 || v == 1))
                g_turbo_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "tbdr_bar=%d", &v) == 1 && (v == 0 || v == 1))
                g_tbdr_bar_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "rp_prof=%d", &v) == 1 && (v == 0 || v == 1))
                g_rp_prof_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "fg_on=%d", &v) == 1 && (v == 0 || v == 1))
                g_fg_on.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "fg_merge=%d", &v) == 1 && (v == 0 || v == 1))
                g_fg_merge.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "watch_fec=%d", &v) == 1 && (v == 0 || v == 1))
                g_watch_fec_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "rp_draw_dump=%d", &v) == 1 && (v == 0 || v == 1))
                g_rp_draw_dump_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "rp_draw_ts=%d", &v) == 1 && (v == 0 || v == 1))
                g_rp_draw_ts_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "rp_vpos_dump=%d", &v) == 1 && (v == 0 || v == 1))
                g_rp_vpos_dump_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "d3d9_nomut=%d", &v) == 1 && (v == 0 || v == 1))
                g_d3d9_nomut_en.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "fix_aa_m24=%d", &v) == 1 && (v == 0 || v == 1))
                g_fix_aa_m24.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "force_wmf=%d", &v) == 1 && (v == 0 || v == 1))
                g_force_wmf.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "no_fx_cache=%d", &v) == 1 && (v == 0 || v == 1))
                g_no_fx_cache.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "fx_saverestore=%d", &v) == 1 && (v == 0 || v == 1))
                g_fx_saverestore.store(v, std::memory_order_relaxed);
            else if (sscanf(line, "fix_allz_bone=%d", &v) == 1 && (v == 0 || v == 1))
                g_fix_allz_bone.store(v, std::memory_order_relaxed);
            else if (strncmp(line, "tu_debug=", 9) == 0) {
                char tb[96] = {};
                if (sscanf(line + 9, "%95s", tb) == 1) {
                    if (strcmp(tb, "0") == 0 || strcmp(tb, "none") == 0) g_tu_debug[0] = '\0';
                    else { strncpy(g_tu_debug, tb, sizeof g_tu_debug - 1); g_tu_debug[sizeof g_tu_debug - 1] = '\0'; }
                }
            }
        }
        fclose(fp);
    }
    char msg[896];
    snprintf(msg, sizeof msg, "rt_cfg: rt_pin=%d fps_limit=%d rt_backoff=%d vb_noow=%d vb_wrap_disc=%d ast_cache=%d sleep0_us=%d bb_count=%d cube_swap=%d cube_rgba8=%d re_on=%d sh_res=%d sh_lin=%d turnip=%d turbo=%d tbdr_bar=%d rp_prof=%d fg_on=%d fg_merge=%d watch_fec=%d rp_draw_dump=%d rp_draw_ts=%d rp_vpos_dump=%d d3d9_nomut=%d fix_aa_m24=%d force_wmf=%d no_fx_cache=%d fx_saverestore=%d fix_allz_bone=%d tu_debug=%s",
             g_rt_pin_mode.load(std::memory_order_relaxed),
             g_fps_limit.load(std::memory_order_relaxed),
             g_rt_backoff_en.load(std::memory_order_relaxed),
             g_vb_noow_en.load(std::memory_order_relaxed),
             g_vb_wrap_disc_en.load(std::memory_order_relaxed),
             g_ast_cache_en.load(std::memory_order_relaxed),
             g_sleep0_us.load(std::memory_order_relaxed),
             g_bb_count.load(std::memory_order_relaxed),
             g_cube_swap_en.load(std::memory_order_relaxed),
             g_cube_rgba8_en.load(std::memory_order_relaxed),
             g_re_on.load(std::memory_order_relaxed),
             g_sh_res.load(std::memory_order_relaxed),
             g_sh_lin.load(std::memory_order_relaxed),
             g_turnip_en.load(std::memory_order_relaxed),
             g_turbo_en.load(std::memory_order_relaxed),
             g_tbdr_bar_en.load(std::memory_order_relaxed),
             g_rp_prof_en.load(std::memory_order_relaxed),
             g_fg_on.load(std::memory_order_relaxed),
             g_fg_merge.load(std::memory_order_relaxed),
             g_watch_fec_en.load(std::memory_order_relaxed),
             g_rp_draw_dump_en.load(std::memory_order_relaxed),
             g_rp_draw_ts_en.load(std::memory_order_relaxed),
             g_rp_vpos_dump_en.load(std::memory_order_relaxed),
             g_d3d9_nomut_en.load(std::memory_order_relaxed),
             g_fix_aa_m24.load(std::memory_order_relaxed),
             g_force_wmf.load(std::memory_order_relaxed),
             g_no_fx_cache.load(std::memory_order_relaxed),
             g_fx_saverestore.load(std::memory_order_relaxed),
             g_fix_allz_bone.load(std::memory_order_relaxed),
             g_tu_debug[0] ? g_tu_debug : "none");
    plat_fatal_log(msg);
    char vkmsg[256];
    snprintf(vkmsg, sizeof vkmsg,
             "rt_cfg_psvk: vk_native=%d vk_fp16=%d vk_bindless=%d vk_vol_guard=%d prepass_opt=%d merge_08_12=%d merge_17_18=%d bloom_opt=%d motion_blur=%d multiview_cube=%d pass_ts=%d cmd_queue=%d",
             g_psvk_cfg.vk_native, g_psvk_cfg.vk_fp16, g_psvk_cfg.vk_bindless,
             g_psvk_cfg.vk_vol_guard, g_psvk_cfg.prepass_opt, g_psvk_cfg.vk_merge_08_12,
             g_psvk_cfg.vk_merge_17_18, g_psvk_cfg.vk_bloom_opt, g_psvk_cfg.vk_motion_blur,
             g_psvk_cfg.vk_multiview_cube, g_psvk_cfg.pass_ts, g_psvk_cfg.cmd_queue);
    plat_fatal_log(vkmsg);
}

extern "C" int ps_no_fx_cache(void) {
    return g_no_fx_cache.load(std::memory_order_relaxed);
}

extern "C" int ps_fx_saverestore_enabled(void) {
    return g_fx_saverestore.load(std::memory_order_relaxed);
}

extern "C" int ps_fix_allz_bone_enabled(void) {
    return g_fix_allz_bone.load(std::memory_order_relaxed);
}

extern "C" int ps_fix_aa_m24(void) {
    return g_fix_aa_m24.load(std::memory_order_relaxed);
}

extern "C" int ps_sh_res(void) {
    return g_sh_res.load(std::memory_order_relaxed);
}
extern "C" int ps_sh_lin_enabled(void) {
    return g_sh_lin.load(std::memory_order_relaxed);
}

extern "C" int ps_sleep0_us(void) {
    return g_sleep0_us.load(std::memory_order_relaxed);
}

struct SleepCaller { std::atomic<uint32_t> eip; std::atomic<uint32_t> cnt; };
static SleepCaller g_sleep0_callers[8];
static std::atomic<uint32_t> g_sleep0_tot{0};

extern "C" void ps_sleep0_note_caller(uint32_t eip) {
    uint32_t tot = g_sleep0_tot.fetch_add(1u, std::memory_order_relaxed);
    if ((tot & 255u) != 0u) return;
    for (int i = 0; i < 8; i++) {
        uint32_t cur = g_sleep0_callers[i].eip.load(std::memory_order_relaxed);
        if (cur == eip) { g_sleep0_callers[i].cnt.fetch_add(256u, std::memory_order_relaxed); return; }
        if (cur == 0u) {
            uint32_t exp = 0u;
            if (g_sleep0_callers[i].eip.compare_exchange_strong(exp, eip, std::memory_order_relaxed) || exp == eip) {
                g_sleep0_callers[i].cnt.fetch_add(256u, std::memory_order_relaxed);
                return;
            }
        }
    }
}

extern "C" int ps_vb_noow_enabled(void) {
    return g_vb_noow_en.load(std::memory_order_relaxed);
}

extern "C" int ps_vb_wrap_disc_enabled(void) {
    return g_vb_wrap_disc_en.load(std::memory_order_relaxed);
}

extern "C" int ps_cube_swap_enabled(void) {
    return g_cube_swap_en.load(std::memory_order_relaxed);
}

extern "C" int ps_cube_rgba8_enabled(void) {
    return g_cube_rgba8_en.load(std::memory_order_relaxed);
}
extern "C" int ps_re_enabled(void) {
    return g_re_on.load(std::memory_order_relaxed);
}

struct AstCacheEnt { uint32_t node, ret, valid; };
static AstCacheEnt g_ast_cache[1024];
struct AstHistEnt { std::atomic<uint32_t> node; std::atomic<uint32_t> cnt; };
static AstHistEnt g_ast_hist[64];
static std::atomic<uint32_t> g_ast_calls{0}, g_ast_hits{0}, g_ast_mism{0}, g_ast_logged{0}, g_ast_slots_dumped{0};

extern "C" uint8_t *g_mem;
extern "C" int mem_is_committed(uint32_t va);

extern "C" int ps_ast_lookup(uint32_t node, uint32_t arg1, uint32_t *out_ret) {
    (void)arg1;
    if (!g_ast_cache_en.load(std::memory_order_relaxed)) return 0;
    AstCacheEnt &e = g_ast_cache[((node >> 2) ^ (node >> 12)) & 1023u];
    if (e.valid && e.node == node) {
        g_ast_hits.fetch_add(1u, std::memory_order_relaxed);
        *out_ret = e.ret;
        return 1;
    }
    return 0;
}

extern "C" void ps_ast_store(uint32_t node, uint32_t arg1, uint32_t ret) {
    if (__builtin_expect(!g_ast_cache_en.load(std::memory_order_relaxed), 1)) return;
    uint32_t n = g_ast_calls.fetch_add(1u, std::memory_order_relaxed) + 1u;
    if (n == 1u && g_ast_slots_dumped.exchange(1u, std::memory_order_relaxed) == 0u && g_mem) {
        auto r32 = [](uint32_t va) -> uint32_t { return mem_is_committed(va) ? *(uint32_t *)(g_mem + va) : 0xdeadbeefu; };
        char msg[256];
        snprintf(msg, sizeof msg, "ast_slots: 17238f8=%08x 8fc=%08x 900=%08x 18f6cac=%08x cc4=[%08x %08x %08x %08x %08x %08x %08x %08x] 19b8251=%08x",
                 r32(0x17238f8u), r32(0x17238fcu), r32(0x1723900u), r32(0x18f6cacu),
                 r32(0x18f6cc4u), r32(0x18f6cc8u), r32(0x18f6cccu), r32(0x18f6cd0u),
                 r32(0x18f6cd4u), r32(0x18f6cd8u), r32(0x18f6cdcu), r32(0x18f6ce0u), r32(0x19b8251u));
        plat_fatal_log(msg);
    }
    if ((n & 15u) == 0u) {
        uint32_t idx = ((node >> 2) ^ (node >> 9)) & 63u;
        for (int k = 0; k < 8; k++) {
            uint32_t s = (idx + (uint32_t)k) & 63u;
            uint32_t cur = g_ast_hist[s].node.load(std::memory_order_relaxed);
            if (cur == node) { g_ast_hist[s].cnt.fetch_add(16u, std::memory_order_relaxed); break; }
            if (cur == 0u) {
                uint32_t exp = 0u;
                if (g_ast_hist[s].node.compare_exchange_strong(exp, node, std::memory_order_relaxed) || exp == node) {
                    g_ast_hist[s].cnt.fetch_add(16u, std::memory_order_relaxed);
                    break;
                }
            }
        }
    }
    AstCacheEnt &e = g_ast_cache[((node >> 2) ^ (node >> 12)) & 1023u];
    if (e.valid && e.node == node && e.ret != ret) {
        uint32_t m = g_ast_mism.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (m <= 12u) {
            char msg[160];
            snprintf(msg, sizeof msg, "ast_mismatch: node=%08x arg1=%08x old=%08x new=%08x", node, arg1, e.ret, ret);
            plat_fatal_log(msg);
        }
    } else if (!e.valid || e.node != node) {
        uint32_t l = g_ast_logged.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (l <= 16u) {
            char msg[160];
            snprintf(msg, sizeof msg, "ast_sample: node=%08x arg1=%08x ret=%08x", node, arg1, ret);
            plat_fatal_log(msg);
        }
    }
    e.node = node; e.ret = ret; e.valid = 1u;
    if ((n & 0x3ffffu) == 0u) {
        char msg[160];
        snprintf(msg, sizeof msg, "ast_stats: calls=%u hits=%u mism=%u uniq=%u",
                 n, g_ast_hits.load(std::memory_order_relaxed),
                 g_ast_mism.load(std::memory_order_relaxed),
                 g_ast_logged.load(std::memory_order_relaxed));
        plat_fatal_log(msg);
        if (n == 0x80000u || n == 0x100000u || n == 0x200000u) {
            int best[10]; uint32_t bcnt[10]; uint32_t bnode[10];
            for (int i = 0; i < 10; i++) { best[i] = -1; bcnt[i] = 0; bnode[i] = 0; }
            for (int i = 0; i < 64; i++) {
                uint32_t c = g_ast_hist[i].cnt.load(std::memory_order_relaxed);
                uint32_t nd = g_ast_hist[i].node.load(std::memory_order_relaxed);
                if (!c || !nd) continue;
                for (int k = 0; k < 10; k++) {
                    if (c > bcnt[k]) {
                        for (int j = 9; j > k; j--) { best[j] = best[j-1]; bcnt[j] = bcnt[j-1]; bnode[j] = bnode[j-1]; }
                        best[k] = i; bcnt[k] = c; bnode[k] = nd; break;
                    }
                }
            }
            char hbuf[256];
            int p = snprintf(hbuf, sizeof hbuf, "ast_top:");
            for (int k = 0; k < 10 && bnode[k] && p < (int)sizeof hbuf - 24; k++)
                p += snprintf(hbuf + p, sizeof hbuf - (size_t)p, " %08x=%u", bnode[k], bcnt[k]);
            plat_fatal_log(hbuf);
        }
    }
}

extern "C" void ps_rt_idle_reset(void) {
    g_rt_idle_streak = 0;
}

extern "C" void ps_rt_idle_backoff(void) {
    g_rt_idle_cnt.fetch_add(1u, std::memory_order_relaxed);
    if (!g_rt_backoff_en.load(std::memory_order_relaxed)) return;
    uint32_t s = ++g_rt_idle_streak;
    if (s < 64u) {
#if defined(__aarch64__)
        __asm__ volatile("yield" ::: "memory");
#endif
    } else if (s < 256u) {
        sched_yield();
    } else {
        struct timespec ts = {0, 50000};
        nanosleep(&ts, nullptr);
    }
}

struct EaFreeRec {
    uint32_t pool, blk, sz, caller, seq;
};
static constexpr uint32_t kEaFreeRing = 128u;
static EaFreeRec g_ea_free_ring[kEaFreeRing]{};
static std::atomic<uint32_t> g_ea_free_seq{0};

extern "C" void ps_record_ea_free(uint32_t pool, uint32_t blk, uint32_t sz, uint32_t caller) {
    uint32_t seq = g_ea_free_seq.fetch_add(1u, std::memory_order_relaxed);
    EaFreeRec &r = g_ea_free_ring[seq & (kEaFreeRing - 1u)];
    r.pool = pool;
    r.blk = blk;
    r.sz = sz;
    r.caller = caller;
    r.seq = seq + 1u;
}

extern "C" void ps_dump_ea_free_ring_force(uint32_t a0, uint32_t a1, int force) {
    static std::atomic<int> dumped{0};
    if (!force && dumped.fetch_add(1, std::memory_order_relaxed) >= 4) return;
    uint32_t head = g_ea_free_seq.load(std::memory_order_relaxed);
    char msg[256];
    snprintf(msg, sizeof msg, "ea_free_ring%s: head=%u query=[%08x %08x]", force ? "(FORCED)" : "", head, a0, a1);
    plat_fatal_log(msg);
    int hits = 0;
    for (uint32_t i = 0; i < kEaFreeRing; ++i) {
        const EaFreeRec &r = g_ea_free_ring[(head - 1u - i) & (kEaFreeRing - 1u)];
        if (!r.seq) continue;
        int h0 = (a0 >= r.blk && a0 < r.blk + r.sz);
        int h1 = (a1 >= r.blk && a1 < r.blk + r.sz);
        if (h0 || h1) {
            snprintf(msg, sizeof msg, "  EA_FREE_HIT seq=%u pool=%08x blk=%08x..%08x sz=%u caller=%08x match=%d/%d",
                     r.seq, r.pool, r.blk, r.blk + r.sz, r.sz, r.caller, h0, h1);
            plat_fatal_log(msg);
            if (++hits >= 8) break;
        }
    }
    uint32_t show = head < 16u ? head : 16u;
    for (uint32_t i = 0; i < show; ++i) {
        const EaFreeRec &r = g_ea_free_ring[(head - 1u - i) & (kEaFreeRing - 1u)];
        snprintf(msg, sizeof msg, "  ea_free[%u] seq=%u pool=%08x blk=%08x sz=%u caller=%08x",
                 i, r.seq, r.pool, r.blk, r.sz, r.caller);
        plat_fatal_log(msg);
    }
}

extern "C" void ps_dump_ea_free_ring(uint32_t a0, uint32_t a1) {
    ps_dump_ea_free_ring_force(a0, a1, 0);
}

extern "C" void ps_log_worker_start(uint32_t worker, uint32_t jm, uint32_t thread_slot) {
    static std::atomic<int> n{0};
    int idx = n.fetch_add(1, std::memory_order_relaxed);
    if (idx < 12) {
        char msg[220];
        uint32_t vt = (worker >= 0x10000u && mem_is_committed(worker)) ? MR32(worker) : 0u;
        uint32_t jm_vt = (jm >= 0x10000u && mem_is_committed(jm)) ? MR32(jm) : 0u;
        uint32_t t_obj = (thread_slot >= 0x10000u && mem_is_committed(thread_slot)) ? MR32(thread_slot) : 0u;
        uint32_t t_run = (t_obj >= 0x10000u && mem_is_committed(t_obj + 0x10u)) ? MR32(t_obj + 0x10u) : 0u;
        snprintf(msg, sizeof msg, "WORKER_START[%d] worker=%08x(vt=%08x) jm=%08x(vt=%08x) slot=%08x->obj=%08x(run=%08x)",
                 idx, worker, vt, jm, jm_vt, thread_slot, t_obj, t_run);
        plat_fatal_log(msg);
        if (idx == 0 && jm >= 0x10000u) {
            extern void ps_arm_jm_watch(uint32_t jm_va);
            ps_arm_jm_watch(jm);
        }
    }
}

extern "C" void ps_warn_heap_corrupt(uint32_t pool, uint32_t blk, uint32_t bad_ptr, uint32_t size, uint32_t caller) {
    static std::atomic<int> n{0};
    if (n.fetch_add(1, std::memory_order_relaxed) < 8) {
        char msg[200];
        snprintf(msg, sizeof msg, "WARN: sub_00435230 corrupt freelist pool=%08x blk=%08x bad=%08x sz=%u caller=%08x",
                 pool, blk, bad_ptr, size, caller);
        plat_fatal_log(msg);
        ps_dump_ea_free_ring(blk, bad_ptr);
    }
}

extern "C" void ps_warn_bad_90aa30(uint32_t obj, uint32_t esi) {
    static std::atomic<int> n{0};
    if (n.fetch_add(1, std::memory_order_relaxed) < 8) {
        char msg[160];
        snprintf(msg, sizeof msg, "WARN: sub_0090aa30 skipped bad ptr this=%08x esi=%08x", obj, esi);
        plat_fatal_log(msg);
        ps_dump_ea_free_ring(obj, esi);
    }
}

extern "C" void ps_warn_bad_90d6d0(uint32_t esi, uint32_t eax) {
    static std::atomic<int> n{0};
    if (n.fetch_add(1, std::memory_order_relaxed) < 8) {
        char msg[160];
        snprintf(msg, sizeof msg, "WARN: sub_0090d6d0 skipped bad ptr esi=%08x eax=%08x", esi, eax);
        plat_fatal_log(msg);
        ps_dump_ea_free_ring(esi, eax);
    }
}

extern "C" void ps_warn_bad_907970(uint32_t obj, uint32_t ebx) {
    static std::atomic<int> n{0};
    if (n.fetch_add(1, std::memory_order_relaxed) < 8) {
        char msg[256];
        int p = snprintf(msg, sizeof msg, "WARN: sub_00907970 bad ptr this=%08x ebx=%08x", obj, ebx);
        if (obj >= 0x10000u && obj < 0x7fffffc0u && mem_is_committed(obj)) {
            uint32_t *w = (uint32_t *)(g_mem + obj);
            p += snprintf(msg + p, sizeof msg - (size_t)p, " words=[%08x %08x %08x %08x %08x %08x]", w[0], w[1], w[2], w[3], w[4], w[5]);
        }
        plat_fatal_log(msg);
        ps_dump_ea_free_ring(obj, ebx);
    }
}

extern "C" void ps_pin_main_thread(void) {
    load_rt_cfg_once();
    pin_current_thread_big("MainThread", 0);
    adpf_register_tid(false, nullptr);
}

static const char *DXVK_TAG = "NFSPS_ON";
static std::recursive_mutex g_dxvk_mu;
static std::atomic<ANativeWindow *> g_live_win{nullptr};
static bool g_dxvk_cfg = false;
static uint32_t g_dxvk_dev = 0;
static uint64_t g_dxvk_ns = 0;
static uint32_t g_dxvk_calls = 0;
static uint32_t g_dxvk_mcnt[256];
static uint64_t g_dxvk_mns[256];

extern "C" void dxvk_ps_take_stats(uint64_t *out_ns, uint32_t *out_calls) {
    std::lock_guard<std::recursive_mutex> lock(g_dxvk_mu);
    if (out_ns) *out_ns = g_dxvk_ns;
    if (out_calls) *out_calls = g_dxvk_calls;
    g_dxvk_ns = 0;
    g_dxvk_calls = 0;
}

static int read_cpu_mhz(int cpu) {
    char p[96];
    snprintf(p, sizeof p, "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq", cpu);
    FILE *f = fopen(p, "r");
    if (!f) return 0;
    int khz = 0;
    if (fscanf(f, "%d", &khz) != 1) khz = 0;
    fclose(f);
    return khz / 1000;
}

static std::atomic<int> g_rt_last_cpu{-1};

extern "C" void dxvk_ps_take_cpu_diag(uint32_t *rt_pct, int *f7_mhz, int *f4_mhz) {
    static uint64_t s_last_cpu = 0, s_last_wall = 0;
    struct timespec tc{}, tw{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &tc);
    clock_gettime(CLOCK_MONOTONIC, &tw);
    uint64_t cur_cpu = (uint64_t)tc.tv_sec * 1000000000ull + (uint64_t)tc.tv_nsec;
    uint64_t cur_wall = (uint64_t)tw.tv_sec * 1000000000ull + (uint64_t)tw.tv_nsec;
    uint32_t pct = 0;
    if (s_last_wall && cur_wall > s_last_wall) {
        pct = (uint32_t)((cur_cpu - s_last_cpu) * 100ull / (cur_wall - s_last_wall));
    }
    s_last_cpu = cur_cpu;
    s_last_wall = cur_wall;
    g_rt_last_cpu.store(sched_getcpu(), std::memory_order_relaxed);
    if (rt_pct) *rt_pct = pct;
    if (f7_mhz) *f7_mhz = read_cpu_mhz(7);
    if (f4_mhz) *f4_mhz = read_cpu_mhz(4);
}

extern "C" void dxvk_ps_log_top(void) {
    uint32_t cnt[256];
    uint64_t ns[256];
    {
        std::lock_guard<std::recursive_mutex> lock(g_dxvk_mu);
        memcpy(cnt, g_dxvk_mcnt, sizeof cnt);
        memcpy(ns, g_dxvk_mns, sizeof ns);
        memset(g_dxvk_mcnt, 0, sizeof g_dxvk_mcnt);
        memset(g_dxvk_mns, 0, sizeof g_dxvk_mns);
    }
    int best[6] = {-1, -1, -1, -1, -1, -1};
    for (int i = 0; i < 256; i++) {
        if (!cnt[i]) continue;
        for (int k = 0; k < 6; k++) {
            if (best[k] < 0 || ns[i] > ns[best[k]]) {
                for (int j = 5; j > k; j--) best[j] = best[j - 1];
                best[k] = i;
                break;
            }
        }
    }
    if (best[0] < 0) return;
    char buf[384];
    int p = snprintf(buf, sizeof buf, "dxvk_top:");
    for (int k = 0; k < 6 && best[k] >= 0 && p < (int)sizeof buf - 48; k++) {
        int id = best[k];
        if (id < 128)
            p += snprintf(buf + p, sizeof buf - (size_t)p, " dev.m%d=%u/%.1fms", id, cnt[id], ns[id] / 1e6);
        else
            p += snprintf(buf + p, sizeof buf - (size_t)p, " k%d=%u/%.1fms", id - 128, cnt[id], ns[id] / 1e6);
    }
    {
        extern void dxvk_ps_take_cache_hits(uint32_t*,uint32_t*,uint32_t*,uint32_t*,uint32_t*);
        uint32_t h94=0,h109=0,h65=0,h69=0,h104=0;
        dxvk_ps_take_cache_hits(&h94,&h109,&h65,&h69,&h104);
        uint32_t idle = g_rt_idle_cnt.exchange(0, std::memory_order_relaxed);
        int rc = g_rt_last_cpu.load(std::memory_order_relaxed);
        int rcf = (rc >= 0) ? read_cpu_mhz(rc) : 0;
        if (p < (int)sizeof buf - 96)
            snprintf(buf + p, sizeof buf - (size_t)p, " | hits(94/109/65/69/104)=%u/%u/%u/%u/%u idle=%u cpu%d=%dMHz",
                     h94, h109, h65, h69, h104, idle, rc, rcf);
    }
    __android_log_write(ANDROID_LOG_INFO, DXVK_TAG, buf);
    plat_fatal_log(buf);
    {
        static uint32_t s_s0_log_tick = 0;
        if ((++s_s0_log_tick % 5u) == 0u) {
            char sbuf[256];
            int sp = snprintf(sbuf, sizeof sbuf, "sleep0_top:");
            int any = 0;
            for (int i = 0; i < 8 && sp < (int)sizeof sbuf - 24; i++) {
                uint32_t e = g_sleep0_callers[i].eip.load(std::memory_order_relaxed);
                uint32_t c = g_sleep0_callers[i].cnt.exchange(0u, std::memory_order_relaxed);
                if (e && c) { sp += snprintf(sbuf + sp, sizeof sbuf - (size_t)sp, " %08x=%u", e, c); any = 1; }
            }
            if (any) plat_fatal_log(sbuf);
            {
                extern void ps_d3d9_take_cube_stats(uint32_t *out_rt, uint32_t *out_st, uint32_t binds[6], uint32_t draws[6]);
                uint32_t crt=0, cst=0, cb[6]={}, cd[6]={};
                ps_d3d9_take_cube_stats(&crt, &cst, cb, cd);
                if (crt || cst) {
                    char cbuf[256];
                    snprintf(cbuf, sizeof cbuf, "cubeRT: rt=%08x static=%08x binds=[%u,%u,%u,%u,%u,%u] draws=[%u,%u,%u,%u,%u,%u]",
                             crt, cst, cb[0],cb[1],cb[2],cb[3],cb[4],cb[5], cd[0],cd[1],cd[2],cd[3],cd[4],cd[5]);
                    plat_fatal_log(cbuf);
                }
            }
        }
        if ((s_s0_log_tick % 5u) == 0u) {
            extern void ps_fx_prof_dump(char *buf, int cap);
            extern void dxvk_take_dset_stats(uint64_t *hits, uint64_t *misses, uint64_t *skips);
            extern void dxvk_take_pres_phases(uint64_t out[7]);
            extern void dxvk_take_queue_phases(uint64_t out[7]);
            uint64_t dh = 0, dm = 0, ds = 0;
            dxvk_take_dset_stats(&dh, &dm, &ds);
            if (dh || dm || ds) {
                char dbuf[160];
                snprintf(dbuf, sizeof dbuf, "dset_cache: hits=%llu miss=%llu bind_skip=%llu (hit=%.1f%%)",
                         (unsigned long long)dh, (unsigned long long)dm, (unsigned long long)ds,
                         (dh + dm) ? (100.0 * (double)dh / (double)(dh + dm)) : 0.0);
                plat_fatal_log(dbuf);
            }
            uint64_t pp[7] = {}, qp[7] = {};
            dxvk_take_pres_phases(pp);
            dxvk_take_queue_phases(qp);
            if (pp[6]) {
                double inv = 1.0 / (1000.0 * (double)pp[6]);
                double qinv = qp[2] ? 1.0 / (1000.0 * (double)qp[2]) : 0.0;
                char pbuf[320];
                snprintf(pbuf, sizeof pbuf,
                         "pres_phases(n=%llu ms/f): flush=%.2f emit=%.2f lat=%.2f cs_sync=%.2f cs_acq=%.2f cs_blit=%.2f | q(n=%llu): pres=%.2f acq=%.2f sub=%.2f/%llu fence=%.2f/%llu",
                         (unsigned long long)pp[6],
                         (double)pp[0] * inv, (double)pp[1] * inv, (double)pp[2] * inv,
                         (double)pp[3] * inv, (double)pp[4] * inv, (double)pp[5] * inv,
                         (unsigned long long)qp[2], (double)qp[0] * qinv, (double)qp[1] * qinv,
                         (double)qp[3] * inv, (unsigned long long)qp[4],
                         (double)qp[5] * inv, (unsigned long long)qp[6]);
                plat_fatal_log(pbuf);
            }
            uint64_t rp[10] = {};
            dxvk_take_rp_stats(rp);
            if (rp[0]) {
                double fdiv = pp[6] ? (1.0 / (double)pp[6]) : 0.0;
                char rbuf[256];
                snprintf(rbuf, sizeof rbuf,
                         "rp_stats(tot=%llu %.1f/f): color[L=%llu C=%llu DC=%llu] depth[L=%llu C=%llu DC=%llu] stencil[L=%llu C=%llu DC=%llu]",
                         (unsigned long long)rp[0], (double)rp[0] * fdiv,
                         (unsigned long long)rp[1], (unsigned long long)rp[2], (unsigned long long)rp[3],
                         (unsigned long long)rp[4], (unsigned long long)rp[5], (unsigned long long)rp[6],
                         (unsigned long long)rp[7], (unsigned long long)rp[8], (unsigned long long)rp[9]);
                plat_fatal_log(rbuf);
            }
            uint64_t fgs[17] = {};
            dxvk_take_fg_stats(fgs);
            if (fgs[0] || fgs[1] || fgs[8]) {
                char fgbuf[420];
                snprintf(fgbuf, sizeof fgbuf,
                         "fg_stats(commits=%llu rp=%llu out=%llu [bar=%llu work=%llu hoist=%llu blkL=%llu blkA=%llu blkM=%llu] storeDC=[C=%llu D=%llu S=%llu xF=%llu] merged=%llu mergeable=%llu cube_m=%llu inline_fb=%llu)",
                         (unsigned long long)fgs[0], (unsigned long long)fgs[1], (unsigned long long)fgs[2],
                         (unsigned long long)fgs[11], (unsigned long long)fgs[12], (unsigned long long)fgs[13],
                         (unsigned long long)fgs[14], (unsigned long long)fgs[15], (unsigned long long)fgs[16],
                         (unsigned long long)fgs[3], (unsigned long long)fgs[4], (unsigned long long)fgs[5],
                         (unsigned long long)fgs[6], (unsigned long long)fgs[9], (unsigned long long)fgs[7],
                         (unsigned long long)fgs[10], (unsigned long long)fgs[8]);
                plat_fatal_log(fgbuf);
            }
            {
                static char s_rp_rep[32768];
                int rn = dxvk_take_rp_prof_report(s_rp_rep, (int)sizeof s_rp_rep);
                if (rn > 0) {
                    char *cur = s_rp_rep;
                    while (*cur) {
                        char *nl = strchr(cur, '\n');
                        if (nl) *nl = '\0';
                        if (*cur) plat_fatal_log(cur);
                        if (!nl) break;
                        cur = nl + 1;
                    }
                }
            }
            char fbuf[384];
            fbuf[0] = 0;
            ps_fx_prof_dump(fbuf, (int)sizeof fbuf);
            if (fbuf[0]) plat_fatal_log(fbuf);
        }
    }
}

/* Required by android_cpp/runtime_log.h */
extern "C" int nfsRuntimeLog(int priority, const char *tag, const char *format, ...) {
    (void)tag;
    char buf[1024];
    va_list ap;
    va_start(ap, format);
    int n = vsnprintf(buf, sizeof buf, format, ap);
    va_end(ap);
    __android_log_write(priority, DXVK_TAG, buf);
    if (priority >= ANDROID_LOG_INFO) {
        plat_fatal_log(buf);
    }
    return n;
}

static uint32_t dxvk_alloc(uint32_t size) {
    return gh_alloc(size ? size : 16u, 1, 16);
}

static void dxvk_free(uint32_t addr) {
    if (addr) gh_free(addr);
}

static void load_system_vulkan(void) {
    if (g_vk_entry) return;
    void *sh = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    if (!sh) {
        plat_fatal_log("vulkan_drv: dlopen libvulkan.so failed");
        return;
    }
    auto entry = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(sh, "vkGetInstanceProcAddr"));
    if (!entry) {
        plat_fatal_log("vulkan_drv: dlsym vkGetInstanceProcAddr from libvulkan.so failed");
        return;
    }
    g_vk_entry = entry;
    dxvkAndroidSetInstanceProcAddr(entry);
    plat_fatal_log("vulkan_drv: loaded system libvulkan.so vkGetInstanceProcAddr");
}

static void load_custom_vulkan_driver(void) {
    static int tried = 0;
    if (tried) return;
    tried = 1;
    if (!g_turnip_en.load(std::memory_order_relaxed)) {
        plat_fatal_log("vulkan_drv: using system libvulkan.so (turnip=0)");
        load_system_vulkan();
        return;
    }
    Dl_info di{};
    if (!dladdr((void *)&load_custom_vulkan_driver, &di) || !di.dli_fname || !di.dli_fname[0]) {
        plat_fatal_log("vulkan_drv: dladdr failed, falling back to system libvulkan.so");
        load_system_vulkan();
        return;
    }
    const char *slash = strrchr(di.dli_fname, '/');
    if (!slash) {
        plat_fatal_log("vulkan_drv: unexpected dli_fname, falling back to system libvulkan.so");
        load_system_vulkan();
        return;
    }
    char libdir[512];
    size_t dlen = (size_t)(slash - di.dli_fname) + 1u;
    if (dlen >= sizeof libdir) {
        plat_fatal_log("vulkan_drv: libdir overflow, falling back to system libvulkan.so");
        return;
    }
    memcpy(libdir, di.dli_fname, dlen);
    libdir[dlen] = '\0';
    const char *tempdir = "/data/data/com.nfsps.online/cache";
    mkdir(tempdir, 0700);
    char at_path[640];
    snprintf(at_path, sizeof at_path, "%slibadrenotools.so", libdir);
    void *at = dlopen(at_path, RTLD_NOW | RTLD_LOCAL);
    if (!at) at = dlopen("libadrenotools.so", RTLD_NOW | RTLD_LOCAL);
    if (!at) {
        char msg[512];
        snprintf(msg, sizeof msg, "vulkan_drv: dlopen libadrenotools.so failed (%s), falling back to system", dlerror());
        plat_fatal_log(msg);
        return;
    }
    using OpenFn = void *(*)(int, int, const char *, const char *, const char *, const char *, const char *, void *);
    using TurboFn = void (*)(bool);
    auto open_fn = reinterpret_cast<OpenFn>(dlsym(at, "adrenotools_open_libvulkan"));
    auto turbo_fn = reinterpret_cast<TurboFn>(dlsym(at, "adrenotools_set_turbo"));
    if (!open_fn) {
        plat_fatal_log("vulkan_drv: dlsym adrenotools_open_libvulkan failed, falling back to system");
        return;
    }
    /* ADRENOTOOLS_DRIVER_CUSTOM = 1 (verified via libadrenotools.so disassembly) */
    if (g_tu_debug[0]) {
        setenv("TU_DEBUG", g_tu_debug, 1);
    }
    const char *drv_name = "libvulkan_freedreno.so";
    char drv_dir[512];
    snprintf(drv_dir, sizeof drv_dir, "%s", libdir);
    if (g_vk_driver_name[0] && strcmp(g_vk_driver_name, "system") != 0) {
        if (strcmp(g_vk_driver_name, "libvulkan_freedreno.so") == 0 ||
            strcmp(g_vk_driver_name, "libvulkan_freedreno_gen8.so") == 0) {
            drv_name = g_vk_driver_name;
        } else {
            const char *custom_dir = "/data/data/com.nfsps.online/files/drivers/";
            char probe[640];
            snprintf(probe, sizeof probe, "%s%s", custom_dir, g_vk_driver_name);
            if (access(probe, R_OK) == 0) {
                snprintf(drv_dir, sizeof drv_dir, "%s", custom_dir);
                drv_name = g_vk_driver_name;
            } else {
                char msg[700];
                snprintf(msg, sizeof msg, "vulkan_drv: custom driver missing (%s), falling back to bundled Turnip", probe);
                plat_fatal_log(msg);
            }
        }
    }
    void *vh = open_fn(RTLD_NOW, 1, tempdir, libdir, drv_dir, drv_name, nullptr, nullptr);
    if (!vh) {
        char msg[700];
        snprintf(msg, sizeof msg, "vulkan_drv: adrenotools_open_libvulkan failed for %s%s, falling back to system", drv_dir, drv_name);
        plat_fatal_log(msg);
        load_system_vulkan();
        return;
    }
    auto entry = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(vh, "vkGetInstanceProcAddr"));
    if (!entry) {
        plat_fatal_log("vulkan_drv: dlsym vkGetInstanceProcAddr failed, falling back to system");
        load_system_vulkan();
        return;
    }
    g_vk_entry = entry;
    dxvkAndroidSetInstanceProcAddr(entry);
    int turbo_on = g_turbo_en.load(std::memory_order_relaxed);
    if (turbo_on && turbo_fn) turbo_fn(true);
    char msg[700];
    snprintf(msg, sizeof msg, "vulkan_drv: loaded %s%s (turbo=%d/%d)", drv_dir, drv_name, turbo_on, turbo_fn ? 1 : 0);
    plat_fatal_log(msg);
}

static void ensure_configured(void) {
    if (g_dxvk_cfg) return;
    g_dxvk_cfg = true;
    /* Keep Vulkan state cache in private app storage; disable if unset. */
    if (!getenv("DXVK_STATE_CACHE_PATH")) {
        setenv("DXVK_STATE_CACHE_PATH", "/data/data/com.nfsps.online/files", 1);
    }
    if (!getenv("DXVK_CONFIG_FILE")) {
        const char *sd_cfg = "/sdcard/nfsps/dxvk.conf";
        if (access(sd_cfg, R_OK) == 0) {
            setenv("DXVK_CONFIG_FILE", sd_cfg, 1);
        } else {
            const char *int_cfg = "/data/data/com.nfsps.online/files/dxvk.conf";
            FILE *cf = fopen(int_cfg, "w");
            if (cf) {
                fputs(
                    "d3d9.floatEmulation = False\n"
                    "d3d9.strictPow = False\n"
                    "d3d9.generalHazards = False\n"
                    "d3d9.lenientClear = True\n"
                    "d3d9.maxFrameLatency = 3\n"
                    "d3d9.allowDoNotWait = True\n"
                    "d3d9.allowDiscard = True\n"
                    "dxvk.numCompilerThreads = 4\n",
                    cf);
                fclose(cf);
                setenv("DXVK_CONFIG_FILE", int_cfg, 1);
            }
        }
    }
    setenv("DXVK_LOG_PATH", "none", 1);
    load_rt_cfg_once();
    load_custom_vulkan_driver();
    if (g_psvk_cfg.vk_native != 0) {
        g_psvk_cfg.turnip = g_turnip_en.load(std::memory_order_relaxed);
        g_psvk_cfg.sh_res = g_sh_res.load(std::memory_order_relaxed);
        g_psvk_cfg.sh_lin = 0; /* hard invariant */
        g_psvk_cfg.fix_allz_bone = g_fix_allz_bone.load(std::memory_order_relaxed);
        PsVkRouterEnv env{};
        env.guest_mem = g_mem;
        env.gh_alloc = gh_alloc;
        env.gh_free = gh_free;
        env.mem_committed = mem_is_committed;
        env.log_fn = plat_fatal_log;
        env.asset_mgr = plat_get_asset_manager();
        env.vk_cb.get_instance_proc_addr = reinterpret_cast<ps_vk_get_instance_proc_addr_fn>(g_vk_entry);
        env.vk_cb.reg_set_res = psvk_reg_set_res_cb;
        env.vk_cb.get_rel_ar = psvk_get_rel_ar_cb;
        env.vk_cb.gfx_prefs_tick = psvk_gfx_prefs_tick_cb;
        env.touch_set_bb = ps_touch_set_bb;
        env.touch_get_ui = ps_touch_get_ui;
        if (ps_vk_router_init(&g_psvk_cfg, &env)) {
            ANativeWindow *lw = g_live_win.load();
            if (lw) {
                int32_t ww = ANativeWindow_getWidth(lw);
                int32_t wh = ANativeWindow_getHeight(lw);
                ps_vk_router_set_window(lw, ww > 0 ? (uint32_t)ww : 2400u, wh > 0 ? (uint32_t)wh : 1080u);
            }
            plat_fatal_log("dxvk_glue: ps_vk NATIVE backend ACTIVE (bypassing DXVK/d3dx_effect/d3d9_bridge)");
            return;
        }
        plat_fatal_log("dxvk_glue: ps_vk_router_init FAILED, falling back to DXVK");
    }
    dxvk_set_tbdr_bar(g_tbdr_bar_en.load(std::memory_order_relaxed));
    dxvk_set_rp_prof(g_rp_prof_en.load(std::memory_order_relaxed));
    dxvk_set_fg_on(g_fg_on.load(std::memory_order_relaxed));
    dxvk_set_fg_merge(g_fg_merge.load(std::memory_order_relaxed));
    dxvk_set_rp_draw_dump(g_rp_draw_dump_en.load(std::memory_order_relaxed));
    dxvk_set_rp_draw_ts(g_rp_draw_ts_en.load(std::memory_order_relaxed));
    dxvk_set_rp_vpos_dump(g_rp_vpos_dump_en.load(std::memory_order_relaxed));
    dxvk_set_d3d9_nomut(g_d3d9_nomut_en.load(std::memory_order_relaxed));
    dxvk_set_force_wmf(g_force_wmf.load(std::memory_order_relaxed));
    setD3D9Compatibility(false, (unsigned)g_bb_count.load(std::memory_order_relaxed));
    configureD3D9Bridge(g_mem, dxvk_alloc, dxvk_free);
    __android_log_print(ANDROID_LOG_INFO, DXVK_TAG, "dxvk_glue: configured bridge g_mem=%p", (void *)g_mem);
}

extern "C" void dxvk_ps_window(ANativeWindow *win) {
    char msg[160];
    if (win) {
        int32_t w = ANativeWindow_getWidth(win);
        int32_t h = ANativeWindow_getHeight(win);
        if (w > 0 && h > 0) setD3D9RenderSize((unsigned)w, (unsigned)h);
        g_live_win.store(win);
        adpf_on_window(win);
        if (ps_vk_router_is_active()) {
            ps_vk_router_set_window(win, w > 0 ? (uint32_t)w : 0u, h > 0 ? (uint32_t)h : 0u);
        } else {
            setD3D9HostWindow(win);
            acknowledgeD3D9Surface(true);
        }
        snprintf(msg, sizeof msg, "dxvk_glue: window set %dx%d (%p)", w, h, (void *)win);
        plat_fatal_log(msg);
    } else {
        g_live_win.store(nullptr);
        if (ps_vk_router_is_active()) {
            ps_vk_router_set_window(nullptr, 0u, 0u);
        } else {
            acknowledgeD3D9Surface(false);
            setD3D9HostWindow(nullptr);
        }
        plat_fatal_log("dxvk_glue: window cleared (TERM_WINDOW)");
    }
}

extern "C" uint32_t dxvk_ps_create_d3d9(uint32_t sdk) {
    std::lock_guard<std::recursive_mutex> lock(g_dxvk_mu);
    ensure_configured();
    if (ps_vk_router_is_active()) {
        uint32_t obj = ps_vk_router_create_d3d9(sdk);
        __android_log_print(ANDROID_LOG_INFO, DXVK_TAG, "dxvk_glue: ps_vk IDirect3D9 = 0x%08x", obj);
        return obj;
    }
    try {
        uint32_t obj = createGuestD3D9(sdk);
        __android_log_print(ANDROID_LOG_INFO, DXVK_TAG, "dxvk_glue: IDirect3D9 = 0x%08x", obj);
        return obj;
    } catch (const std::exception &e) {
        char msg[256];
        snprintf(msg, sizeof msg, "dxvk_ps_create_d3d9 exception: %s", e.what());
        plat_fatal_log(msg);
        return 0;
    }
}

extern "C" uint32_t dxvk_ps_get_device(void) {
    return ps_vk_router_is_active() ? ps_vk_router_get_device() : g_dxvk_dev;
}

extern "C" uint32_t dxvk_ps_create_shader(uint32_t bytecode, uint32_t size, int is_ps) {
    (void)size;
    std::lock_guard<std::recursive_mutex> lock(g_dxvk_mu);
    if (!g_dxvk_dev || !bytecode) return 0;
    ensure_configured();
    uint32_t out_va = dxvk_alloc(4);
    if (!out_va) return 0;
    MR32(out_va) = 0;
    uint32_t method = is_ps ? 106u : 91u; /* CreatePixelShader / CreateVertexShader */
    uint32_t token = 0x7e000000u + 2u * 4096u + method * 16u;
    uint32_t args[16] = { g_dxvk_dev, bytecode, out_va };
    uint32_t argc = 3;
    uint32_t shader = 0;
    try {
        uint32_t hr = dispatchGuestD3D9(token, args, &argc);
        if (hr == 0) shader = MR32(out_va);
        else __android_log_print(ANDROID_LOG_WARN, DXVK_TAG, "dxvk_ps_create_shader(%s) hr=%08x", is_ps ? "ps" : "vs", hr);
    } catch (const std::exception &e) {
        char msg[256];
        snprintf(msg, sizeof msg, "dxvk_ps_create_shader exception: %s", e.what());
        plat_fatal_log(msg);
    }
    dxvk_free(out_va);
    return shader;
}

extern "C" uint32_t dxvk_ps_create_cube_dummy(uint32_t src, uint32_t len) {
    std::lock_guard<std::recursive_mutex> lock(g_dxvk_mu);
    ensure_configured();
    if (ps_vk_router_is_active()) return ps_vk_router_create_cube_in_mem(src, len);
    if (!g_dxvk_dev) return 0;
    static int nlog = 0;
    if (nlog++ < 8) {
        uint32_t magic = (src && mem_is_committed(src)) ? MR32(src) : 0;
        char msg[160];
        snprintf(msg, sizeof msg, "dxvk_glue: D3DXCreateCubeTextureFromFileInMemory src=%08x len=%u magic=%08x (1x1 dummy)", src, len, magic);
        plat_fatal_log(msg);
    }
    uint32_t out_va = dxvk_alloc(4);
    if (!out_va) return 0;
    MR32(out_va) = 0;
    uint32_t token = 0x7e000000u + 2u * 4096u + 25u * 16u; /* CreateCubeTexture */
    uint32_t args[16] = { g_dxvk_dev, 1u, 1u, 0u, 21u /* A8R8G8B8 */, 1u /* MANAGED */, out_va, 0u };
    uint32_t argc = 8;
    uint32_t tex = 0;
    try {
        uint32_t hr = dispatchGuestD3D9(token, args, &argc);
        if (hr == 0) {
            tex = MR32(out_va);
            /* Neutral zero-perturbation normal (0.5, 0.5, 0.5, 1.0) for PS3_MP s2 (r2 + r3 - 1). */
            if (tex) ps_d3d9_fill_volume_tex_1x1(tex, 0xFF808080u);
        }
    } catch (const std::exception &e) {
        char msg[256];
        snprintf(msg, sizeof msg, "dxvk_ps_create_cube_dummy exc: %s", e.what());
        plat_fatal_log(msg);
    }
    dxvk_free(out_va);
    return tex;
}

extern "C" uint32_t dxvk_ps_create_vol_dummy(uint32_t src, uint32_t len) {
    std::lock_guard<std::recursive_mutex> lock(g_dxvk_mu);
    ensure_configured();
    if (ps_vk_router_is_active()) return ps_vk_router_create_vol_in_mem(src, len);
    if (!g_dxvk_dev) return 0;
    if (src && len >= 128u && mem_is_committed(src) && mem_range_committed(src, len)) {
        uint32_t real_tex = 0;
        if (ps_d3d9_upload_volume_dds(g_dxvk_dev, g_mem + src, len, &real_tex) && real_tex) {
            return real_tex;
        }
    }
    static int nlog = 0;
    if (nlog++ < 8) {
        uint32_t magic = (src && mem_is_committed(src)) ? MR32(src) : 0;
        char msg[160];
        snprintf(msg, sizeof msg, "dxvk_glue: D3DXCreateVolumeTextureFromFileInMemory src=%08x len=%u magic=%08x (fallback 1x1x1 dummy)", src, len, magic);
        plat_fatal_log(msg);
    }
    uint32_t out_va = dxvk_alloc(4);
    if (!out_va) return 0;
    MR32(out_va) = 0;
    uint32_t token = 0x7e000000u + 2u * 4096u + 24u * 16u; /* CreateVolumeTexture */
    uint32_t args[16] = { g_dxvk_dev, 1u, 1u, 1u, 1u, 0u, 21u /* A8R8G8B8 */, 1u /* MANAGED */, out_va, 0u };
    uint32_t argc = 10;
    uint32_t tex = 0;
    try {
        uint32_t hr = dispatchGuestD3D9(token, args, &argc);
        if (hr == 0) {
            tex = MR32(out_va);
            if (tex) ps_d3d9_fill_volume_tex_1x1(tex, 0xFF808080u);
        }
    } catch (const std::exception &e) {
        char msg[256];
        snprintf(msg, sizeof msg, "dxvk_ps_create_vol_dummy exc: %s", e.what());
        plat_fatal_log(msg);
    }
    dxvk_free(out_va);
    return tex;
}

static std::atomic<int> g_dxvk_mt{0};
static pthread_t g_dxvk_owner{};
static std::atomic<int> g_dxvk_have_owner{0};
static std::atomic<int> g_dxvk_pinned{0};
extern "C" { thread_local uint32_t g_d3d9_guest_ret = 0; }

extern "C" int ps_dxvk_is_fast_owner(void) {
    return __builtin_expect(
        !g_dxvk_mt.load(std::memory_order_relaxed) &&
        g_dxvk_have_owner.load(std::memory_order_relaxed) &&
        pthread_equal(pthread_self(), g_dxvk_owner), 1);
}
extern "C" void ps_dxvk_note_nat_m82(void) {
    g_dxvk_calls++;
    g_dxvk_mcnt[82]++;
}
extern "C" void ps_dxvk_note_nat_m81(void) {
    g_dxvk_calls++;
    g_dxvk_mcnt[81]++;
}

extern "C" void dxvk_ps_dispatch(CPU *c, uint32_t token) {
    uint32_t kind = (token - 0x7e000000u) >> 12;
    uint32_t method = (token >> 4) & 0xffu;
    if (__builtin_expect(kind == 1 && method == 16, 0)) {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!g_live_win.load() && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        ANativeWindow *w = g_live_win.load();
        if (w) {
            setD3D9HostWindow(w);
            acknowledgeD3D9Surface(true);
        }
    }
    if (__builtin_expect(kind == 2 && method == 17, 0)) {
        if (g_mem && mem_is_committed(0x00fec280u)) {
            static uint32_t s_prev_fec = 0xffffffffu;
            static uint32_t s_fec_f = 0u;
            static uint32_t s_fec_logs = 0u;
            static int s_fec_saw_1to0 = 0;
            uint32_t cur = MR32(0x00fec280u);
            if (__builtin_expect(cur != s_prev_fec && (s_fec_logs < 16u || cur == 0x20000000u), 0)) {
                char msg[256];
                snprintf(msg, sizeof msg,
                         "WATCH fec280: %08x -> %08x (f=%u) | eV0=%08x 270=%08x 284=%08x aa9638=%08x",
                         s_prev_fec, cur, s_fec_f,
                         MR32(0x00fec060u), MR32(0x00fec270u), MR32(0x00fec284u), MR32(0x00aa9638u));
                plat_fatal_log(msg);
                if (s_prev_fec == 1u && cur == 0u) s_fec_saw_1to0 = 1;
                s_prev_fec = cur;
                ++s_fec_logs;
            }
            if (s_fec_saw_1to0 && g_watch_fec_en.load(std::memory_order_relaxed)) {
                ps_arm_fec_watch(1);
                ps_rearm_fec_watch();
            }
            ++s_fec_f;
        }
    }
    /* Pin render thread to the highest-frequency Prime core (big.LITTLE). */
    pthread_t self = pthread_self();
    int owner_ok = 0;
    if (__builtin_expect(g_dxvk_have_owner.load(std::memory_order_relaxed), 1)) {
        if (pthread_equal(self, g_dxvk_owner)) {
            owner_ok = 1;
        } else if (!g_dxvk_mt.exchange(1, std::memory_order_relaxed)) {
            plat_fatal_log("dxvk_glue: WARNING multiple threads calling D3D9 (keeping mutex)");
        }
    } else if (kind == 2 && method == 17) {
        g_dxvk_owner = self;
        g_dxvk_have_owner.store(1, std::memory_order_release);
        if (!g_dxvk_pinned.exchange(1)) {
            load_rt_cfg_once();
            pin_current_thread_big("RenderThread", g_rt_pin_mode.load(std::memory_order_relaxed));
            adpf_register_tid(true, g_live_win.load());
        }
    }

    uint32_t sp = c->esp;
    uint32_t sp_args = sp + 4u;
    int fast_stack = ((sp_args & 0x3fffu) <= (0x4000u - 64u)) && mem_is_committed(sp);

    if (__builtin_expect(ps_vk_router_is_active(), 1)) {
        if (__builtin_expect(kind == 2 && fast_stack, 1)) {
            const uint32_t *ap = reinterpret_cast<const uint32_t *>(g_mem + sp_args);
            uint32_t fac = 0;
            if (method == 57u) {
                if (ps_vk_router_try_fast_sm(57u, ap[1], ap[2], 0u, nullptr)) fac = 3u;
            } else if (method == 65u) {
                if (ps_vk_router_try_fast_sm(65u, ap[1], ap[2], 0u, nullptr)) fac = 3u;
            } else if (method == 69u) {
                if (ps_vk_router_try_fast_sm(69u, ap[1], ap[2], ap[3], nullptr)) fac = 4u;
            } else if (method == 92u || method == 107u) {
                if (ps_vk_router_try_fast_sm(method, ap[1], 0u, 0u, nullptr)) fac = 2u;
            } else if (method == 94u || method == 109u) {
                uint32_t sr = ap[1], p = ap[2], cnt = ap[3], bytes = cnt * 16u;
                if (cnt && cnt <= 256u && sr <= 256u - cnt && p &&
                    ((p >> 14) == ((p + bytes - 1u) >> 14)) && mem_is_committed(p) &&
                    ps_vk_router_try_fast_sm(method, sr, 0u, cnt, reinterpret_cast<const float *>(g_mem + p))) {
                    fac = 4u;
                }
            } else if (method == 100u) {
                ps_vk_router_set_stream_source(ap[1], ap[2], ap[3], ap[4]);
                fac = 5u;
            } else if (method == 104u) {
                ps_vk_router_set_indices(ap[1]);
                fac = 2u;
            } else if (method == 87u) {
                ps_vk_router_set_vertex_decl(ap[1]);
                fac = 2u;
            }
            if (fac) {
                c->eax = 0;
                c->eip = *reinterpret_cast<const uint32_t *>(g_mem + sp);
                c->esp = sp + 4u + 4u * fac;
                return;
            }
        }
        if (__builtin_expect(kind == 1 && method == 16, 0)) {
            ANativeWindow *lw = g_live_win.load();
            if (lw) {
                int32_t ww = ANativeWindow_getWidth(lw);
                int32_t wh = ANativeWindow_getHeight(lw);
                ps_vk_router_set_window(lw, ww > 0 ? (uint32_t)ww : 2400u, wh > 0 ? (uint32_t)wh : 1080u);
            }
        }
        uint32_t ret = fast_stack ? *reinterpret_cast<const uint32_t *>(g_mem + sp) : (mem_is_committed(sp) ? MR32(sp) : 0);
        uint32_t args[16] = {};
        if (fast_stack) {
            memcpy(args, g_mem + sp_args, 64u);
        } else {
            for (uint32_t i = 0; i < 16; i++) {
                uint32_t a = sp_args + 4u * i;
                if (mem_is_committed(a)) args[i] = MR32(a);
            }
        }
        uint32_t argc = 1;
        uint32_t hr = ps_vk_router_dispatch(token, args, &argc);
        if (__builtin_expect(kind == 2 && method == 17, 0)) {
            adpf_on_present(g_live_win.load());
        }
        if (__builtin_expect(kind == 1 && method == 16 && hr == 0 && args[6] && mem_is_committed(args[6]), 0)) {
            g_dxvk_dev = MR32(args[6]);
            char msg[128];
            snprintf(msg, sizeof msg, "ps_vk_router: captured IDirect3DDevice9 = 0x%08x", g_dxvk_dev);
            plat_fatal_log(msg);
        }
        c->eax = hr;
        c->eip = ret;
        c->esp = sp + 4u + 4u * argc;
        return;
    }

    /* Ultra-fast redundant/lazy state bypass for single-owner render thread (no mutex, no timer). */
    if (__builtin_expect(owner_ok && !g_dxvk_mt.load(std::memory_order_relaxed) && kind == 2 && fast_stack, 1)) {
        const uint32_t *args_p = reinterpret_cast<const uint32_t *>(g_mem + sp_args);
        int src_ok = 1;
        if (method == 94 || method == 109) {
            uint32_t sr = args_p[1], p = args_p[2], cnt = args_p[3];
            uint32_t bytes = cnt * 16u;
            src_ok = (cnt && cnt <= 256u && sr <= 256u - cnt && p && ((p >> 14) == ((p + bytes - 1u) >> 14)) && mem_is_committed(p));
        }
        uint32_t fac = 0;
        if (src_ok && d3d9_bridge_try_fast_state(method, args_p, &fac)) {
            g_dxvk_calls++;
            uint32_t bid = method < 128u ? method : 128u;
            g_dxvk_mcnt[bid]++;
            c->eax = 0;
            c->eip = *reinterpret_cast<const uint32_t *>(g_mem + sp);
            c->esp = sp + 4u + 4u * fac;
            return;
        }
    }

    int need_lock = !(owner_ok && !g_dxvk_mt.load(std::memory_order_relaxed));
    if (need_lock) g_dxvk_mu.lock();

    /* Time rare/blocking calls 1:1 (fixes 16x bogus m17 Present reporting); sample hot calls 1/16. */
    static uint32_t s_prof_n = 0;
    int _exact = (kind == 2 && (method == 17 || method == 16 || method == 23 || method == 24 || method == 25 || method == 28 || method == 29));
    int _samp = _exact ? 2 : (((++s_prof_n & 15u) == 0u) ? 1 : 0);
    struct timespec _ts0;
    if (_samp) clock_gettime(CLOCK_MONOTONIC, &_ts0);

    uint32_t ret = fast_stack ? *reinterpret_cast<const uint32_t *>(g_mem + sp) : (mem_is_committed(sp) ? MR32(sp) : 0);
    uint32_t args[16] = {};
    if (fast_stack) {
        memcpy(args, g_mem + sp_args, 64u);
    } else {
        for (uint32_t i = 0; i < 16; i++) {
            uint32_t a = sp_args + 4u * i;
            if (mem_is_committed(a)) args[i] = MR32(a);
        }
    }
    uint32_t argc = 1;
    uint32_t hr = 0x80004005u; /* E_FAIL */
    g_d3d9_guest_ret = ret;
    try {
        hr = dispatchGuestD3D9(token, args, &argc);
        if (__builtin_expect(kind == 1 && method == 16 && hr == 0 && args[6] && mem_is_committed(args[6]), 0)) {
            g_dxvk_dev = MR32(args[6]);
            char msg[128];
            snprintf(msg, sizeof msg, "dxvk_glue: captured IDirect3DDevice9 = 0x%08x", g_dxvk_dev);
            plat_fatal_log(msg);
        }
        if (__builtin_expect((int32_t)hr < 0, 0)) {
            int is_lock = ((kind == 3 || kind == 4 || kind == 14) && method == 19) ||
                          (kind == 5 && method == 13) || (kind == 15 && method == 9);
            int is_create = (kind == 2 && (method == 23 || method == 24 || method == 25));
            static int hr_err_n = 0;
            if ((is_lock || is_create) && hr_err_n++ < 20) {
                char msg[256];
                snprintf(msg, sizeof msg, "dxvk_ps_dispatch FAIL kind=%u method=%u obj=%08x a1=%08x a2=%08x hr=%08x",
                         kind, method, args[0], args[1], args[2], hr);
                plat_fatal_log(msg);
            }
        }
    } catch (const std::exception &e) {
        static int err_n = 0;
        if (err_n++ < 20) {
            char stk[128] = ""; int sp_p = 0;
            for (uint32_t off = 4u; off <= 256u && sp_p < (int)sizeof stk - 12; off += 4u) {
                uint32_t a = sp + off;
                if (!mem_is_committed(a)) break;
                uint32_t v = MR32(a);
                if (v >= 0x00401000u && v < 0x00967000u)
                    sp_p += snprintf(stk + sp_p, sizeof stk - (size_t)sp_p, " %08x", v);
            }
            char msg[384];
            snprintf(msg, sizeof msg, "dxvk_ps_dispatch kind=%u method=%u obj=%08x a1=%08x a2=%08x ret=%08x stk=[%s] exc: %s",
                     kind, method, args[0], args[1], args[2], ret, stk, e.what());
            plat_fatal_log(msg);
        }
    }
    uint32_t _bid = (kind == 2 && method < 128u) ? method : (128u + (kind & 127u));
    g_dxvk_calls++;
    g_dxvk_mcnt[_bid]++;
    if (_samp) {
        struct timespec _ts1;
        clock_gettime(CLOCK_MONOTONIC, &_ts1);
        uint64_t _mult = (_samp == 2) ? 1ull : 16ull;
        uint64_t _dt = ((uint64_t)(_ts1.tv_sec - _ts0.tv_sec) * 1000000000ull + (uint64_t)(_ts1.tv_nsec - _ts0.tv_nsec)) * _mult;
        g_dxvk_ns += _dt;
        g_dxvk_mns[_bid] += _dt;
    }
    if (need_lock) g_dxvk_mu.unlock();
    c->eax = hr;
    c->eip = ret;
    c->esp = sp + 4u + 4u * argc;
}
