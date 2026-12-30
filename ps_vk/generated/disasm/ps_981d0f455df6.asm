; PS_981d0f455df6  sha1_dxvk=981d0f455df622574d57b7525a2369019c2f1511  bytes=204  instrs=2
; used_by: IDI_DEBUGPOLY_FX.screen_poly_1d_texture.p0
; ctab_consts: 0  max_c=c-1  samplers=[(0, 'MISCMAP1D_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=2/2 (100.0%) pp_dst=0 reasons=[]

ps_2_0
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
mov oC0, r0
