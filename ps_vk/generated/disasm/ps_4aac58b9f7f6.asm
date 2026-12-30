; PS_4aac58b9f7f6  sha1_dxvk=4aac58b9f7f61eb5cc39baa6fbde62c34a2cf5fc  bytes=184  instrs=4
; used_by: IDI_WORLDDEPTH_FX.skinned.p0
; ctab_consts: 0  max_c=c0  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=1/4 (25.0%) pp_dst=3 reasons=['transcendental_or_rcp:rcp']

ps_2_0
def c0, 1, 0, 0, 0
dcl t0
rcp r0.w, t0.w
mul_pp r0.xyz, r0.w, t0.z
mov_pp r0.w, c0.x
mov_pp oC0, r0
