; PS_293e58a605ab  sha1_dxvk=293e58a605ab60c274311d55be9ecfda43c6282d  bytes=2168  instrs=58
; used_by: IDI_CAR_FX.MatrixPalette.p0, IDI_CAR_FX.NoMatrixPalette.p0
; ctab_consts: 8  max_c=c12  samplers=[(0, 'DIFFUSE_SAMPLER'), (2, 'ENVIROMAP_SAMPLER'), (1, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=2 ops=['neg', 'cmp']
; fp16_audit: tier=fp32_only safe=11/58 (19.0%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_or_fp32_cmp', 'texcoord_math', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_2_0
def c11, -0.001, 0, 1, 3.1
def c12, 0.333, 0.01, 0, 0
dcl v0.xyz
dcl v1.xyz
dcl t0
dcl t1.xyz
dcl t4
dcl t5
dcl_2d s0
dcl_3d s1
dcl_cube s2
add r0.w, t4.w, c11.x
cmp r0.x, r0.w, c11.y, c11.z
add r0.x, r0.x, c10.x
mul r1.xyz, t1, c11.w
nrm r2.xyz, t5
nrm r3.xyz, t4
dp3 r1.w, -r3, r2
add r1.w, r1.w, r1.w
mad r4.xyz, r2, -r1.w, -r3
dp3 r5.x, r4, c0
dp3 r5.y, r4, c1
dp3 r5.z, r4, c2
texld r1, r1, s1
texld r4, t1, s1
texldb r6, t0, s0
texld r5, r5, s2
add r0.yzw, r1.wzyx, r4.wzyx
add r0.yzw, r0, -c11.z
mad r1.xyz, r0.wzyx, t4.w, r2
nrm r4.xyz, r1
cmp r0.xyz, -r0.x, r4, r2
dp3 r0.w, -r3, r0
add r0.w, r0.w, r0.w
mad r0.xyz, r0, -r0.w, -r3
dp3_sat r5.w, r0, c4
pow r0.x, r5.w, c9.y
mov r1.xyz, c7
mad r0.yzw, r1.wzyx, r0.x, c6.wzyx
mul r0.yzw, r0, c5.wzyx
min r5.w, c8.y, r6.w
add r5.w, -r5.w, c11.z
mul r5.w, r0.x, r5.w
mul r0.xyz, r0.wzyx, r5.w
dp3 r0.w, v0, c12.x
add r5.w, -r6.w, c11.z
mul r5.w, r5.w, c8.x
lrp r1.xyz, r5.w, v0, r0.w
mul r1.xyz, r6, r1
mul r1.xyz, r1, t0.z
mad r0.xyz, r0, t0.z, r1
add r1.xyz, -r5, c3.x
max r2.xyz, c12.y, r1
rcp r1.x, r2.x
rcp r1.y, r2.y
rcp r1.z, r2.z
mul r1.xyz, r5, r1
mul r1.xyz, r1, v1
min r0.w, c8.z, r6.w
add r0.w, -r0.w, c11.z
mul r1.xyz, r1, r0.w
mul r1.xyz, r1, t5.w
mad r0.xyz, r1, t0.z, r0
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul r6.xyz, r0, r2
mov oC0, r6
