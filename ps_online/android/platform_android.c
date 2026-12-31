/* Android platform layer for ps_online (NFSProStreet_online architecture on arm64-v8a). */
#include "rt.h"
#include "platform.h"

#include <aaudio/AAudio.h>
#include <android/asset_manager.h>
#include <android/input.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <dirent.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

extern int ps_online_main(int argc, char **argv);

static const char *TAG = "NFSPS_ON";
static int g_log_fd = -1;
static pthread_mutex_t g_win_lock = PTHREAD_MUTEX_INITIALIZER;
static ANativeWindow *g_window = NULL;
static AAssetManager *g_asset_mgr = NULL;
AAssetManager *plat_get_asset_manager(void) { return g_asset_mgr; }
static _Atomic int g_running = 0;
static _Atomic int g_app_paused = 0;
static _Atomic int g_hw_up = 0, g_hw_down = 0, g_hw_left = 0, g_hw_right = 0;
static _Atomic int g_hw_enter = 0, g_hw_esc = 0, g_hw_space = 0;
static _Atomic uint64_t g_esc_pulse_until_ns = 0;
static _Atomic uint64_t g_up_pulse_until_ns = 0;
static _Atomic uint64_t g_down_pulse_until_ns = 0;
static _Atomic uint64_t g_enter_pulse_until_ns = 0;
static _Atomic int g_gamepad_connected = 0;
static _Atomic int g_shift_swipe_invert = 0;
static _Atomic uint64_t g_swipe_anim_until_ns = 0;
static _Atomic int g_swipe_anim_dir = 0; /* +1=up, -1=down */
static _Atomic float g_swipe_drag_dy = 0.0f;

static uint64_t now_ns(void);

__attribute__((visibility("default")))
void Java_com_nfsps_online_launcher_GameActivity_nativePushEscPulse(void *env, void *cls) {
    (void)env; (void)cls;
    atomic_store(&g_esc_pulse_until_ns, now_ns() + 80000000ull);
}

static _Atomic int g_reward_sel = 0;
static _Atomic int g_reward_was_active = 0;

static int fe_has_pkg_substr(const char *sub1, const char *sub2) {
    if (!g_mem || !mem_is_committed(0x00ab27d8u)) return 0;
    uint32_t cfeng = MR32(0x00ab27d8u);
    if (!cfeng || !mem_is_committed(cfeng)) return 0;
    uint32_t fe = MR32(cfeng);
    if (!fe || !mem_is_committed(fe + 0xe0u)) return 0;
    uint32_t cnt = MR32(fe + 0xdcu), node = MR32(fe + 0xe0u);
    for (uint32_t i = 0; i < cnt && i < 64u && node && mem_is_committed(node + 0x24u); i++) {
        uint32_t p = MR32(node + 0x0cu);
        if (p && mem_is_committed(p + 1u)) {
            char name[64];
            size_t k = 0;
            while (k < sizeof(name) - 1 && mem_is_committed(p + (uint32_t)k)) {
                char c = (char)g_mem[p + k];
                if (!c) break;
                name[k++] = c;
            }
            name[k] = 0;
            if (name[0] && ((sub1 && strcasestr(name, sub1) != NULL)
                         || (sub2 && strcasestr(name, sub2) != NULL))) {
                return 1;
            }
        }
        node = MR32(node + 4u);
    }
    return 0;
}

__attribute__((visibility("default")))
void Java_com_nfsps_online_launcher_GameActivity_nativePushMenuKey(void *env, void *cls, int key) {
    (void)env; (void)cls;
    uint64_t until = now_ns() + 80000000ull;
    if (key == 0) {
        atomic_store(&g_reward_sel, 0);
        atomic_store(&g_up_pulse_until_ns, until);
    } else if (key == 1) {
        atomic_store(&g_reward_sel, 1);
        atomic_store(&g_down_pulse_until_ns, until);
    } else if (key == 2) {
        atomic_store(&g_enter_pulse_until_ns, until);
    }
}

void plat_fatal_log(const char *msg);

__attribute__((visibility("default")))
int Java_com_nfsps_online_launcher_GameActivity_nativeShouldShowMenuDpad(void *env, void *cls) {
    (void)env; (void)cls;
    int hit = fe_has_pkg_substr("FE_SelectRewardCar", "FEMarkerSelection");
    static int s_prev_hit = -1;
    if (hit != s_prev_hit) {
        s_prev_hit = hit;
        char msg[64];
        snprintf(msg, sizeof msg, "menu_dpad: show=%d", hit);
        plat_fatal_log(msg);
    }
    return hit;
}

__attribute__((visibility("default")))
void Java_com_nfsps_online_launcher_GameActivity_nativeSetGamepadConnected(void *env, void *cls, int connected) {
    (void)env; (void)cls;
    atomic_store(&g_gamepad_connected, connected ? 1 : 0);
}
static _Atomic int g_win_w = 2400, g_win_h = 1080;
static _Atomic int g_bb_w = 800, g_bb_h = 600;
static _Atomic int g_mouse_lmb_held = 0;
static _Atomic uint64_t g_mouse_click_at_ns = 0;
static _Atomic uint64_t g_mouse_click_until_ns = 0;
static float g_touch_last_nx = 0.5f, g_touch_last_ny = 0.5f;

extern void win32_post_mouse(float nx, float ny, int evt);
extern void win32_post_char(uint32_t ch);
void plat_fatal_log(const char *msg);
static uint64_t now_ns(void);

__attribute__((visibility("default")))
void Java_com_nfsps_online_launcher_GameActivity_nativePostChar(void *env, void *cls, int ch) {
    (void)env; (void)cls;
    if (ch > 0 && ch < 128) {
        win32_post_char((uint32_t)ch);
    }
}

__attribute__((visibility("default")))
int Java_com_nfsps_online_launcher_GameActivity_nativeShouldAutoKeyboard(void *env, void *cls) {
    (void)env; (void)cls;
    if (!g_mem || !mem_is_committed(0xabb510u)) return 0;
    if (MR32(0xabb510u) == 6u) return 0;
    /* Primary trigger: global FEKeyboardInput singleton (vtable 0x00975028 at 0x00A55248).
     * FEKeyboardInput::IsActive() (0x0058da80) checks *(uint32_t*)(0x00A55248 + 0x27C) != 0.
     * Return the active widget pointer so switching field A -> B re-triggers auto-open.
     * Also wait past FEKeyboardInput::NotifyChar's 30-frame startup grace period (+0x280/+0x284). */
    if (mem_is_committed(0x00a554c4u)) {
        uint32_t ptr = MR32(0x00a554c4u);
        if (ptr != 0u) {
            int ready = 1;
            if (mem_is_committed(0x00a554c8u) && mem_is_committed(0x00a554ccu)) {
                ready = (g_mem[0x00a554ccu] != 0u || MR32(0x00a554c8u) >= 0x1eu);
            }
            if (ready) return (int)(ptr & 0x7fffffffu) ? (int)(ptr & 0x7fffffffu) : 1;
            return 0;
        }
    }
    if (!mem_is_committed(0x00ab27d8u)) return 0;
    uint32_t cfeng = MR32(0x00ab27d8u);
    if (!cfeng || !mem_is_committed(cfeng)) return 0;
    uint32_t fe = MR32(cfeng);
    if (!fe || !mem_is_committed(fe + 0xe0u)) return 0;
    uint32_t cnt = MR32(fe + 0xdcu), node = MR32(fe + 0xe0u);
    for (uint32_t i = 0; i < cnt && i < 64u && node && mem_is_committed(node + 0x24u); i++) {
        uint32_t p = MR32(node + 0x0cu);
        if (p && mem_is_committed(p + 1u)) {
            char name[64];
            size_t k = 0;
            while (k < sizeof(name) - 1 && mem_is_committed(p + (uint32_t)k)) {
                char c = (char)g_mem[p + k];
                if (!c) break;
                name[k++] = c;
            }
            name[k] = 0;
            if (name[0] && (strcasestr(name, "Keyboard") != NULL || strcasestr(name, "CDKey") != NULL)) {
                return 1;
            }
        }
        node = MR32(node + 4u);
    }
    return 0;
}

__attribute__((visibility("default")))
int Java_com_nfsps_online_launcher_GameActivity_nativeIsInRace(void *env, void *cls) {
    (void)env; (void)cls;
    if (!g_mem || !mem_is_committed(0xabb510u)) return 0;
    return MR32(0xabb510u) == 6u ? 1 : 0;
}

typedef struct {
    float x0, y0, x1, y1;
    uint32_t color_idle;
    uint32_t color_down;
    int pressed;
    int icon_id;
    char label[4];
} TouchBtnState;

/* Icon indices matching touch_icons.h (26 icons, 192x192 supersampled SVG-sharp ProStreet style) */
enum {
    ICO_LEFT = 0, ICO_RIGHT = 1, ICO_BRAKE = 2, ICO_GAS = 3, ICO_PAUSE = 4,
    ICO_HANDBRAKE = 5, ICO_SHIFT_DOWN = 6, ICO_SHIFT_UP = 7,
    ICO_GEAR_R = 8, ICO_GEAR_N = 9, ICO_GEAR_1 = 10, ICO_GEAR_2 = 11,
    ICO_GEAR_3 = 12, ICO_GEAR_4 = 13, ICO_GEAR_5 = 14, ICO_GEAR_6 = 15,
    ICO_NITRO = 16, ICO_SWIPE_SHIFT = 17, ICO_CLUTCH = 18,
    ICO_CAM_CHANGE = 19, ICO_RESET_CAR = 20, ICO_LOOKBACK = 21,
    ICO_TOGGLE_MINIMAP = 22, ICO_TOGGLE_BESTLINE = 23, ICO_TOGGLE_ARROWS = 24,
    ICO_TOGGLE_LEADERBOARD = 25
};

/* shift_mode in /sdcard/nfsps/rt_cfg.txt:
 *   0=auto, 1=manual H-pattern, 2=sequential buttons (default), 3=sequential swipes */
static _Atomic int g_shift_mode = 2;
static int g_shift_mode_loaded = 0;
static int get_shift_mode(void) {
    if (!g_shift_mode_loaded) {
        g_shift_mode_loaded = 1;
        FILE *f = fopen("/storage/emulated/0/nfsps/rt_cfg.txt", "r");
        if (f) {
            char line[128];
            while (fgets(line, sizeof line, f)) {
                int v = 0;
                if (sscanf(line, "shift_mode=%d", &v) == 1 && v >= 0 && v <= 3) {
                    atomic_store(&g_shift_mode, v);
                } else if (sscanf(line, "shift_swipe_invert=%d", &v) == 1) {
                    atomic_store(&g_shift_swipe_invert, v ? 1 : 0);
                }
            }
            fclose(f);
        }
    }
    return atomic_load(&g_shift_mode);
}

/* Logical driving buttons (multi-touch). Active layout depends on shift_mode.
 * BTN_NITRO appears dynamically high above BTN_GAS only while gas is held. */
enum {
    BTN_LEFT = 0, BTN_RIGHT = 1, BTN_BRAKE = 2, BTN_GAS = 3,
    BTN_PAUSE = 4, BTN_HANDBRAKE = 5,
    BTN_SHIFT_DOWN = 6, BTN_SHIFT_UP = 7,
    BTN_GEAR_R = 8, BTN_GEAR_N = 9, BTN_GEAR_1 = 10, BTN_GEAR_2 = 11,
    BTN_GEAR_3 = 12, BTN_GEAR_4 = 13, BTN_GEAR_5 = 14, BTN_GEAR_6 = 15,
    BTN_NITRO = 16, BTN_SWIPE_SHIFT = 17, BTN_CLUTCH = 18,
    BTN_CAM_CHANGE = 19, BTN_RESET_CAR = 20, BTN_LOOKBACK = 21,
    BTN_TOGGLE_MINIMAP = 22, BTN_TOGGLE_BESTLINE = 23, BTN_TOGGLE_ARROWS = 24,
    BTN_TOGGLE_LEADERBOARD = 25,
    BTN_COUNT = 26
};
static struct {
    const char *id;
    float cx, cy, size_h;
    int icon;
    char lbl;
    uint8_t enabled;
} g_drv_defs[BTN_COUNT] = {
    /* Core driving buttons (always shown in race, except BTN_NITRO which is gas-held only) */
    { "left",               0.075f, 0.83f,  0.20f,  ICO_LEFT,               '<', 1 },
    { "right",              0.190f, 0.83f,  0.20f,  ICO_RIGHT,              '>', 1 },
    { "brake",              0.795f, 0.85f,  0.18f,  ICO_BRAKE,              'B', 1 },
    { "gas",                0.920f, 0.80f,  0.22f,  ICO_GAS,                '^', 1 },
    { "pause",              0.042f, 0.085f, 0.11f,  ICO_PAUSE,              'P', 1 },
    { "handbrake",          0.705f, 0.87f,  0.135f, ICO_HANDBRAKE,          'H', 1 },
    /* Sequential buttons (shift_mode == 2) */
    { "shift_down",         0.800f, 0.61f,  0.135f, ICO_SHIFT_DOWN,         '-', 1 },
    { "shift_up",           0.800f, 0.44f,  0.135f, ICO_SHIFT_UP,           '+', 1 },
    /* Manual H-pattern shifter (shift_mode == 1): compact right-side gate */
    { "gear_r",             0.720f, 0.36f,  0.105f, ICO_GEAR_R,             'R', 1 },
    { "gear_n",             0.785f, 0.36f,  0.105f, ICO_GEAR_N,             'N', 1 },
    { "gear_1",             0.720f, 0.49f,  0.105f, ICO_GEAR_1,             '1', 1 },
    { "gear_2",             0.785f, 0.49f,  0.105f, ICO_GEAR_2,             '2', 1 },
    { "gear_3",             0.850f, 0.49f,  0.105f, ICO_GEAR_3,             '3', 1 },
    { "gear_4",             0.720f, 0.62f,  0.105f, ICO_GEAR_4,             '4', 1 },
    { "gear_5",             0.785f, 0.62f,  0.105f, ICO_GEAR_5,             '5', 1 },
    { "gear_6",             0.850f, 0.62f,  0.105f, ICO_GEAR_6,             '6', 1 },
    /* Dynamic Nitro (high above gas, visible only while gas is held) */
    { "nitro",              0.920f, 0.47f,  0.13f,  ICO_NITRO,              'N', 1 },
    /* Sequential swipe zone (shift_mode == 3): tall ergonomic right-side zone */
    { "swipe_shift",        0.875f, 0.44f,  0.28f,  ICO_SWIPE_SHIFT,        'S', 1 },
    /* Manual clutch pedal (shown only when in-game transmission == Manual + Clutch) */
    { "clutch",             0.615f, 0.87f,  0.135f, ICO_CLUTCH,             'C', 1 },
    /* Default-ON utility buttons */
    { "cam_change",         0.945f, 0.10f,  0.105f, ICO_CAM_CHANGE,         'V', 1 },
    { "reset_car",          0.865f, 0.10f,  0.105f, ICO_RESET_CAR,          'R', 1 },
    /* Optional (default-OFF, user can add/remove in HUD Editor) */
    { "lookback",           0.785f, 0.10f,  0.105f, ICO_LOOKBACK,           'L', 0 },
    { "toggle_minimap",     0.120f, 0.085f, 0.095f, ICO_TOGGLE_MINIMAP,     'M', 0 },
    { "toggle_bestline",    0.195f, 0.085f, 0.095f, ICO_TOGGLE_BESTLINE,    'B', 0 },
    { "toggle_arrows",      0.270f, 0.085f, 0.095f, ICO_TOGGLE_ARROWS,      'A', 0 },
    { "toggle_leaderboard", 0.345f, 0.085f, 0.095f, ICO_TOGGLE_LEADERBOARD, 'T', 0 },
};
static float g_drv_base_size_h[BTN_COUNT];
static float g_hud_minimap_dx = 0.0f, g_hud_minimap_dy = 0.0f;
static float g_hud_tach_dx = 0.0f, g_hud_tach_dy = 0.0f;
static int g_hud_minimap_abs = 0, g_hud_tach_abs = 0;
static float g_hud_minimap_cx = 0.120f, g_hud_minimap_cy = 0.780f;
static float g_hud_tach_cx = 0.810f, g_hud_tach_cy = 0.920f;
static int g_touch_layout_loaded = 0;

static void load_touch_layout_once(void) {
    if (g_touch_layout_loaded) return;
    g_touch_layout_loaded = 1;
    for (int i = 0; i < BTN_COUNT; i++) g_drv_base_size_h[i] = g_drv_defs[i].size_h;
    FILE *f = fopen("/storage/emulated/0/nfsps/touch_layout.cfg", "r");
    if (!f) return;
    char line[160];
    while (fgets(line, sizeof line, f)) {
        char id[32] = {0};
        int cx_i = 0, cy_i = 0, sc_i = 1000, vis_i = 1;
        int dx_i = 0, dy_i = 0;
        if (sscanf(line, "btn=%31[^,],%d,%d,%d", id, &cx_i, &cy_i, &sc_i) == 4) {
            if (cx_i < 200) cx_i = 200; if (cx_i > 9800) cx_i = 9800;
            if (cy_i < 200) cy_i = 200; if (cy_i > 9800) cy_i = 9800;
            if (sc_i < 500) sc_i = 500; if (sc_i > 2000) sc_i = 2000;
            for (int i = 0; i < BTN_COUNT; i++) {
                if (strcmp(g_drv_defs[i].id, id) == 0) {
                    g_drv_defs[i].cx = (float)cx_i / 10000.0f;
                    g_drv_defs[i].cy = (float)cy_i / 10000.0f;
                    g_drv_defs[i].size_h = g_drv_base_size_h[i] * ((float)sc_i / 1000.0f);
                    break;
                }
            }
        } else if (sscanf(line, "vis=%31[^,],%d", id, &vis_i) == 2) {
            for (int i = 0; i < BTN_COUNT; i++) {
                if (strcmp(g_drv_defs[i].id, id) == 0) {
                    g_drv_defs[i].enabled = vis_i ? 1u : 0u;
                    break;
                }
            }
        } else if (sscanf(line, "hud=%31[^,],%d,%d", id, &dx_i, &dy_i) == 3) {
            if (dx_i < -9000) dx_i = -9000; if (dx_i > 9000) dx_i = 9000;
            if (dy_i < -9000) dy_i = -9000; if (dy_i > 9000) dy_i = 9000;
            if (strcmp(id, "minimap") == 0) {
                g_hud_minimap_dx = (float)dx_i / 10000.0f;
                g_hud_minimap_dy = (float)dy_i / 10000.0f;
                g_hud_minimap_abs = 0;
            } else if (strcmp(id, "tach") == 0) {
                g_hud_tach_dx = (float)dx_i / 10000.0f;
                g_hud_tach_dy = (float)dy_i / 10000.0f;
                g_hud_tach_abs = 0;
            }
        } else if (sscanf(line, "hud_abs=%31[^,],%d,%d", id, &dx_i, &dy_i) == 3) {
            if (dx_i < 200) dx_i = 200; if (dx_i > 9800) dx_i = 9800;
            if (dy_i < 200) dy_i = 200; if (dy_i > 9800) dy_i = 9800;
            if (strcmp(id, "minimap") == 0) {
                g_hud_minimap_cx = (float)dx_i / 10000.0f;
                g_hud_minimap_cy = (float)dy_i / 10000.0f;
                g_hud_minimap_abs = 1;
            } else if (strcmp(id, "tach") == 0) {
                g_hud_tach_cx = (float)dx_i / 10000.0f;
                g_hud_tach_cy = (float)dy_i / 10000.0f;
                g_hud_tach_abs = 1;
            }
        }
    }
    fclose(f);
}

static _Atomic uint32_t g_drv_mask = 0;
static _Atomic int g_gas_ptr_id = -1;
static _Atomic int g_gas_nitro_active = 0;
static _Atomic int g_swipe_ptr_id = -1;
static float g_swipe_start_y = 0.0f;
static _Atomic uint64_t g_shift_up_until_ns = 0;
static _Atomic uint64_t g_shift_dn_until_ns = 0;

/* Track virtual selected gear (0=R, 1=N, 2..7=1..6) for UI highlight */
static _Atomic int g_cur_gear_idx = 1; /* N */

/* Exact default DIK scan codes verified from work/nfs.exe table 0x00a5df78 (stride 0x34):
 *   [0] GAS=UP(0xc8)/A(0x1e)  [1] BRAKE=DOWN(0xd0)/Z(0x2c)
 *   [2] LEFT=0xcb             [3] RIGHT=0xcd
 *   [4] HANDBRAKE=NUM0(0x52)  [5] NOS=N(0x31)
 *   [6] SHIFTDOWN=LCTRL(0x1d) [7] SHIFTUP=LSHIFT(0x2a)
 *   [8] CLUTCH=SPACE(0x39)    [9..16] SHIFTFIRST..SHIFTNEUTRAL = NONE by default
 * Auto-bind [9..16] directly into runtime table 0x00aba314 using DIK_NUMPAD1..8 (no conflicts
 * with 1..4 HUD toggles, C camera, B lookback, R reset). */
static const uint32_t k_hpattern_dik[8] = {
    0x47u, /* [0] BTN_GEAR_R -> [15] SHIFTREVERSE -> NUMPAD7 */
    0x48u, /* [1] BTN_GEAR_N -> [16] SHIFTNEUTRAL -> NUMPAD8 */
    0x4fu, /* [2] BTN_GEAR_1 -> [9]  SHIFTFIRST   -> NUMPAD1 */
    0x50u, /* [3] BTN_GEAR_2 -> [10] SHIFTSECOND  -> NUMPAD2 */
    0x51u, /* [4] BTN_GEAR_3 -> [11] SHIFTTHIRD   -> NUMPAD3 */
    0x4bu, /* [5] BTN_GEAR_4 -> [12] SHIFTFOURTH  -> NUMPAD4 */
    0x4cu, /* [6] BTN_GEAR_5 -> [13] SHIFTFIFTH   -> NUMPAD5 */
    0x4du, /* [7] BTN_GEAR_6 -> [14] SHIFTSIXTH   -> NUMPAD6 */
};
static const int k_hpattern_act_idx[8] = { 15, 16, 9, 10, 11, 12, 13, 14 };

static void ensure_game_gear_bindings(void) {
    if (!g_mem) return;
    static int s_logged = 0;
    int patched = 0;
    for (int g = 0; g < 8; g++) {
        uint32_t slot_ptr_va = (uint32_t)k_hpattern_act_idx[g] * 8u + 0x00aba314u;
        if (!mem_is_committed(slot_ptr_va)) continue;
        uint32_t entry_va = MR32(slot_ptr_va);
        if (!entry_va || !mem_is_committed(entry_va + 12u)) continue;
        uint32_t dev = MR32(entry_va + 0u);
        uint32_t dik = MR32(entry_va + 4u);
        if (dev != 1u || dik != k_hpattern_dik[g]) {
            MR32(entry_va + 0u) = 1u;
            MR32(entry_va + 4u) = k_hpattern_dik[g];
            MR32(entry_va + 8u) = 0u;
            patched++;
        }
    }
    if (patched > 0 && !s_logged) {
        s_logged = 1;
        char msg[128];
        snprintf(msg, sizeof msg, "kbd_autobind: auto-bound %d direct H-pattern gear slots (NUMPAD1..8)", patched);
        plat_fatal_log(msg);
    }
}

/* Exact mirror of DALOptionsCommands::GetTransmission::Execute (sub_0053b800)
 * + LocalPlayer::GetSettings (sub_004d0020)
 * + GRace::GetRaceType (sub_00682590)
 * Returns: 0 = Automatic, 1 = Manual, 2 = Manual + Clutch, -1 = unavailable. */
static int ps_game_get_transmission_mode(void) {
    if (!g_mem) return -1;
    if (!mem_is_committed(0x00ab0eacu) || !mem_is_committed(0x00ace444u) ||
        !mem_is_committed(0x00ace44cu) || !mem_is_committed(0x00ab9d7cu))
        return -1;

    uint32_t players = MR32(0x00ace44cu);
    uint32_t p_arr   = MR32(0x00ace444u);
    if (players == 0u || !p_arr || !mem_is_committed(p_arr)) return -1;
    uint32_t p0 = MR32(p_arr);
    if (!p0 || !mem_is_committed(p0 + 0x20u)) return -1;
    uint32_t p0_vt = MR32(p0);
    int32_t s_idx = (int32_t)MR32(p0 + 0x1cu);
    if (s_idx < 0 || s_idx > 16) s_idx = 0;

    uint32_t prof = MR32(0x00ab0eacu);
    if (!prof) return -1;
    uint32_t settings = prof + 0x90990u + (uint32_t)s_idx * 0x4cu;
    if (!mem_is_committed(settings + 0x30u)) return -1;

    uint32_t g_race = MR32(0x00ab9d7cu);
    if (!g_race || !mem_is_committed(g_race + 0x2d08u)) return -1;
    uint32_t race = MR32(g_race + 0x2d04u);
    if (!race || !mem_is_committed(race + 0x08u)) return -1;
    uint32_t p4 = MR32(race + 0x04u);
    if (!p4 || !mem_is_committed(p4 + 0x24u)) return -1;
    int32_t race_mode = (int8_t)MR8(p4 + 0x23u);
    int trans = 0;
    if (race_mode >= 0 && race_mode <= 31) {
        static const uint8_t k_tbl[32] = {
            0,0,0,0,0,0,          /* 0..5   -> case 0 (+0x2e) */
            1,1,1,1,1,1,1,1,1,    /* 6..14  -> case 1 (+0x23) */
            4,                    /* 15     -> auto */
            2,2,2,2,2,2,          /* 16..21 -> case 2 (Drag: +0x2c==1 ? 2 : 1) */
            4,                    /* 22     -> auto */
            3,3,3,3,3,3,3,3,3     /* 23..31 -> case 3 (+0x28) */
        };
        switch (k_tbl[race_mode]) {
            case 0: trans = (int)MR8(settings + 0x2eu); break;
            case 1: trans = (int)MR8(settings + 0x23u); break;
            case 2: trans = (MR8(settings + 0x2cu) == 1u) ? 2 : 1; break;
            case 3: trans = (int)MR8(settings + 0x28u); break;
            default: trans = 0; break;
        }
    }
    if (trans < 0 || trans > 2) trans = 0;
    static int s_last_trans = -99, s_last_rm = -99;
    static uint32_t s_last_p0 = 0, s_last_vt = 0;
    if (trans != s_last_trans || race_mode != s_last_rm || p0 != s_last_p0 || p0_vt != s_last_vt) {
        s_last_trans = trans;
        s_last_rm = race_mode;
        s_last_p0 = p0;
        s_last_vt = p0_vt;
        char dbg[192];
        snprintf(dbg, sizeof dbg,
                 "trans_dbg: players=%u p0=%08x vt=%08x s_idx=%d prof=%08x rm=%d trans=%d (2e=%u 23=%u 2c=%u 28=%u)",
                 players, p0, p0_vt, s_idx, prof, race_mode, trans,
                 (unsigned)MR8(settings + 0x2eu), (unsigned)MR8(settings + 0x23u),
                 (unsigned)MR8(settings + 0x2cu), (unsigned)MR8(settings + 0x28u));
        plat_fatal_log(dbg);
    }
    return trans;
}

/* Static proof from work/nfs.exe:
 *   EEnterStagingWait (vtable 0x0098A668, ctor 0x006B1BD0) writes [0x00A581F4]:
 *     0 -> PRE_STAGING_GROUP_P2 (0x006135E0) : tire warmup / burnout phase
 *     1 -> POST_STAGING_P2      (0x0061C2F0) : post-staging (grip 0.33/0.66/0.95)
 *   ENISFlasherOn (vtable 0x0098A880, 0x0069BE96) writes 2 / 3 / 4.
 *   Initial value in .data is 5.
 * Gated strictly to Drag race modes (16..21) from GRace (0x00AB9D7C). */
static int ps_game_is_drag_burnout(void) {
    if (!g_mem || !mem_is_committed(0x00a581f4u) || !mem_is_committed(0x00ab9d7cu))
        return 0;
    uint32_t g_race = MR32(0x00ab9d7cu);
    if (!g_race || !mem_is_committed(g_race + 0x2d08u)) return 0;
    uint32_t race = MR32(g_race + 0x2d04u);
    if (!race || !mem_is_committed(race + 0x08u)) return 0;
    uint32_t p4 = MR32(race + 0x04u);
    if (!p4 || !mem_is_committed(p4 + 0x24u)) return 0;
    int32_t race_mode = (int8_t)MR8(p4 + 0x23u);
    if (race_mode < 16 || race_mode > 21) return 0;
    return (MR32(0x00a581f4u) == 0u) ? 1 : 0;
}

static int btn_visible_in_mode(int i, int mode) {
    load_touch_layout_once();
    if (!g_drv_defs[i].enabled) return 0;
    if (ps_game_is_drag_burnout()) {
        return (i == BTN_GAS || i == BTN_PAUSE);
    }
    if (i <= BTN_HANDBRAKE || i >= BTN_CAM_CHANGE) return 1;
    if (i == BTN_NITRO) return (atomic_load(&g_gas_ptr_id) >= 0);
    /* Strictly gated by in-game transmission setting: 0=auto, 1=manual, 2=manual+clutch */
    int trans = ps_game_get_transmission_mode();
    if (trans <= 0) return 0; /* Auto or unknown: hide all gearbox + clutch */
    if (i == BTN_CLUTCH) return (trans == 2);
    if (mode == 1) return (i >= BTN_GEAR_R && i <= BTN_GEAR_6);
    if (mode == 2) return (i == BTN_SHIFT_DOWN || i == BTN_SHIFT_UP);
    if (mode == 3) return (i == BTN_SWIPE_SHIFT);
    return 0;
}

static void drv_btn_rect(int i, float *x0, float *y0, float *x1, float *y1) {
    load_touch_layout_once();
    int ww = atomic_load(&g_win_w), wh = atomic_load(&g_win_h);
    if (ww <= 0) ww = 2400;
    if (wh <= 0) wh = 1080;
    float sh = g_drv_defs[i].size_h;
    float sw = sh * ((float)wh / (float)ww); /* true circle/square on screen */
    *x0 = g_drv_defs[i].cx - sw * 0.5f;
    *x1 = g_drv_defs[i].cx + sw * 0.5f;
    *y0 = g_drv_defs[i].cy - sh * 0.5f;
    *y1 = g_drv_defs[i].cy + sh * 0.5f;
}

/* Safe read of active FE package name (same contract as autotest.c:top_package). */
static const char *fe_top_package(char *name, size_t cap) {
    if (!name || cap < 2) return "";
    name[0] = 0;
    if (!g_mem || !mem_is_committed(0x00ab27d8u)) return "";
    uint32_t cfeng = MR32(0x00ab27d8u);
    if (!cfeng || !mem_is_committed(cfeng)) return "";
    uint32_t fe = MR32(cfeng);
    if (!fe || !mem_is_committed(fe + 0xe0u)) return "";
    uint32_t cnt = MR32(fe + 0xdcu), node = MR32(fe + 0xe0u);
    for (uint32_t i = 0; i < cnt && i < 64u && node && mem_is_committed(node + 0x24u); i++) {
        if (MR32(node + 0x20u)) {
            uint32_t p = MR32(node + 0x0cu);
            size_t n = 0;
            while (n < cap - 1 && p + (uint32_t)n >= p && mem_is_committed(p + (uint32_t)n) && g_mem[p + n]) {
                name[n] = (char)g_mem[p + n];
                n++;
            }
            name[n] = 0;
            return name;
        }
        node = MR32(node + 4u);
    }
    return name;
}

static int is_menu_pkg(const char *pkg) {
    if (!pkg || !pkg[0]) return 0;
    static const char *const k_deny[] = {
        "RaceDay", "Pause", "PostRace", "Loading", "Dialog", "Option",
        "Tutorial", "Result", "Reward", "Matchup", "Standings", "Quit",
        "Confirm", "Garage", "CarSelect", "FE_", "Fe", "Splash", "TrackSelect", "Career",
        "Hub", "Shop", "Market", "Tuning", "Vinyl", "Paint", "Intro",
        "NIS", "Cutscene", "Replay", "Photo", "Leader", "Online",
        NULL
    };
    for (int i = 0; k_deny[i]; i++) {
        if (strstr(pkg, k_deny[i]) != NULL) return 1;
    }
    return 0;
}

/* Walk all loaded FEng packages (ignoring node+0x20 modal flag) to detect active race HUD. */
static int fe_has_hud_package(void) {
    if (!g_mem || !mem_is_committed(0x00ab27d8u)) return 0;
    uint32_t cfeng = MR32(0x00ab27d8u);
    if (!cfeng || !mem_is_committed(cfeng)) return 0;
    uint32_t fe = MR32(cfeng);
    if (!fe || !mem_is_committed(fe + 0xe0u)) return 0;
    uint32_t cnt = MR32(fe + 0xdcu), node = MR32(fe + 0xe0u);
    for (uint32_t i = 0; i < cnt && i < 64u && node && mem_is_committed(node + 0x24u); i++) {
        uint32_t p = MR32(node + 0x0cu);
        if (p && mem_is_committed(p + 3u)) {
            char h[5] = { (char)g_mem[p], (char)g_mem[p+1], (char)g_mem[p+2], (char)g_mem[p+3], 0 };
            if (strcasecmp(h, "HUD_") == 0) return 1;
        }
        node = MR32(node + 4u);
    }
    return 0;
}

static inline int is_race_active(void) {
    if (!g_mem || !mem_is_committed(0xabb510u)) return 0;
    uint32_t flow = MR32(0xabb510u);
    uint32_t players = mem_is_committed(0x00ace44cu) ? MR32(0x00ace44cu) : 0u;
    char pkg[64];
    fe_top_package(pkg, sizeof pkg);
    int has_hud = (flow == 6u && players > 0u) ? fe_has_hud_package() : 0;
    static int s_race_hud_seen = 0;
    if (flow != 6u || players == 0u) {
        s_race_hud_seen = 0;
    } else if (pkg[0] && (strstr(pkg, "Hub") || strstr(pkg, "Matchup") || strstr(pkg, "RaceDay") ||
                          strstr(pkg, "PostRace") || strstr(pkg, "Result") || strstr(pkg, "Loading"))) {
        s_race_hud_seen = 0;
    } else if (has_hud || (pkg[0] && strncasecmp(pkg, "HUD_", 4) == 0)) {
        s_race_hud_seen = 1;
    }
    /* Only show driving buttons after race HUD/NIS has appeared and exited into driving/countdown,
     * NOT on Race Day weekend hub, event matchup, loading screens, or pre-race NIS cutscenes. */
    int active = (flow == 6u) && (players > 0u) && s_race_hud_seen && !is_menu_pkg(pkg);
    static uint32_t s_last_flow = 0xffffffffu, s_last_pl = 0xffffffffu;
    static int s_last_act = -1, s_last_hud = -1;
    static char s_last_pkg[64] = {0};
    if (flow != s_last_flow || players != s_last_pl || active != s_last_act ||
        s_race_hud_seen != s_last_hud || strcmp(pkg, s_last_pkg) != 0) {
        s_last_flow = flow;
        s_last_pl = players;
        s_last_act = active;
        s_last_hud = s_race_hud_seen;
        snprintf(s_last_pkg, sizeof s_last_pkg, "%.63s", pkg);
        char dbg[192];
        snprintf(dbg, sizeof dbg, "touch_race_dbg: flow=%u players=%u hud=%d pkg='%s' active=%d",
                 flow, players, s_race_hud_seen, pkg, active);
        plat_fatal_log(dbg);
    }
    return active;
}

/* Relocate live FEng HUD objects (Minimap & MAIN_TAC_GAUGE).
 * Exact offsets verified directly from work/nfs.exe:
 *   FEObject::SetCenter (0x00628de0) -> data=*(obj+0x2c), CenterX=data+0x1c, CenterY=data+0x20,
 *     dirty flag *(obj+0x1c) |= 0x400000u, FEScript *(obj+0x4c) track type *(int8_t*)(tr+7)==7.
 *   FEPackage list: cfeng=MR32(0xab27d8), fe=MR32(cfeng), cnt=MR32(fe+0xdc), head=MR32(fe+0xe0),
 *     pkg->next=pkg+0x04, pkg->name=pkg+0x0c, pkg->first_obj=pkg+0x4c.
 *   FEObject: next=+0x04, hash=+0x10, type=+0x18 (5=FEGroup), first_child=+0x64.
 *   Minimap singleton: 0x00ab2db4 (child objs +0x1c,+0x20,+0x24,+0x2c; group +0x30).
 *   HUD_Tach root group: MAIN_TAC_GAUGE (bStringHash 0xab8a0643u). */
typedef struct {
    uint32_t obj_va;
    uint32_t data_va;
    float base_x, base_y;
    int logged;
} HudObjCache;

static HudObjCache g_mm_cache[5];
static HudObjCache g_tach_cache[90];
static uint32_t g_tach_rev_hashes[55];
static uint32_t g_boost_piece_hashes[16];
static int g_tach_hashes_init = 0;

static uint32_t fe_bstring_hash(const char *s) {
    uint32_t h = 0xffffffffu;
    while (*s) {
        h = h * 33u + (uint8_t)*s++;
    }
    return h;
}

static void init_tach_hashes(void) {
    if (g_tach_hashes_init) return;
    g_tach_hashes_init = 1;
    char buf[32];
    for (int i = 0; i < 55; i++) {
        snprintf(buf, sizeof buf, "REVPIECE_%d", i + 1);
        g_tach_rev_hashes[i] = fe_bstring_hash(buf);
    }
    for (int i = 0; i < 16; i++) {
        snprintf(buf, sizeof buf, "BOOSTPIECE_%d", i + 1);
        g_boost_piece_hashes[i] = fe_bstring_hash(buf);
    }
}

static int fe_obj_is_descendant(uint32_t root, uint32_t target, int depth) {
    if (!root || !target || depth > 12 || !mem_is_committed(root + 0x68u)) return 0;
    if (MR32(root + 0x18u) != 5u) return 0;
    uint32_t child = MR32(root + 0x64u);
    for (int i = 0; i < 128 && child && mem_is_committed(child + 0x1cu); i++) {
        if (child == target) return 1;
        if (MR32(child + 0x18u) == 5u && fe_obj_is_descendant(child, target, depth + 1))
            return 1;
        child = MR32(child + 0x04u);
    }
    return 0;
}

static uint32_t fe_find_in_tree(uint32_t obj, uint32_t want_hash, int depth) {
    if (!obj || depth > 12) return 0;
    for (int i = 0; i < 256 && obj && mem_is_committed(obj + 0x68u); i++) {
        if (MR32(obj + 0x10u) == want_hash && MR32(obj + 0x18u) < 0x100u)
            return obj;
        if (MR32(obj + 0x18u) == 5u) {
            uint32_t hit = fe_find_in_tree(MR32(obj + 0x64u), want_hash, depth + 1);
            if (hit) return hit;
        }
        obj = MR32(obj + 0x04u);
    }
    return 0;
}

static uint32_t fe_find_hud_obj_by_hash(uint32_t want_hash) {
    if (!g_mem || !mem_is_committed(0x00ab27d8u)) return 0;
    uint32_t cfeng = MR32(0x00ab27d8u);
    if (!cfeng || !mem_is_committed(cfeng)) return 0;
    uint32_t fe = MR32(cfeng);
    if (!fe || !mem_is_committed(fe + 0xe4u)) return 0;
    uint32_t cnt = MR32(fe + 0xdcu);
    uint32_t pkg = MR32(fe + 0xe0u);
    for (uint32_t i = 0; i < cnt && i < 64u && pkg && mem_is_committed(pkg + 0x50u); i++) {
        uint32_t name_va = MR32(pkg + 0x0cu);
        if (name_va && mem_is_committed(name_va + 4u) &&
            g_mem[name_va] == 'H' && g_mem[name_va + 1] == 'U' &&
            g_mem[name_va + 2] == 'D' && g_mem[name_va + 3] == '_') {
            uint32_t hit = fe_find_in_tree(MR32(pkg + 0x4cu), want_hash, 0);
            if (hit) return hit;
        }
        pkg = MR32(pkg + 0x04u);
    }
    return 0;
}

static void fe_apply_center_delta(uint32_t obj, HudObjCache *cache, float dx_fe, float dy_fe, const char *tag) {
    if (!obj || !cache || !mem_is_committed(obj + 0x50u)) return;
    if (MR32(obj + 0x18u) >= 0x100u) return;
    uint32_t data = MR32(obj + 0x2cu);
    if (!data || !mem_is_committed(data + 0x28u)) return;

    float cur_x = 0.0f, cur_y = 0.0f;
    memcpy(&cur_x, &g_mem[data + 0x1cu], 4);
    memcpy(&cur_y, &g_mem[data + 0x20u], 4);

    if (cache->obj_va != obj || cache->data_va != data) {
        cache->obj_va = obj;
        cache->data_va = data;
        cache->base_x = cur_x;
        cache->base_y = cur_y;
        cache->logged = 0;
    }

    float tgt_x = cache->base_x + dx_fe;
    float tgt_y = cache->base_y + dy_fe;
    float ex = cur_x - tgt_x; if (ex < 0) ex = -ex;
    float ey = cur_y - tgt_y; if (ey < 0) ey = -ey;
    if (ex < 0.01f && ey < 0.01f) return;

    memcpy(&g_mem[data + 0x1cu], &tgt_x, 4);
    memcpy(&g_mem[data + 0x20u], &tgt_y, 4);
    MR32(obj + 0x1cu) |= 0x400000u;

    /* Keep FEScript position tracks (type 7) consistent with FEObject::SetCenter (0x628bd0). */
    uint32_t scr = MR32(obj + 0x4cu);
    for (int s = 0; s < 32 && scr && mem_is_committed(scr + 0x24u); s++) {
        uint32_t ntr = MR32(scr + 0x1cu);
        uint32_t trs = MR32(scr + 0x20u);
        if (ntr > 0 && ntr <= 64 && trs) {
            for (uint32_t t = 0; t < ntr; t++) {
                uint32_t tr = trs + t * 0x38u;
                if (!mem_is_committed(tr + 0x24u)) break;
                if ((int8_t)g_mem[tr + 7u] == 7) {
                    memcpy(&g_mem[tr + 0x18u], &tgt_x, 4);
                    memcpy(&g_mem[tr + 0x1cu], &tgt_y, 4);
                    g_mem[tr + 3u] &= 0x7fu;
                    break;
                }
            }
        }
        scr = MR32(scr + 0x04u);
    }

    if (!cache->logged) {
        cache->logged = 1;
        char dbg[160];
        snprintf(dbg, sizeof dbg, "hud_drag: %s obj=%08x data=%08x base=(%.1f,%.1f) -> (%.1f,%.1f)",
                 tag, obj, data, cache->base_x, cache->base_y, tgt_x, tgt_y);
        plat_fatal_log(dbg);
    }
}

static void apply_hud_element_offsets(void) {
    load_touch_layout_once();
    if (!g_mem) return;

    /* Universal FEng virtual canvas for any aspect ratio (4:3 tablets -> 21:9 phones). */
    int ww = atomic_load(&g_win_w), wh = atomic_load(&g_win_h);
    if (ww <= 0) ww = 2400;
    if (wh <= 0) wh = 1080;
    float aspect = (float)ww / (float)wh;
    float fe_w = (aspect >= (4.0f / 3.0f)) ? (480.0f * aspect) : 640.0f;
    float fe_h = (aspect >= (4.0f / 3.0f)) ? 480.0f : (640.0f / aspect);

    /* Minimap (singleton 0x00ab2db4). Default calibrated anchor: (0.120, 0.780). */
    float mm_dx = g_hud_minimap_abs ? (g_hud_minimap_cx - 0.120f) : g_hud_minimap_dx;
    float mm_dy = g_hud_minimap_abs ? (g_hud_minimap_cy - 0.780f) : g_hud_minimap_dy;
    if (mm_dx != 0.0f || mm_dy != 0.0f) {
        if (mem_is_committed(0x00ab2db4u)) {
            uint32_t mm = MR32(0x00ab2db4u);
            if (mm && mem_is_committed(mm + 0x34u)) {
                float dx_fe = mm_dx * fe_w;
                float dy_fe = mm_dy * fe_h;
                uint32_t mm_grp = MR32(mm + 0x30u);
                static const uint32_t k_mm_offs[5] = { 0x30u, 0x1cu, 0x20u, 0x24u, 0x2cu };
                static const char *const k_mm_names[5] = { "mm_grp", "mm_1c", "mm_20", "mm_24", "mm_2c" };
                for (int i = 0; i < 5; i++) {
                    uint32_t obj = MR32(mm + k_mm_offs[i]);
                    if (!obj) continue;
                    /* Avoid double-shifting children already under mm_grp */
                    if (i > 0 && mm_grp && (obj == mm_grp || fe_obj_is_descendant(mm_grp, obj, 0)))
                        continue;
                    fe_apply_center_delta(obj, &g_mm_cache[i], dx_fe, dy_fe, k_mm_names[i]);
                }
            }
        }
    }

    /* Speedometer cluster: HUD_Tach + HUD_NOS (0x3a163857) + HUD_BoostGauge (0x1e5a6b93).
     * Exact hashes verified from work/nfs.exe ctors 0x61fa80, 0x61fbd0, 0x61fde0.
     * Default calibrated anchor from vc202 2400x1080 screenshot: (0.810, 0.920). */
    float tc_dx = g_hud_tach_abs ? (g_hud_tach_cx - 0.810f) : g_hud_tach_dx;
    float tc_dy = g_hud_tach_abs ? (g_hud_tach_cy - 0.920f) : g_hud_tach_dy;
    if (tc_dx != 0.0f || tc_dy != 0.0f) {
        init_tach_hashes();
        float dx_fe = tc_dx * fe_w;
        float dy_fe = tc_dy * fe_h;
        static const uint32_t k_tach_hashes[13] = {
            0xab8a0643u, /* MAIN_TAC_GAUGE */
            0x98795d60u, /* HUD_Tach secondary group (0x61febb) */
            0x3a163857u, /* HUD_NOS root group (0x61fa89) */
            0x1e5a6b93u, /* HUD_BoostGauge root group (0x61fc0b) */
            0x86c7b50au, /* GEAR_GROUP */
            0x43a98d14u, /* SPEED_TEXT */
            0xb565da0bu, /* KMH_GROUP */
            0x717386c4u, /* SHIFT_ZONE_GROUP */
            0xc31d92d8u, /* SHIFT_ZONE */
            0x780b96aeu, /* DRIVERASSIST_LIGHT_ABS */
            0x780ba9d3u, /* DRIVERASSIST_LIGHT_ESC */
            0x4974b96fu, /* DRIVERASSIST_LIGHT_TC */
            0x1885b688u, /* NOS_GAUGE_2 */
        };
        static const char *const k_tach_names[13] = {
            "tach_main", "tach_grp2", "nos_root", "boost_root",
            "tach_gear", "tach_spd", "tach_kmh", "tach_szg",
            "tach_sz", "tach_abs", "tach_esc", "tach_tc", "tach_nos"
        };
        uint32_t objs[88];
        int is_rev[88];
        int n_objs = 0;
        for (int i = 0; i < 13; i++) {
            uint32_t o = fe_find_hud_obj_by_hash(k_tach_hashes[i]);
            if (!o) continue;
            int dup = 0;
            for (int j = 0; j < n_objs; j++) if (objs[j] == o) { dup = 1; break; }
            if (!dup) { objs[n_objs] = o; is_rev[n_objs] = i; n_objs++; }
        }
        for (int i = 0; i < 55 && n_objs < 88; i++) {
            uint32_t o = fe_find_hud_obj_by_hash(g_tach_rev_hashes[i]);
            if (!o) continue;
            int dup = 0;
            for (int j = 0; j < n_objs; j++) if (objs[j] == o) { dup = 1; break; }
            if (!dup) { objs[n_objs] = o; is_rev[n_objs] = 100 + i; n_objs++; }
        }
        for (int i = 0; i < 16 && n_objs < 88; i++) {
            uint32_t o = fe_find_hud_obj_by_hash(g_boost_piece_hashes[i]);
            if (!o) continue;
            int dup = 0;
            for (int j = 0; j < n_objs; j++) if (objs[j] == o) { dup = 1; break; }
            if (!dup) { objs[n_objs] = o; is_rev[n_objs] = 200 + i; n_objs++; }
        }
        for (int i = 0; i < n_objs; i++) {
            uint32_t o = objs[i];
            int nested = 0;
            for (int j = 0; j < n_objs; j++) {
                if (i == j) continue;
                if (fe_obj_is_descendant(objs[j], o, 0)) { nested = 1; break; }
            }
            if (nested) continue;
            char tmp_nm[24];
            const char *nm = (is_rev[i] < 13) ? k_tach_names[is_rev[i]] :
                (is_rev[i] < 200) ? (snprintf(tmp_nm, sizeof tmp_nm, "rev_%d", is_rev[i] - 99), tmp_nm) :
                (snprintf(tmp_nm, sizeof tmp_nm, "boost_%d", is_rev[i] - 199), tmp_nm);
            fe_apply_center_delta(o, &g_tach_cache[i], dx_fe, dy_fe, nm);
        }
    }
}

int ps_touch_get_ui(TouchBtnState *out, int max_n) {
    if (!out || max_n <= 0) return 0;
    if (is_race_active()) {
        ensure_game_gear_bindings();
        apply_hud_element_offsets();
    }
    if (atomic_load(&g_gamepad_connected) || !is_race_active()) {
        atomic_store(&g_drv_mask, 0u);
        return 0;
    }
    int mode = get_shift_mode();
    uint32_t mask = atomic_load(&g_drv_mask);
    int cur_g = atomic_load(&g_cur_gear_idx);
    int n = 0;
    for (int i = 0; i < BTN_COUNT && n < max_n; i++) {
        if (!btn_visible_in_mode(i, mode)) continue;
        drv_btn_rect(i, &out[n].x0, &out[n].y0, &out[n].x1, &out[n].y1);
        out[n].color_idle = 0xFFFFFFFFu;
        out[n].color_down = 0xFFFFFFFFu;
        int pressed = (int)((mask >> i) & 1u);
        if (i == BTN_NITRO && atomic_load(&g_gas_nitro_active))
            pressed = 1;
        if (mode == 1 && i >= BTN_GEAR_R && i <= BTN_GEAR_6 && (i - BTN_GEAR_R) == cur_g)
            pressed = 1; /* highlight selected H-pattern gear */
        if (mode == 2 && i == BTN_SHIFT_UP && now_ns() < atomic_load(&g_shift_up_until_ns))
            pressed = 1;
        if (mode == 2 && i == BTN_SHIFT_DOWN && now_ns() < atomic_load(&g_shift_dn_until_ns))
            pressed = 1;
        if (mode == 3 && i == BTN_SWIPE_SHIFT) {
            /* Animate swipe zone vertically on drag and after each shift trigger */
            float anim_off = atomic_load(&g_swipe_drag_dy);
            uint64_t now_t = now_ns();
            uint64_t until_t = atomic_load(&g_swipe_anim_until_ns);
            if (now_t < until_t) {
                float frac = (float)(until_t - now_t) / 220000000.0f;
                anim_off += (float)atomic_load(&g_swipe_anim_dir) * (-0.045f * frac);
                pressed = 1;
            }
            if (anim_off > 0.06f) anim_off = 0.06f;
            if (anim_off < -0.06f) anim_off = -0.06f;
            out[n].y0 += anim_off;
            out[n].y1 += anim_off;
        }
        out[n].pressed = pressed;
        out[n].icon_id = g_drv_defs[i].icon;
        memset(out[n].label, 0, sizeof out[n].label);
        out[n].label[0] = g_drv_defs[i].lbl;
        n++;
    }
    return n;
}

void ps_touch_set_bb(int w, int h) {
    if (w > 0 && h > 0) {
        atomic_store(&g_bb_w, w);
        atomic_store(&g_bb_h, h);
    }
}

static int drv_hit_test(float nx, float ny) {
    if (atomic_load(&g_gamepad_connected) || !is_race_active()) return -1;
    int mode = get_shift_mode();
    for (int i = 0; i < BTN_COUNT; i++) {
        if (!btn_visible_in_mode(i, mode)) continue;
        float x0, y0, x1, y1;
        drv_btn_rect(i, &x0, &y0, &x1, &y1);
        if (nx >= x0 && nx <= x1 && ny >= y0 && ny <= y1) return i;
    }
    return -1;
}

/* Multi-touch pointer table: driving buttons + free-screen direct finger tap -> cursor + LMB. */
#define MAX_PT 10
static struct { int active, pid, btn; } g_pts[MAX_PT];
static pthread_mutex_t g_pt_mu = PTHREAD_MUTEX_INITIALIZER;
static _Atomic int g_touch_ptr_id = -1;

static void recompute_drv_mask_locked(void) {
    uint32_t m = 0;
    for (int i = 0; i < MAX_PT; i++)
        if (g_pts[i].active && g_pts[i].btn >= 0 && g_pts[i].btn < BTN_COUNT)
            m |= (1u << g_pts[i].btn);
    atomic_store(&g_drv_mask, m);
}

/* FPS counter (1s wall-clock window + 3x5 bitmap overlay) */
static uint64_t g_fps_last_ns = 0;
static uint32_t g_fps_frames = 0;
static _Atomic int g_fps_shown = 0;
static const uint8_t g_font3x5[10][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}
};
static void draw_fps_px(uint32_t *dst, int32_t bw, int32_t bh, int32_t stride, int fps) {
    if (fps < 0) fps = 0; if (fps > 999) fps = 999;
    char s[4]; int n = snprintf(s, sizeof s, "%d", fps);
    int sc = bh / 240; if (sc < 2) sc = 2; if (sc > 6) sc = 6;
    int gw = 4 * sc, pad = 2 * sc;
    int ox = bw - n * gw - pad * 2, oy = pad;
    if (ox < 0) return;
    for (int y = oy - sc; y < oy + 6 * sc && y < bh; y++) {
        if (y < 0) continue;
        for (int x = ox - sc; x < ox + n * gw + sc && x < bw; x++) {
            if (x >= 0) dst[(size_t)y * (size_t)stride + (size_t)x] = 0xFF000000u;
        }
    }
    for (int i = 0; i < n; i++) {
        int d = s[i] - '0'; if (d < 0 || d > 9) continue;
        int dx = ox + i * gw;
        for (int r = 0; r < 5; r++)
            for (int c = 0; c < 3; c++)
                if (g_font3x5[d][r] & (4 >> c))
                    for (int sy = 0; sy < sc; sy++)
                        for (int sx = 0; sx < sc; sx++) {
                            int py = oy + r * sc + sy, px = dx + c * sc + sx;
                            if (px >= 0 && px < bw && py >= 0 && py < bh)
                                dst[(size_t)py * (size_t)stride + (size_t)px] = 0xFF00FF00u;
                        }
    }
}
static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

void plat_fatal_log(const char *msg) {
    if (!msg) return;
    __android_log_write(ANDROID_LOG_FATAL, TAG, msg);
    if (g_log_fd >= 0) {
        size_t n = strlen(msg);
        (void)write(g_log_fd, msg, n);
        if (!n || msg[n - 1] != '\n') (void)write(g_log_fd, "\n", 1);
    }
}

/* ---- stdout/stderr -> logcat + file bridge ---- */
static int g_log_pipe[2] = {-1, -1};
static void *log_thread(void *arg) {
    (void)arg;
    char buf[4096];
    char line[1024];
    size_t len = 0;
    for (;;) {
        ssize_t n = read(g_log_pipe[0], buf, sizeof buf);
        if (n <= 0) break;
        if (g_log_fd >= 0) (void)write(g_log_fd, buf, (size_t)n);
        for (ssize_t i = 0; i < n; i++) {
            char ch = buf[i];
            if (ch == '\n' || len >= sizeof line - 1) {
                line[len] = 0;
                if (len) {
                    int prio = (strstr(line, "FAULT") || strstr(line, "SIGSEGV") ||
                                strstr(line, "FATAL") || strstr(line, "unresolved") ||
                                strstr(line, "ERROR")) ? ANDROID_LOG_ERROR : ANDROID_LOG_INFO;
                    __android_log_write(prio, TAG, line);
                }
                len = 0;
            } else if (ch != '\r') {
                line[len++] = ch;
            }
        }
    }
    return NULL;
}

static void start_log_bridge(void) {
    g_log_fd = open("/storage/emulated/0/nfsps/nfsps_on.log", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (g_log_fd < 0)
        g_log_fd = open("/data/data/com.nfsps.online/files/nfsps_on.log", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (pipe(g_log_pipe) == 0) {
        dup2(g_log_pipe[1], STDOUT_FILENO);
        dup2(g_log_pipe[1], STDERR_FILENO);
        setvbuf(stdout, NULL, _IOLBF, 0);
        setvbuf(stderr, NULL, _IOLBF, 0);
        pthread_t t;
        if (pthread_create(&t, NULL, log_thread, NULL) == 0) pthread_detach(t);
    }
}

/* ---- Frame output (BGRA -> ANativeWindow RGBA_8888 blit, nearest scale) ---- */
void plat_present(unsigned long frame) {
    (void)frame;
    uint64_t t = now_ns();
    if (!g_fps_last_ns) g_fps_last_ns = t;
    g_fps_frames++;
    uint64_t dt = t - g_fps_last_ns;
    if (dt >= 1000000000ull) {
        double fps = (double)g_fps_frames * 1e9 / (double)dt;
        atomic_store(&g_fps_shown, (int)(fps + 0.5));
        __android_log_print(ANDROID_LOG_INFO, TAG, "FPS: %.1f (frames=%u)", fps, g_fps_frames);
        g_fps_last_ns = t;
        g_fps_frames = 0;
    }
}

void plat_frame(const uint8_t *bgra, uint32_t w, uint32_t h, uint32_t pitch, long frame) {
    (void)frame;
    if (!bgra || !w || !h) return;
    pthread_mutex_lock(&g_win_lock);
    ANativeWindow *win = g_window;
    if (!win) { pthread_mutex_unlock(&g_win_lock); return; }
    int32_t dw = ANativeWindow_getWidth(win);
    int32_t dh = ANativeWindow_getHeight(win);
    if (dw <= 0 || dh <= 0) { pthread_mutex_unlock(&g_win_lock); return; }
    ANativeWindow_Buffer wb;
    if (ANativeWindow_lock(win, &wb, NULL) == 0 && wb.bits) {
        uint32_t *dst = (uint32_t *)wb.bits;
        int32_t stride = wb.stride;
        for (int32_t y = 0; y < wb.height; y++) {
            uint32_t sy = (uint32_t)((uint64_t)y * h / (uint32_t)wb.height);
            const uint8_t *srow = bgra + (size_t)sy * pitch;
            uint32_t *drow = dst + (size_t)y * (size_t)stride;
            for (int32_t x = 0; x < wb.width; x++) {
                uint32_t sx = (uint32_t)((uint64_t)x * w / (uint32_t)wb.width);
                const uint8_t *p = srow + (size_t)sx * 4u;
                drow[x] = (uint32_t)p[2] | ((uint32_t)p[1] << 8) | ((uint32_t)p[0] << 16) | 0xFF000000u;
            }
        }
        draw_fps_px(dst, wb.width, wb.height, stride, atomic_load(&g_fps_shown));
        ANativeWindow_unlockAndPost(win);
    }
    pthread_mutex_unlock(&g_win_lock);
}

void plat_gpu_ring(void *ctl, uint32_t size) { (void)ctl; (void)size; }

/* ---- Input (DirectInput keyboard scan codes + direct-tap LMB) ---- */
void plat_input_poll(uint8_t *state, uint32_t size) {
    if (!state) return;
    if (size == 256) {
        uint32_t m = atomic_load(&g_drv_mask);
        uint64_t t_now = now_ns();
        if (g_hw_up    || (t_now < atomic_load(&g_up_pulse_until_ns))    || (m & (1u << BTN_GAS)))   state[0xC8] = 0x80; /* DIK_UP */
        if (g_hw_down  || (t_now < atomic_load(&g_down_pulse_until_ns))  || (m & (1u << BTN_BRAKE))) state[0xD0] = 0x80; /* DIK_DOWN */
        if (g_hw_left  || (m & (1u << BTN_LEFT)))  state[0xCB] = 0x80; /* DIK_LEFT */
        if (g_hw_right || (m & (1u << BTN_RIGHT))) state[0xCD] = 0x80; /* DIK_RIGHT */
        if (g_hw_enter || (t_now < atomic_load(&g_enter_pulse_until_ns)))                            state[0x1C] = 0x80; /* DIK_RETURN */
        if (g_hw_esc   || (t_now < atomic_load(&g_esc_pulse_until_ns))   || (m & (1u << BTN_PAUSE))) state[0x01] = 0x80; /* DIK_ESCAPE */
        if (m & (1u << BTN_HANDBRAKE) || g_hw_space)   state[0x52] = 0x80; /* DIK_NUMPAD0 (default HANDBRAKE) */
        if (m & (1u << BTN_CLUTCH))                    state[0x39] = 0x80; /* DIK_SPACE (default CLUTCH) */
        if (m & (1u << BTN_CAM_CHANGE))                state[0x2E] = 0x80; /* DIK_C (default CAM_ACTION_CHANGE) */
        if (m & (1u << BTN_RESET_CAR))                 state[0x13] = 0x80; /* DIK_R (default GAME_ACTION_RESET) */
        if (m & (1u << BTN_LOOKBACK))                  state[0x30] = 0x80; /* DIK_B (default CAM_ACTION_LOOKBACK) */
        if (m & (1u << BTN_TOGGLE_MINIMAP))            state[0x04] = 0x80; /* DIK_3 (default TOGGLE_MINIMAP) */
        if (m & (1u << BTN_TOGGLE_BESTLINE))           state[0x03] = 0x80; /* DIK_2 (default TOGGLE_BESTLINE) */
        if (m & (1u << BTN_TOGGLE_ARROWS))             state[0x02] = 0x80; /* DIK_1 (default TOGGLE_ARROWS) */
        if (m & (1u << BTN_TOGGLE_LEADERBOARD))        state[0x05] = 0x80; /* DIK_4 (default TOGGLE_LEADERBOARD) */
        if (atomic_load(&g_gas_nitro_active) || (m & (1u << BTN_NITRO))) state[0x31] = 0x80; /* DIK_N (default NOS) */
        uint64_t now_i = now_ns();
        if ((m & (1u << BTN_SHIFT_UP)) || now_i < atomic_load(&g_shift_up_until_ns))
            state[0x2A] = 0x80; /* DIK_LSHIFT (default SHIFTUP) */
        if ((m & (1u << BTN_SHIFT_DOWN)) || now_i < atomic_load(&g_shift_dn_until_ns))
            state[0x1D] = 0x80; /* DIK_LCONTROL (default SHIFTDOWN) */
        /* Direct H-pattern gears (auto-bound to NUMPAD1..8 in 0x00aba314) */
        if (get_shift_mode() == 1) {
            for (int g = 0; g < 8; g++) {
                if (m & (1u << (BTN_GEAR_R + g))) {
                    state[k_hpattern_dik[g]] = 0x80;
                }
            }
        }
    } else if (size == 16 || size == 20) {
        uint64_t now = now_ns();
        uint64_t at = atomic_load(&g_mouse_click_at_ns);
        uint64_t until = atomic_load(&g_mouse_click_until_ns);
        int held = atomic_load(&g_mouse_lmb_held);
        if (at && now >= at) {
            if (held || now < until) state[12] = 0x80; /* LMB after cursor settles */
            else {
                atomic_store(&g_mouse_click_at_ns, 0);
                atomic_store(&g_mouse_click_until_ns, 0);
            }
        }
    }
}

/* ---- AAudio streaming ring buffer (primary PCM output, stream-buffer filtered) ---- */
#define ARING_BYTES (1u << 18) /* 256 KB (~3s @ 22050Hz stereo 16-bit) */
#define MAX_SNDBUF 2048
static struct { uint32_t buf, rate, ch, bits, playing, writes; } g_snd[MAX_SNDBUF];
static uint32_t g_stream_buf = 0;
static uint8_t g_aring[ARING_BYTES];
static pthread_mutex_t g_amtx = PTHREAD_MUTEX_INITIALIZER;
static uint32_t g_ar = 0, g_aw = 0;
static uint64_t g_aud_written = 0, g_aud_dropped = 0, g_aud_cb_bytes = 0;
static AAudioStream *g_astream = NULL;
static uint32_t g_arate = 44100, g_ach = 2;

static int snd_slot(uint32_t buf) {
    for (int i = 0; i < MAX_SNDBUF; i++) if (g_snd[i].buf == buf) return i;
    for (int i = 0; i < MAX_SNDBUF; i++) if (!g_snd[i].buf) { g_snd[i].buf = buf; return i; }
    return -1;
}

static int g_aud_primed = 0;
static aaudio_data_callback_result_t aaudio_cb(AAudioStream *s, void *ud, void *audioData, int32_t numFrames) {
    (void)s; (void)ud;
    uint32_t need = (uint32_t)numFrames * g_ach * 2u;
    uint8_t *out = (uint8_t *)audioData;
    if (atomic_load(&g_app_paused)) {
        memset(out, 0, need);
        return AAUDIO_CALLBACK_RESULT_CONTINUE;
    }
    pthread_mutex_lock(&g_amtx);
    uint32_t avail = g_aw - g_ar;
    if (!g_aud_primed) {
        if (avail >= 8192u) g_aud_primed = 1;
        else { pthread_mutex_unlock(&g_amtx); memset(out, 0, need); return AAUDIO_CALLBACK_RESULT_CONTINUE; }
    }
    uint32_t take = avail < need ? avail : need;
    for (uint32_t i = 0; i < take; i++) out[i] = g_aring[(g_ar + i) & (ARING_BYTES - 1u)];
    g_ar += take;
    g_aud_cb_bytes += take;
    if (take < need) g_aud_primed = 0;
    pthread_mutex_unlock(&g_amtx);
    if (take < need) memset(out + take, 0, need - take);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static uint64_t g_stream_last_ns = 0;
static uint64_t now_mono_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}
static void aaudio_close_locked(void) {
    if (g_astream) {
        AAudioStream_requestStop(g_astream);
        AAudioStream_close(g_astream);
        g_astream = NULL;
    }
    g_ar = g_aw = 0;
    g_aud_primed = 0;
}
static void aaudio_open_locked(uint32_t rate, uint32_t channels) {
    if (g_astream) return;
    if (channels != 1 && channels != 2) channels = 2;
    if (rate < 8000 || rate > 96000) rate = 22050;
    g_arate = rate;
    g_ach = channels;
    AAudioStreamBuilder *b = NULL;
    aaudio_result_t rc = AAudio_createStreamBuilder(&b);
    if (rc != AAUDIO_OK || !b) {
        char msg[128];
        snprintf(msg, sizeof msg, "audio: AAudio_createStreamBuilder failed rc=%d", rc);
        plat_fatal_log(msg);
        return;
    }
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setSampleRate(b, (int32_t)rate);
    AAudioStreamBuilder_setChannelCount(b, (int32_t)channels);
    AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setContentType(b, AAUDIO_CONTENT_TYPE_MUSIC);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_NONE);
    AAudioStreamBuilder_setDataCallback(b, aaudio_cb, NULL);
    rc = AAudioStreamBuilder_openStream(b, &g_astream);
    AAudioStreamBuilder_delete(b);
    if (rc != AAUDIO_OK || !g_astream) {
        g_astream = NULL;
        char msg[128];
        snprintf(msg, sizeof msg, "audio: openStream failed rate=%u ch=%u rc=%d", rate, channels, rc);
        plat_fatal_log(msg);
        return;
    }
    int32_t got_rate = AAudioStream_getSampleRate(g_astream);
    int32_t got_ch = AAudioStream_getChannelCount(g_astream);
    aaudio_format_t got_fmt = AAudioStream_getFormat(g_astream);
    aaudio_result_t src = atomic_load(&g_app_paused)
            ? AAudioStream_requestPause(g_astream)
            : AAudioStream_requestStart(g_astream);
    g_arate = (uint32_t)(got_rate > 0 ? got_rate : (int32_t)rate);
    g_ach = (uint32_t)(got_ch > 0 ? got_ch : (int32_t)channels);
    char msg[192];
    snprintf(msg, sizeof msg, "audio: AAudio started req=%u/%u got=%d/%d fmt=%d start_rc=%d buf=%08x",
             rate, channels, got_rate, got_ch, (int)got_fmt, src, g_stream_buf);
    plat_fatal_log(msg);
}

void plat_audio_create(uint32_t buf, uint32_t rate, uint32_t channels, uint32_t bits, uint32_t bytes) {
    (void)bytes;
    pthread_mutex_lock(&g_amtx);
    int i = snd_slot(buf);
    if (i >= 0) {
        g_snd[i].rate = rate;
        g_snd[i].ch = channels;
        g_snd[i].bits = bits;
        g_snd[i].playing = 0;
        g_snd[i].writes = 0;
    }
    pthread_mutex_unlock(&g_amtx);
}

void plat_audio_play(uint32_t buf, int playing) {
    pthread_mutex_lock(&g_amtx);
    int i = snd_slot(buf);
    if (i >= 0) g_snd[i].playing = playing ? 1u : 0u;
    pthread_mutex_unlock(&g_amtx);
}

void plat_audio_get_stats(uint64_t *wr, uint64_t *tk, uint64_t *dr, uint32_t *ring) {
    if (wr) *wr = g_aud_written;
    if (tk) *tk = g_aud_cb_bytes;
    if (dr) *dr = g_aud_dropped;
    if (ring) *ring = g_aw - g_ar;
}

void plat_audio_unlock(uint32_t buf, uint32_t offset, const uint8_t *data, uint32_t n) {
    (void)offset;
    if (!data || !n) return;
    pthread_mutex_lock(&g_amtx);
    int i = snd_slot(buf);
    uint64_t now = now_mono_ns();
    if (i >= 0) {
        if (g_snd[i].bits == 16 && (g_snd[i].ch == 1 || g_snd[i].ch == 2) && g_snd[i].rate >= 8000 && g_snd[i].rate <= 96000) {
            if (g_snd[i].playing && !g_stream_buf) {
                g_snd[i].writes++;
                if (g_snd[i].writes >= 3) {
                    g_stream_buf = buf;
                    g_stream_last_ns = now;
                    aaudio_open_locked(g_snd[i].rate, g_snd[i].ch);
                }
            } else if (g_snd[i].playing && buf != g_stream_buf) {
                g_snd[i].writes++;
                if (g_snd[i].writes >= 3 && now > g_stream_last_ns && (now - g_stream_last_ns) >= 250000000ull) {
                    uint32_t old_buf = g_stream_buf;
                    aaudio_close_locked();
                    g_stream_buf = buf;
                    g_stream_last_ns = now;
                    aaudio_open_locked(g_snd[i].rate, g_snd[i].ch);
                    char msg[160];
                    snprintf(msg, sizeof msg, "audio: switched stream %08x -> %08x (%u Hz, %u ch)",
                             old_buf, buf, g_snd[i].rate, g_snd[i].ch);
                    plat_fatal_log(msg);
                }
            }
        }
    }
    if (buf == g_stream_buf && g_astream) {
        g_stream_last_ns = now;
        if (g_aw - g_ar + n <= ARING_BYTES) {
            for (uint32_t k = 0; k < n; k++) g_aring[(g_aw + k) & (ARING_BYTES - 1u)] = data[k];
            g_aw += n;
            g_aud_written += n;
        } else {
            g_aud_dropped += n;
        }
        static uint64_t next_log = 131072;
        if (g_aud_written >= next_log && next_log <= 524288) {
            char msg[160];
            snprintf(msg, sizeof msg, "audio: stats written=%llu cb_taken=%llu dropped=%llu ring=%u",
                     (unsigned long long)g_aud_written, (unsigned long long)g_aud_cb_bytes,
                     (unsigned long long)g_aud_dropped, g_aw - g_ar);
            plat_fatal_log(msg);
            next_log *= 2;
        }
    }
    pthread_mutex_unlock(&g_amtx);
}

/* ---- Game root discovery (supports nested folder inside /storage/emulated/0/nfsps) ---- */
static int exe_exists_at(const char *dir) {
    char p[640];
    snprintf(p, sizeof p, "%s/nfs.exe", dir);
    struct stat st;
    return (stat(p, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 10000000L);
}

static int find_game_dir_rec(const char *dir, int depth, char *out, size_t cap) {
    if (depth > 3) return 0;
    DIR *dp = opendir(dir);
    if (!dp) return 0;
    struct dirent *de;
    while ((de = readdir(dp)) != NULL) {
        if (de->d_name[0] == '.') continue;
        if (strcasecmp(de->d_name, "SaveBackups") == 0 ||
            strcasecmp(de->d_name, "Save") == 0 ||
            strcasecmp(de->d_name, "SHADER_CACHE") == 0) continue;
        char sub[640];
        snprintf(sub, sizeof sub, "%s/%s", dir, de->d_name);
        struct stat st;
        if (stat(sub, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
        if (exe_exists_at(sub)) {
            snprintf(out, cap, "%s", sub);
            closedir(dp);
            return 1;
        }
        if (find_game_dir_rec(sub, depth + 1, out, cap)) {
            closedir(dp);
            return 1;
        }
    }
    closedir(dp);
    return 0;
}

static void resolve_game_dir(char *out, size_t cap) {
    const char *base = "/storage/emulated/0/nfsps";
    FILE *mf = fopen("/storage/emulated/0/nfsps/game_dir.txt", "r");
    if (mf) {
        char line[512];
        if (fgets(line, sizeof line, mf)) {
            size_t len = strlen(line);
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' '))
                line[--len] = '\0';
            if (len > 0 && exe_exists_at(line)) {
                snprintf(out, cap, "%s", line);
                fclose(mf);
                return;
            }
        }
        fclose(mf);
    }
    if (exe_exists_at(base)) {
        snprintf(out, cap, "%s", base);
        return;
    }
    if (find_game_dir_rec(base, 1, out, cap)) return;
    snprintf(out, cap, "%s", base);
}

/* ---- Guest thread entry ---- */
static void *boot_thread(void *arg) {
    (void)arg;
    static char s_game_dir[512];
    static char s_exe_path[640];
    resolve_game_dir(s_game_dir, sizeof s_game_dir);
    snprintf(s_exe_path, sizeof s_exe_path, "%s/nfs.exe", s_game_dir);
    setenv("PROSTREET_GAMEDIR", s_game_dir, 1);
    /* Wait briefly for ANativeWindow dimensions so boot.c computes exact device aspect ratio. */
    int ww = 0, wh = 0;
    for (int i = 0; i < 50; i++) {
        ww = atomic_load(&g_win_w);
        wh = atomic_load(&g_win_h);
        if (ww > 0 && wh > 0) break;
        usleep(20000);
    }
    if (ww > 0 && wh > 0) {
        if (wh > ww) { int tmp = ww; ww = wh; wh = tmp; }
        char bw[16], bh[16], ba[32];
        snprintf(bw, sizeof bw, "%d", ww);
        snprintf(bh, sizeof bh, "%d", wh);
        snprintf(ba, sizeof ba, "%.6f", (double)ww / (double)wh);
        setenv("PROSTREET_NATIVE_W", bw, 1);
        setenv("PROSTREET_NATIVE_H", bh, 1);
        setenv("PROSTREET_ASPECT", ba, 1);
    }
    /* Launcher resolution override (rt_cfg.txt: render_w=<w>, render_h=<h>) -> NFSU2_WIDTH/HEIGHT */
    {
        FILE *rf = fopen("/storage/emulated/0/nfsps/rt_cfg.txt", "r");
        if (rf) {
            char line[128];
            int rw = 0, rh = 0;
            while (fgets(line, sizeof line, rf)) {
                int v = 0;
                if (sscanf(line, "render_w=%d", &v) == 1) rw = v;
                else if (sscanf(line, "render_h=%d", &v) == 1) rh = v;
            }
            fclose(rf);
            if (rw >= 640 && rh >= 360) {
                char sbw[16], sbh[16];
                snprintf(sbw, sizeof sbw, "%d", rw);
                snprintf(sbh, sizeof sbh, "%d", rh);
                setenv("NFSU2_WIDTH", sbw, 1);
                setenv("NFSU2_HEIGHT", sbh, 1);
            }
        }
    }
    setenv("PROSTREET_FRESH_PE", "1", 1);
    setenv("PROSTREET_LIVE", "1", 1);
    setenv("PROSTREET_WATCHDOG", "15", 1);
    char *argv[] = { (char *)"nfsps_online", s_exe_path, NULL };
    __android_log_print(ANDROID_LOG_INFO, TAG, "Starting ps_online_main GAMEDIR=%s FRESH_PE=%s", s_game_dir, argv[1]);
    int rc = ps_online_main(2, argv);
    __android_log_print(ANDROID_LOG_INFO, TAG, "ps_online_main exited rc=%d", rc);
    return NULL;
}

static void on_cmd(struct android_app *app, int32_t cmd) {
    switch (cmd) {
    case APP_CMD_INIT_WINDOW:
        pthread_mutex_lock(&g_win_lock);
        g_window = app->window;
        if (g_window) {
            ANativeWindow_setBuffersGeometry(g_window, 0, 0, WINDOW_FORMAT_RGBA_8888);
            int32_t ww = ANativeWindow_getWidth(g_window);
            int32_t wh = ANativeWindow_getHeight(g_window);
            if (ww > 0 && wh > 0) { atomic_store(&g_win_w, ww); atomic_store(&g_win_h, wh); }
        }
        pthread_mutex_unlock(&g_win_lock);
        { extern void dxvk_ps_window(ANativeWindow *win); dxvk_ps_window(app->window); }
        if (!atomic_exchange(&g_running, 1)) {
            pthread_t th;
            if (pthread_create(&th, NULL, boot_thread, NULL) == 0) pthread_detach(th);
        }
        break;
    case APP_CMD_PAUSE:
    case APP_CMD_STOP:
        atomic_store(&g_app_paused, 1);
        pthread_mutex_lock(&g_amtx);
        if (g_astream) {
            AAudioStream_requestPause(g_astream);
        }
        pthread_mutex_unlock(&g_amtx);
        break;
    case APP_CMD_RESUME:
        atomic_store(&g_app_paused, 0);
        pthread_mutex_lock(&g_amtx);
        if (g_astream) {
            AAudioStream_requestStart(g_astream);
        }
        pthread_mutex_unlock(&g_amtx);
        break;
    case APP_CMD_TERM_WINDOW:
        { extern void dxvk_ps_window(ANativeWindow *win); dxvk_ps_window(NULL); }
        pthread_mutex_lock(&g_win_lock);
        g_window = NULL;
        pthread_mutex_unlock(&g_win_lock);
        break;
    default:
        break;
    }
}

static int32_t on_input(struct android_app *app, AInputEvent *ev) {
    (void)app;
    int32_t t = AInputEvent_getType(ev);
    if (t == AINPUT_EVENT_TYPE_KEY) {
        int32_t kc = AKeyEvent_getKeyCode(ev);
        if (kc == AKEYCODE_VOLUME_UP || kc == AKEYCODE_VOLUME_DOWN || kc == AKEYCODE_VOLUME_MUTE) {
            return 0; /* let Android handle media volume */
        }
        int down = (AKeyEvent_getAction(ev) == AKEY_EVENT_ACTION_DOWN);
        if (kc == AKEYCODE_DPAD_UP || kc == AKEYCODE_W) { g_hw_up = down; return 1; }
        if (kc == AKEYCODE_DPAD_DOWN || kc == AKEYCODE_S) { g_hw_down = down; return 1; }
        if (kc == AKEYCODE_DPAD_LEFT || kc == AKEYCODE_A) { g_hw_left = down; return 1; }
        if (kc == AKEYCODE_DPAD_RIGHT || kc == AKEYCODE_D) { g_hw_right = down; return 1; }
        if (kc == AKEYCODE_ENTER || kc == AKEYCODE_BUTTON_A) { g_hw_enter = down; return 1; }
        if (kc == AKEYCODE_DEL) {
            if (down) win32_post_char(0x08u);
            return 1;
        }
        if (kc == AKEYCODE_BACK || kc == AKEYCODE_ESCAPE || kc == AKEYCODE_BUTTON_B) {
            g_hw_esc = down;
            if (down) atomic_store(&g_esc_pulse_until_ns, now_ns() + 80000000ull);
            return 1;
        }
        if (kc == AKEYCODE_SPACE || kc == AKEYCODE_BUTTON_X) { g_hw_space = down; return 1; }
        return 0;
    }
    if (t == AINPUT_EVENT_TYPE_MOTION) {
        int32_t raw = AMotionEvent_getAction(ev);
        int32_t act = raw & AMOTION_EVENT_ACTION_MASK;
        int32_t idx = (raw & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
        int ww = atomic_load(&g_win_w), wh = atomic_load(&g_win_h);
        if (ww <= 0) ww = 2400;
        if (wh <= 0) wh = 1080;
        if (act == AMOTION_EVENT_ACTION_DOWN || act == AMOTION_EVENT_ACTION_POINTER_DOWN) {
            if (act == AMOTION_EVENT_ACTION_DOWN) {
                /* Fresh primary touch: no other fingers exist, so clear any stale/stuck pointer IDs
                 * left over from interrupted system gestures (notifications, MIUI edge swipe, etc.). */
                pthread_mutex_lock(&g_pt_mu);
                for (int i = 0; i < MAX_PT; i++) { g_pts[i].active = 0; g_pts[i].btn = -1; }
                recompute_drv_mask_locked();
                pthread_mutex_unlock(&g_pt_mu);
                atomic_store(&g_touch_ptr_id, -1);
                atomic_store(&g_gas_ptr_id, -1);
                atomic_store(&g_gas_nitro_active, 0);
                atomic_store(&g_swipe_ptr_id, -1);
                atomic_store(&g_swipe_drag_dy, 0.0f);
                atomic_store(&g_mouse_lmb_held, 0);
            }
            int32_t pid = AMotionEvent_getPointerId(ev, (size_t)idx);
            float nx = AMotionEvent_getX(ev, (size_t)idx) / (float)ww;
            float ny = AMotionEvent_getY(ev, (size_t)idx) / (float)wh;
            int btn = drv_hit_test(nx, ny);
            pthread_mutex_lock(&g_pt_mu);
            for (int i = 0; i < MAX_PT; i++) {
                if (!g_pts[i].active) { g_pts[i].active = 1; g_pts[i].pid = pid; g_pts[i].btn = btn; break; }
            }
            recompute_drv_mask_locked();
            pthread_mutex_unlock(&g_pt_mu);
            if (btn == BTN_GAS && atomic_load(&g_gas_ptr_id) < 0) {
                atomic_store(&g_gas_ptr_id, pid);
                atomic_store(&g_gas_nitro_active, 0);
            }
            if (btn == BTN_SHIFT_UP) {
                atomic_store(&g_shift_up_until_ns, now_ns() + 80000000ull);
            } else if (btn == BTN_SHIFT_DOWN) {
                atomic_store(&g_shift_dn_until_ns, now_ns() + 80000000ull);
            } else if (btn == BTN_SWIPE_SHIFT && atomic_load(&g_swipe_ptr_id) < 0) {
                atomic_store(&g_swipe_ptr_id, pid);
                g_swipe_start_y = ny;
            }
            if (btn >= BTN_GEAR_R && btn <= BTN_GEAR_6) {
                ensure_game_gear_bindings();
                atomic_store(&g_cur_gear_idx, btn - BTN_GEAR_R);
            }
            if (btn < 0 && atomic_load(&g_touch_ptr_id) < 0) {
                /* Direct touch-to-select on FE_SelectRewardCar.fng (PC version has no mouse hitboxes).
                 * Card 0 (COBALT SS): top half; Card 1 (CIVIC): bottom half. Tap selects, second tap confirms. */
                int on_reward = fe_has_pkg_substr("FE_SelectRewardCar", NULL);
                if (on_reward) {
                    if (!atomic_exchange(&g_reward_was_active, 1)) {
                        atomic_store(&g_reward_sel, 0);
                    }
                    if (nx >= 0.25f && nx <= 0.75f && ny >= 0.22f && ny <= 0.78f) {
                        uint64_t until = now_ns() + 80000000ull;
                        int target = (ny < 0.50f) ? 0 : 1;
                        int cur = atomic_load(&g_reward_sel);
                        if (cur == target) {
                            atomic_store(&g_enter_pulse_until_ns, until);
                        } else {
                            atomic_store(&g_reward_sel, target);
                            if (target == 0) atomic_store(&g_up_pulse_until_ns, until);
                            else             atomic_store(&g_down_pulse_until_ns, until);
                        }
                        return 1;
                    }
                } else {
                    atomic_store(&g_reward_was_active, 0);
                }
                atomic_store(&g_touch_ptr_id, pid);
                g_touch_last_nx = nx;
                g_touch_last_ny = ny;
                /* Immediate move + LMB down: single tap clicks directly without waiting */
                win32_post_mouse(nx, ny, 1);
                uint64_t now = now_ns();
                atomic_store(&g_mouse_click_at_ns, now);
                atomic_store(&g_mouse_click_until_ns, now + 90000000ull);
                atomic_store(&g_mouse_lmb_held, 1);
            }
        } else if (act == AMOTION_EVENT_ACTION_MOVE) {
            int32_t want = atomic_load(&g_touch_ptr_id);
            size_t cnt = AMotionEvent_getPointerCount(ev);
            pthread_mutex_lock(&g_pt_mu);
            for (size_t i = 0; i < cnt; i++) {
                int32_t pid = AMotionEvent_getPointerId(ev, i);
                float nx = AMotionEvent_getX(ev, i) / (float)ww;
                float ny = AMotionEvent_getY(ev, i) / (float)wh;
                for (int k = 0; k < MAX_PT; k++) {
                    if (g_pts[k].active && g_pts[k].pid == pid) {
                        if (pid == atomic_load(&g_gas_ptr_id)) {
                            /* Keep gas held while dragging upward; engage nitro only when reaching high BTN_NITRO */
                            g_pts[k].btn = BTN_GAS;
                            load_touch_layout_once();
                            float trig_y = g_drv_defs[BTN_NITRO].cy + g_drv_defs[BTN_NITRO].size_h * 0.55f;
                            atomic_store(&g_gas_nitro_active, (ny < trig_y) ? 1 : 0);
                        } else if (pid == atomic_load(&g_swipe_ptr_id)) {
                            g_pts[k].btn = BTN_SWIPE_SHIFT;
                            float dy = ny - g_swipe_start_y;
                            atomic_store(&g_swipe_drag_dy, dy * 0.65f);
                            int inv = atomic_load(&g_shift_swipe_invert);
                            if (dy < -0.055f) {
                                uint64_t now_t = now_ns();
                                if (inv) atomic_store(&g_shift_dn_until_ns, now_t + 80000000ull);
                                else     atomic_store(&g_shift_up_until_ns, now_t + 80000000ull);
                                atomic_store(&g_swipe_anim_dir, 1);
                                atomic_store(&g_swipe_anim_until_ns, now_t + 220000000ull);
                                atomic_store(&g_swipe_drag_dy, 0.0f);
                                g_swipe_start_y = ny;
                            } else if (dy > 0.055f) {
                                uint64_t now_t = now_ns();
                                if (inv) atomic_store(&g_shift_up_until_ns, now_t + 80000000ull);
                                else     atomic_store(&g_shift_dn_until_ns, now_t + 80000000ull);
                                atomic_store(&g_swipe_anim_dir, -1);
                                atomic_store(&g_swipe_anim_until_ns, now_t + 220000000ull);
                                atomic_store(&g_swipe_drag_dy, 0.0f);
                                g_swipe_start_y = ny;
                            }
                        } else if (pid != want) {
                            g_pts[k].btn = drv_hit_test(nx, ny);
                        }
                        break;
                    }
                }
                if (pid == want) {
                    g_touch_last_nx = nx;
                    g_touch_last_ny = ny;
                    win32_post_mouse(nx, ny, 0);
                }
            }
            recompute_drv_mask_locked();
            pthread_mutex_unlock(&g_pt_mu);
        } else if (act == AMOTION_EVENT_ACTION_UP || act == AMOTION_EVENT_ACTION_POINTER_UP) {
            int32_t pid = AMotionEvent_getPointerId(ev, (size_t)idx);
            pthread_mutex_lock(&g_pt_mu);
            if (act == AMOTION_EVENT_ACTION_UP) {
                for (int i = 0; i < MAX_PT; i++) { g_pts[i].active = 0; g_pts[i].btn = -1; }
            } else {
                for (int i = 0; i < MAX_PT; i++)
                    if (g_pts[i].active && g_pts[i].pid == pid) { g_pts[i].active = 0; g_pts[i].btn = -1; }
            }
            recompute_drv_mask_locked();
            pthread_mutex_unlock(&g_pt_mu);
            if (act == AMOTION_EVENT_ACTION_UP || pid == atomic_load(&g_gas_ptr_id)) {
                atomic_store(&g_gas_ptr_id, -1);
                atomic_store(&g_gas_nitro_active, 0);
            }
            if (act == AMOTION_EVENT_ACTION_UP || pid == atomic_load(&g_swipe_ptr_id)) {
                atomic_store(&g_swipe_ptr_id, -1);
                atomic_store(&g_swipe_drag_dy, 0.0f);
            }
            if (act == AMOTION_EVENT_ACTION_UP || pid == atomic_load(&g_touch_ptr_id)) {
                if (atomic_load(&g_touch_ptr_id) >= 0)
                    win32_post_mouse(g_touch_last_nx, g_touch_last_ny, 2);
                atomic_store(&g_touch_ptr_id, -1);
                atomic_store(&g_mouse_lmb_held, 0);
            }
        } else if (act == AMOTION_EVENT_ACTION_CANCEL) {
            pthread_mutex_lock(&g_pt_mu);
            for (int i = 0; i < MAX_PT; i++) { g_pts[i].active = 0; g_pts[i].btn = -1; }
            recompute_drv_mask_locked();
            pthread_mutex_unlock(&g_pt_mu);
            atomic_store(&g_gas_ptr_id, -1);
            atomic_store(&g_gas_nitro_active, 0);
            atomic_store(&g_swipe_ptr_id, -1);
            atomic_store(&g_swipe_drag_dy, 0.0f);
            if (atomic_load(&g_touch_ptr_id) >= 0)
                win32_post_mouse(g_touch_last_nx, g_touch_last_ny, 2);
            atomic_store(&g_touch_ptr_id, -1);
            atomic_store(&g_mouse_lmb_held, 0);
        }
        return 1;
    }
    return 0;
}

void android_main(struct android_app *app) {
    start_log_bridge();
    if (app && app->activity) g_asset_mgr = app->activity->assetManager;
    plat_fatal_log("android_main started (NFSProStreet_online arm64 v0.10.41-psvk-ctab-def Turnip27 DXVK+ps_vk NativeRouter)");
    app->onAppCmd = on_cmd;
    app->onInputEvent = on_input;
    for (;;) {
        int events;
        struct android_poll_source *source;
        while (ALooper_pollOnce(4, NULL, &events, (void **)&source) >= 0) {
            if (source) source->process(app, source);
            if (app->destroyRequested) return;
        }
    }
}
