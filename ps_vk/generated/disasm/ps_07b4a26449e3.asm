; PS_07b4a26449e3  sha1_dxvk=07b4a26449e3dda4412359d71f1a23066157332d  bytes=4564  instrs=160
; used_by: IDI_CARNORMALMAP_FX.MatrixPalette.p0, IDI_CARNORMALMAP_FX.NoMatrixPalette.p0
; ctab_consts: 13  max_c=c26  samplers=[(5, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (3, 'ENVIROMAP_SAMPLER'), (4, 'MISCMAP1_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (6, 'SHADOWMAP_SAMPLER'), (2, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=3 nlit=16 nins=5 ops=['neg', 'cmp', 'neg', 'add', 'mul']
; fp16_audit: tier=fp32_only safe=21/160 (13.1%) pp_dst=3 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[6]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c22, -0.001, 3.1, 1.5, 0.1
def c23, 2, -1, 1, 0
def c24, 0.5, 0, 1, -1
def c25, 0.111111, 10, 0.0001, 0.01
def c26, 7, 0, 0, 0
dcl_color v0.w
dcl_color1 v1
dcl_texcoord v2
dcl_texcoord1 v3
dcl_texcoord2 v4
dcl_texcoord4 v5
dcl_texcoord5 v6
dcl_texcoord6 v7.xyz
dcl_2d s0
dcl_2d s1
dcl_3d s2
dcl_cube s3
dcl_2d s4
dcl_2d s5
dcl_2d s6
texldb r0, v2, s1
mad r0.zw, r0.xyxy, c23.x, c23.y
add r1.xy, r0, r0
dp2add r0.x, r0.zwzw, -r0.zwzw, c23.z
rsq r0.x, r0.x
rcp r1.z, r0.x
add r0.xyz, r1, c23.y
mov r0.w, v3.w
mul r0.w, r0.w, v0.w
mad r0.xyz, r0.w, r0, c23.wwzw
min r1.x, c10.x, r0.w
nrm r2.xyz, r0
nrm r0.xyz, v6
nrm r3.xyz, v7
mul r1.yzw, r0.xzxy, r3.xyzx
mad r1.yzw, r0.xyzx, r3.xzxy, -r1
mul r1.yzw, r2.y, r1
mad r1.yzw, r2.x, r3.xxyz, r1
mad r0.xyz, r2.z, r0, r1.yzw
dp3_sat r0.w, c3, r0
mov_sat r1.y, r0.w
mul r2.xyz, r0.w, c6
max r0.w, c22.w, r1.y
add r1.y, -r0.w, c23.z
add r0.w, r0.w, -c22.w
rcp r1.z, v4.w
mad r1.w, v4.z, r1.z, -c17.x
mad r1.y, c17.y, -r1.y, r1.w
mov r3, c24
mad r3, c16.w, r3.yzyw, r3.xyxy
mul r4.xy, c24.x, v4
mul r5.x, r1.z, r4.x
mad r5.y, r4.y, -r1.z, c24.x
add r3, r3, r5.xyxy
add r4.zw, r5.xyxy, c24.xyxy
texld r6, r3, s6
mov r6.z, r6.x
texld r3, r3.zwzw, s6
mov r6.w, r3.x
mov r3.yzw, c23
mad r3, c16.w, r3.ywzw, r3.wzwz
mad r7.xy, r4, r1.z, c24.x
mad r5.z, r4.x, r1.z, c24.x
mov r7.w, -r7.y
add r1.zw, r3.xyxy, r7.xyxw
add r3.xy, r3.zwzw, r7.xwzw
texld r8, r1.zwzw, s6
mov r6.x, r8.x
texld r3, r3, s6
mov r6.y, r3.x
add r3, -r1.y, r6
cmp r3, r3, c23.z, c23.w
dp4 r1.z, r3, r3
add r7.z, -r7.y, c23.z
texld r3, r7.xzzw, s6
add r1.w, -r1.y, r3.x
cmp r1.w, r1.w, c23.z, c23.w
add r1.z, r1.z, r1.w
add r3.xy, r5.zyzw, c11.x
texld r3, r3, s6
add r4.xy, r4.zwzw, -c11.x
texld r5, r4.zwzw, s6
mov r3.yz, r5.x
texld r4, r4, s6
mov r3.w, r4.x
add r3, -r1.y, r3
cmp r3, r3, c23.z, c23.w
dp4 r1.y, r3, r3
add r1.y, r1.z, r1.y
mul r1.y, r1.y, c25.x
mul_sat r0.w, r0.w, c25.y
mul_sat r0.w, r1.y, r0.w
add_sat r0.w, r0.w, c24.x
dp3_sat r1.y, c4, r0
mul r1.yzw, r1.y, c7.xxyz
mad r1.yzw, r2.xxyz, r0.w, r1
add r0.w, r0.w, -c24.x
dp3_sat r2.x, c5, r0
mad r1.yzw, c8.xxyz, r2.x, r1
nrm r2.xyz, v5
dp3_sat r2.w, r2, r0
add r2.w, r2.w, c25.z
pow r3.x, r2.w, c18.x
min r2.w, c19.x, r3.x
mul r2.w, r2.w, c19.z
mov r3.xyz, c21
mad r3.xyz, r2.w, r3, c20
mad r4.xyz, r1.yzw, r3, -v1.w
mul r3.xyz, r1.yzw, r3
mad r4.xyz, c15.x, r4, v1.w
mul r4.xyz, r1.yzw, r4
texldb r5, v2, s0
mad r5.xyz, r5, r3, -r3
mad r3.xyz, c15.x, r5, r3
texldb r6, v2, s5
mad r4.xyz, r4, r6, -r3
min r2.w, c10.x, r6.w
mad r3.xyz, r2.w, r4, r3
add_sat r2.w, -r2.w, c22.z
texldb r4, v2, s4
mul r1.yzw, r1, r4.xxyz
mad r1.x, r4.w, -r1.x, c23.z
add r1.yzw, r1, r1
mul r4.xyz, c22.y, v3
texld r4, r4, s2
texld r6, v3, s2
add r4.xyz, r4, r6
add r4.xyz, r4, c23.y
mad r4.xyz, r4, v5.w, r0
nrm r5.xyz, r4
add r3.w, c22.x, v5.w
cmp r3.w, r3.w, c23.w, c23.z
add r3.w, r3.w, c9.x
cmp r4.xyz, -r3.w, r5, r0
dp3 r3.w, -r2, r4
add r3.w, r3.w, r3.w
mad r4.xyz, r4, -r3.w, -r2
dp3_sat r3.w, r4, c3
pow r4.x, r3.w, c18.y
mov_pp r5.xyz, c14
mad r4.yzw, r5.xxyz, r4.x, c13.xxyz
mul r4.yzw, r4, c6.xxyz
min r6.xy, c15.yzzw, r5.w
mov_pp oC0.w, r5.w
add r5.xy, -r6, c23.z
mul r3.w, r4.x, r5.x
mul r2.w, r2.w, r5.y
mul r4.xyz, r4.yzw, r3.w
add r3.w, -r1.x, c23.z
mul r5.xyz, r4, r3.w
mul r4.xyz, r1.x, r4
mad r1.yzw, r5.xxyz, c26.x, r1
lrp r5.xyz, r1.x, r3, r1.yzw
mul r1.yzw, r5.xxyz, v2.z
add r0.w, r0.w, r0.w
mul r3.xyz, r4, v2.z
mad r1.yzw, r3.xxyz, r0.w, r1
dp3 r0.w, -r2, r0
add r0.w, r0.w, r0.w
mad r0.xyz, r0, -r0.w, -r2
dp3 r2.x, r0, c0
dp3 r2.y, r0, c1
dp3 r2.z, r0, c2
texld r0, r2, s3
add r2.xyz, -r0, c12.x
max r3.xyz, c25.w, r2
rcp r2.x, r3.x
rcp r2.y, r3.y
rcp r2.z, r3.z
mul r0.xyz, r0, r2
mul r0.xyz, r0, v1
mul r0.xyz, r2.w, r0
mul r0.xyz, r1.x, r0
mul r0.xyz, r0, v6.w
mad r0.xyz, r0, v2.z, r1.yzw
add r1.xyz, r0, c12.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul_pp oC0.xyz, r0, r2
