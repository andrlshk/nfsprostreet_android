; PS_c8ae06cbfdde  sha1_dxvk=c8ae06cbfddeef7ed84a988258b3430dd7a8308f  bytes=2516  instrs=67
; used_by: IDI_CARVINYL_FX.MatrixPalette.p0, IDI_CARVINYL_FX.NoMatrixPalette.p0
; ctab_consts: 8  max_c=c13  samplers=[(1, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (3, 'ENVIROMAP_SAMPLER'), (2, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=2 nlit=12 nins=4 ops=['neg', 'cmp', 'neg', 'add']
; fp16_audit: tier=mixed_fp16_fp32 safe=33/67 (49.3%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c12, -0.001, 0, 1, 3.1
def c13, 4, 0.01, 0, 0
dcl_color v0
dcl_color1 v1
dcl_texcoord v2
dcl_texcoord1 v3.xyz
dcl_texcoord4 v4
dcl_texcoord5 v5
dcl_texcoord6 v6.x
dcl_2d s0
dcl_2d s1
dcl_3d s2
dcl_cube s3
add r0.x, c12.x, v4.w
cmp r0.x, r0.x, c12.y, c12.z
add r0.x, r0.x, c3.x
mul r0.yzw, c12.w, v3.xxyz
texld r1, r0.yzw, s2
texld r2, v3, s2
add r0.yzw, r1.xxyz, r2.xxyz
add r0.yzw, r0, -c12.z
nrm r1.xyz, v5
mad r0.yzw, r0, v4.w, r1.xxyz
nrm r2.xyz, r0.yzw
cmp r0.xyz, -r0.x, r2, r1
nrm r2.xyz, v4
dp3 r0.w, -r2, r0
add r0.w, r0.w, r0.w
mad r0.xyz, r0, -r0.w, -r2
dp3_sat r0.x, r0, c6
pow r1.w, r0.x, c11.y
mov r0.xyz, c9
mad r0.xyz, r0, r1.w, c8
mul r0.xyz, r0, c7
texldb r3, v2, s0
max r0.w, r3.w, c12.y
min r4.xy, c10.yzzw, r0.w
add r4.xy, -r4, c12.z
min r0.w, c10.w, r3.w
add r0.w, -r0.w, c12.z
mul r4.xy, r4.yxzw, r0.w
mul r0.w, r1.w, r4.y
mul r0.xyz, r0, r0.w
mad r5, v0, r3, -v0
mul_sat r0.w, r3.w, c13.x
mad r3, c10.w, r5, v0
mov r5.xyz, v0
lrp r4.yzw, c10.x, r5.xxyz, v1.w
mov r5.xzw, v2
mov r5.y, v6.x
texldb r5, r5, s1
mul r6.xyz, r4.yzw, r5
mul r6.w, r0.w, r5.w
min r0.w, c4.x, r5.w
lrp r5, r0.w, r6, r3
mul r3.xyz, r5, v2.z
mov oC0.w, r5.w
mad r0.xyz, r0, v2.z, r3
dp3 r0.w, -r2, r1
add r0.w, r0.w, r0.w
mad r1.xyz, r1, -r0.w, -r2
dp3 r2.x, r1, c0
dp3 r2.y, r1, c1
dp3 r2.z, r1, c2
texld r1, r2, s3
add r2.xyz, -r1, c5.x
max r3.xyz, c13.y, r2
rcp r2.x, r3.x
rcp r2.y, r3.y
rcp r2.z, r3.z
mul r1.xyz, r1, r2
mul r1.xyz, r1, v1
mul r1.xyz, r4.x, r1
mul r1.xyz, r1, v5.w
mad r0.xyz, r1, v2.z, r0
add r1.xyz, r0, c5.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
