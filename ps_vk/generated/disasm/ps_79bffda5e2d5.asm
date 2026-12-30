; PS_79bffda5e2d5  sha1_dxvk=79bffda5e2d542e93f65e1bf0125b4dc528e42ad  bytes=240  instrs=4
; used_by: IDI_WORLDDEPTH_FX.world.p0
; ctab_consts: 0  max_c=c-1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=1/4 (25.0%) pp_dst=3 reasons=['transcendental_or_rcp:rcp']

ps_2_0
dcl t0
dcl t1.xy
dcl_2d s0
texld_pp r0, t1, s0
rcp r1.w, t0.w
mul_pp r0.xyz, r1.w, t0.z
mov_pp oC0, r0
