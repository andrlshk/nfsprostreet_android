; PS_b8faa37b5f13  sha1_dxvk=b8faa37b5f134b8023da00074fb03d489ecc1a53  bytes=3380  instrs=104
; used_by: IDI_CARNORMALMAP_FX.MatrixPalette.p0, IDI_CARNORMALMAP_FX.NoMatrixPalette.p0
; ctab_consts: 11  max_c=c21  samplers=[(5, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (3, 'ENVIROMAP_SAMPLER'), (4, 'MISCMAP1_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (2, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=2 nlit=12 nins=4 ops=['neg', 'cmp', 'neg', 'add']
; fp16_audit: tier=fp32_only safe=23/104 (22.1%) pp_dst=3 reasons=['hdr_env_un_tonemap', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c19, 2, -1, 1, 0
def c20, -0.001, 3.1, 1.5, 0.0001
def c21, 0.01, 7, 0, 0
dcl_color v0.w
dcl_color1 v1
dcl_texcoord v2
dcl_texcoord1 v3
dcl_texcoord4 v4
dcl_texcoord5 v5
dcl_texcoord6 v6.xyz
dcl_2d s0
dcl_2d s1
dcl_3d s2
dcl_cube s3
dcl_2d s4
dcl_2d s5
add r0.x, c20.x, v4.w
cmp r0.x, r0.x, c19.w, c19.z
add r0.x, r0.x, c9.x
mul r0.yzw, c20.y, v3.xxyz
texld r1, r0.yzw, s2
texld r2, v3, s2
add r0.yzw, r1.xxyz, r2.xxyz
add r0.yzw, r0, c19.y
texldb r1, v2, s1
mad r1.zw, r1.xyxy, c19.x, c19.y
add r2.xy, r1, r1
dp2add r1.x, r1.zwzw, -r1.zwzw, c19.z
rsq r1.x, r1.x
rcp r2.z, r1.x
add r1.xyz, r2, c19.y
mov r1.w, v3.w
mul r1.w, r1.w, v0.w
mad r1.xyz, r1.w, r1, c19.wwzw
min r2.x, c10.x, r1.w
nrm r3.xyz, r1
nrm r1.xyz, v5
nrm r4.xyz, v6
mul r2.yzw, r1.xzxy, r4.xyzx
mad r2.yzw, r1.xyzx, r4.xzxy, -r2
mul r2.yzw, r3.y, r2
mad r2.yzw, r3.x, r4.xxyz, r2
mad r1.xyz, r3.z, r1, r2.yzw
mad r0.yzw, r0, v4.w, r1.xxyz
nrm r3.xyz, r0.yzw
cmp r0.xyz, -r0.x, r3, r1
nrm r3.xyz, v4
dp3 r0.w, -r3, r0
add r0.w, r0.w, r0.w
mad r0.xyz, r0, -r0.w, -r3
dp3_sat r0.x, r0, c3
pow r1.w, r0.x, c15.y
mov_pp r0.xyz, c13
mad r0.xyz, r0, r1.w, c12
mul r0.xyz, r0, c6
texldb r4, v2, s0
min r2.yz, c14, r4.w
add r2.yz, -r2, c19.z
mul r0.w, r1.w, r2.y
mul r0.xyz, r0, r0.w
texldb r5, v2, s4
mad r0.w, r5.w, -r2.x, c19.z
add r1.w, -r0.w, c19.z
mul r2.xyw, r0.xyz, r1.w
mul r0.xyz, r0, r0.w
dp3_sat r1.w, c4, r1
mul r6.xyz, r1.w, c7
dp3_sat r1.w, c3, r1
mad r6.xyz, c6, r1.w, r6
dp3_sat r1.w, c5, r1
mad r6.xyz, c8, r1.w, r6
mul r5.xyz, r5, r6
add r5.xyz, r5, r5
mad r2.xyw, r2, c21.y, r5.xyz
dp3_sat r1.w, r3, r1
add r1.w, r1.w, c20.w
pow r3.w, r1.w, c15.x
min r1.w, c16.x, r3.w
mul r1.w, r1.w, c16.z
mov r5.xyz, c18
mad r5.xyz, r1.w, r5, c17
mad r7.xyz, r6, r5, -v1.w
mul r5.xyz, r6, r5
mad r7.xyz, c14.x, r7, v1.w
mul r6.xyz, r6, r7
mad r4.xyz, r4, r5, -r5
mad r4.xyz, c14.x, r4, r5
mov_pp oC0.w, r4.w
texldb r5, v2, s5
mad r5.xyz, r6, r5, -r4
min r1.w, c10.x, r5.w
mad r4.xyz, r1.w, r5, r4
add_sat r1.w, -r1.w, c20.z
lrp r5.xyz, r0.w, r4, r2.xyw
mul r2.xyw, r5.xyz, v2.z
mad r0.xyz, r0, v2.z, r2.xyw
mul r1.w, r2.z, r1.w
dp3 r2.x, -r3, r1
add r2.x, r2.x, r2.x
mad r1.xyz, r1, -r2.x, -r3
dp3 r2.x, r1, c0
dp3 r2.y, r1, c1
dp3 r2.z, r1, c2
texld r2, r2, s3
add r1.xyz, -r2, c11.x
max r3.xyz, c21.x, r1
rcp r1.x, r3.x
rcp r1.y, r3.y
rcp r1.z, r3.z
mul r1.xyz, r2, r1
mul r1.xyz, r1, v1
mul r1.xyz, r1.w, r1
mul r1.xyz, r0.w, r1
mul r1.xyz, r1, v5.w
mad r0.xyz, r1, v2.z, r0
add r1.xyz, r0, c11.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul_pp oC0.xyz, r0, r2
