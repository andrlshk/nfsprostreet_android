; PS_48bea481c9c0  sha1_dxvk=48bea481c9c0fa759f781c3674941e16045d0aad  bytes=228  instrs=3
; used_by: IDI_PARTICLES_FX.streak_flares.p0
; ctab_consts: 0  max_c=c-1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=3/3 (100.0%) pp_dst=0 reasons=[]

ps_2_0
dcl v0
dcl t0
dcl_2d s0
texldb r0, t0, s0
mul r0, r0, v0
mov oC0, r0
