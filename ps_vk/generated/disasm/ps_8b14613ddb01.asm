; PS_8b14613ddb01  sha1_dxvk=8b14613ddb01050aa741536d5579cdb606232ef9  bytes=380  instrs=9
; used_by: IDI_SMOKE_FX.smoke.p0
; ctab_consts: 1  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=3/9 (33.3%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
dcl t0.xyz
dcl v0
dcl_2d s0
texld r0, t0, s0
add r0.xyz, v0, c0.x
rcp r1.x, r0.x
rcp r1.y, r0.y
rcp r1.z, r0.z
mul r1.xyz, r1, v0
mul r0.x, r0.w, v0.w
mul r1.w, r0.x, t0.z
mov oC0, r1
