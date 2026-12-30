; PS_3748aaab70e1  sha1_dxvk=3748aaab70e12d731cc0e2c275e3ebe57b7f3cc1  bytes=624  instrs=15
; used_by: IDI_WORLDCONSTANT_FX.lowlod.p0, IDI_WORLDCONSTANT_FX.world.p0
; ctab_consts: 4  max_c=c4  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=5/15 (33.3%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c4, 0, 1, 0, 0
dcl t0
dcl_2d s0
mov r0.xy, t0
mov r0.z, c4.x
mov r0.w, c3.x
texldb r0, r0, s0
mul r0.xyz, r0, c0.y
mul r1.w, r0.w, t0.z
add r0.w, -t0.w, c4.y
mul r2.xyz, r0.w, c2
mad r0.xyz, r0, t0.w, r2
add r2.xyz, r0, c1.x
rcp r3.x, r2.x
rcp r3.y, r2.y
rcp r3.z, r2.z
mul r1.xyz, r0, r3
mov oC0, r1
