; PS_ba0b0788d526  sha1_dxvk=ba0b0788d5267332dd7f03abc660849aff9b2d70  bytes=260  instrs=5
; used_by: IDI_DEBUGPOLY_FX.screen_poly_rgba_texture.p0
; ctab_consts: 0  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=5/5 (100.0%) pp_dst=0 reasons=[]

ps_2_0
def c0, 0, 1, 0, 0
dcl t0.xy
dcl_2d s0
mov r0.xy, t0
mov r0.zw, c0.x
texldb r0, r0, s0
mov r0.w, c0.y
mov oC0, r0
