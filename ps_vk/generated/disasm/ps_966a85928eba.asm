; PS_966a85928eba  sha1_dxvk=966a85928eba8918f790e1318a7a0fe9561620ca  bytes=200  instrs=2
; used_by: IDI_VISUALTREATMENT_FX.screen_passthru.p0
; ctab_consts: 0  max_c=c-1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=2/2 (100.0%) pp_dst=0 reasons=[]

ps_2_0
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
mov oC0, r0
