; PS_0a371dd373b2  sha1_dxvk=0a371dd373b2831655a2d32e25bbf775f67497af  bytes=336  instrs=5
; used_by: IDI_DEBUGPOLY_FX.screen_poly_volume_texture.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=5/5 (100.0%) pp_dst=0 reasons=[]

ps_2_0
def c1, 1, 0, 0, 0
dcl t0.xy
dcl_3d s0
mov r0.xy, t0
mov r0.z, c0.x
texld r0, r0, s0
mov r0.w, c1.x
mov oC0, r0
