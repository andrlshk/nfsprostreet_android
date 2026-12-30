; PS_b34739a287bb  sha1_dxvk=b34739a287bb18e844a5055b3812b0abb5041a5e  bytes=504  instrs=11
; used_by: IDI_TREELEAVES_FX.treeleaves.p0
; ctab_consts: 2  max_c=c2  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=1/11 (9.1%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c2, 1, 0, 0, 0
dcl t0
dcl t1.xyz
dcl_2d s0
texld r0, t0, s0
add r1.w, -t0.w, c2.x
mul r1.xyz, r1.w, c1
mul r2.xyz, r0, t1
mad r1.xyz, r2, t0.w, r1
add r2.xyz, r1, c0.x
rcp r3.x, r2.x
rcp r3.y, r2.y
rcp r3.z, r2.z
mul r0.xyz, r1, r3
mov oC0, r0
