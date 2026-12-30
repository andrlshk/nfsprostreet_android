; PS_46003eef338a  sha1_dxvk=46003eef338a7ad418e73eba3160c06329091541  bytes=680  instrs=7
; used_by: IDI_DEBUGPOLY_FX.screen_poly_double.p0
; ctab_consts: 1  max_c=c2  samplers=[(0, 'MISCMAP1_SAMPLER')]
; preshader: nin=1 nlit=0 nins=2 ops=['rcp', 'rcp']
; fp16_audit: tier=fp32_only safe=1/7 (14.3%) pp_dst=0 reasons=['texcoord_math']

ps_2_0
def c2, 0.5, 0, 0, 0
dcl t0.xy
dcl_2d s0
mov r0.xy, c0
mad r0.xy, t0, r0, c2.x
frc r0.zw, r0.wzyx
add r0.xy, r0, -r0.wzyx
mul r0.xy, r0, c1
texld r0, r0, s0
mov oC0, r0
