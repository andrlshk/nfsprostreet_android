; PS_4a7bd39145ca  sha1_dxvk=4a7bd39145ca48ba0aabd5028a3a23e2012f7b71  bytes=248  instrs=4
; used_by: IDI_DEBUGPOLY_FX.screen_poly_depth.p0, IDI_DEBUGPOLY_FX.screen_poly_fp32_texture.p0
; ctab_consts: 0  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=4/4 (100.0%) pp_dst=0 reasons=[]

ps_2_0
def c0, 1, 0, 0, 0
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
mov r0.xyz, r0.x
mov r0.w, c0.x
mov oC0, r0
