#include <stdint.h>
static float g_display_aspect = 0.f;
static float g_hud_center = 320.f;
static float g_minimap_offset = 0.f;
static unsigned g_w = 0, g_h = 0;

void nfs_widescreen_init(const char *game_root) { (void)game_root; }
void nfs_widescreen_set_display_aspect(float aspect) { g_display_aspect = (aspect > 1.f && aspect < 8.f) ? aspect : 0.f; }
void nfs_widescreen_set_resolution(unsigned width, unsigned height) { g_w = width; g_h = height; (void)g_w; (void)g_h; (void)g_display_aspect; }
int nfs_widescreen_hud_entries(void) { return 0; }
void nfs_widescreen_set_minimap_offset(float dy) { g_minimap_offset = dy; (void)g_minimap_offset; }
void nfs_widescreen_set_frame_rate(unsigned fps) { (void)fps; }
void nfs_widescreen_apply_frame_rate(void) {}
void nfs_frontend_cursor_units(int on) { (void)on; }
float nfs_widescreen_hud_pos_x(void) { return g_hud_center; }
void recomp_hook(uint32_t va) { (void)va; }
