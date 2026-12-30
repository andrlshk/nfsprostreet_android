; VS_8007d226b87c  sha1_dxvk=8007d226b87cc63f0bc27bd5054087f284829358  bytes=180  instrs=3
; used_by: IDI_DEBUGPOLY_FX.screen_poly_depth.p0, IDI_DEBUGPOLY_FX.screen_poly_double.p0, IDI_DEBUGPOLY_FX.screen_poly_alpha.p0, IDI_DEBUGPOLY_FX.screen_poly_multiply_textures_alpha.p0, IDI_DEBUGPOLY_FX.screen_poly_volume_texture.p0, IDI_DEBUGPOLY_FX.screen_poly_fp32_texture.p0, IDI_DEBUGPOLY_FX.screen_poly_1d_texture.p0, IDI_DEBUGPOLY_FX.screen_poly_alpha_texture.p0 ...
; ctab_consts: 0  max_c=c0  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c0, 2.00432e+09, 0, 0, 0
dcl_position v0
dcl_texcoord v1
mov oPos, v0
mov oD0, c0.x
mov oT0, v1
