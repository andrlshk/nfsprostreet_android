; PS_ef8d00f2d8d2  sha1_dxvk=ef8d00f2d8d2ad096a615b006d6d95f4fe9f4f60  bytes=2536  instrs=57
; used_by: IDI_WORLDNORMALMAP_FX.worldnormalmap.p0
; ctab_consts: 7  max_c=c13  samplers=[(3, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (2, 'SPECULAR_SAMPLER')]
; preshader: nin=3 nlit=0 nins=9 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul', 'mul']
; fp16_audit: tier=fp32_only safe=18/57 (31.6%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_2_0
def c11, 0, -0.75, -0.5, 0.2
def c12, 0.833333, 1, 0.3, 0.7
def c13, 1.5, 0, 0, 0
dcl v0.xyz
dcl t0
dcl t1.xyz
dcl t2.xyz
dcl t3
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dp3 r0.w, t2, t2
rsq r0.x, r0.w
mad r0.xyz, t2, r0.x, c3
nrm r1.xyz, r0
nrm r0.xyz, t3
nrm r2.xyz, t1
mul r3.xyz, r0.yzxw, r2.zxyw
mad r3.xyz, r2.yzxw, r0.zxyw, -r3
mul r3.xyz, r3, t3.w
mov r4.w, c6.x
mov r4.xy, t0
mov r4.z, c11.x
mov r5.xyz, r4
mov r5.w, c11.y
mov r6.x, t0.z
mov r6.y, t0.w
texldb r7, r4, s1
texldb r4, r4, s0
texldb r5, r5, s2
texld r6, r6, s3
add r6.yzw, r7.wzyx, c11.z
add r6.yzw, r6, r6
mul r3.xyz, r3, r6.z
mad r0.xyz, r6.w, r0, r3
mad r0.xyz, r6.y, r2, r0
mul r2.xyz, r0.y, c1
mad r2.xyz, c0, r0.x, r2
mad r0.xyz, c2, r0.z, r2
nrm r2.xyz, r0
dp3_sat r2.w, r1, r2
dp3 r5.w, r2, c3
pow r0.x, r2.w, c9.x
mul r0.yzw, r5.wzyx, c4.wzyx
mul r0.xyz, r0.x, r0.wzyx
add r0.w, r5.w, c11.w
mul r1.x, r0.w, c12.x
mad_sat r0.w, r0.w, c12.x, c12.y
max r2.x, r1.x, c11.x
mad r0.w, r0.w, c12.z, c12.w
mul r1.xyz, r0.w, c8
mad r2.xyz, c7, r2.x, r1
mad r1.xyz, r1, c13.x, r2
mul r2.xyz, r4, r6.x
mul r3.w, r4.w, v0.y
mad r4.xyz, r2, -r1, c12.y
mul r1.xyz, r1, r2
mul r0.xyz, r0, r4
mad r0.xyz, r0, r6.x, r1
add r0.w, -v0.z, c12.y
mul r1.xyz, r0.w, c10
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c5.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul r3.xyz, r0, r2
mov oC0, r3
