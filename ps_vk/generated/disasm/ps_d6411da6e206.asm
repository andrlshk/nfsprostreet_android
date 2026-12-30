; PS_d6411da6e206  sha1_dxvk=d6411da6e20679b39596e93238a3eea97ffd2e61  bytes=3756  instrs=121
; used_by: IDI_CARNORMALMAP_FX.MatrixPalette.p0, IDI_CARNORMALMAP_FX.NoMatrixPalette.p0
; ctab_consts: 12  max_c=c22  samplers=[(5, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (3, 'ENVIROMAP_SAMPLER'), (4, 'MISCMAP1_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (6, 'SHADOWMAP_SAMPLER'), (2, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=2 nlit=12 nins=4 ops=['neg', 'cmp', 'neg', 'add']
; fp16_audit: tier=fp32_only safe=20/121 (16.5%) pp_dst=3 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[6]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c20, 2, -1, 1, 0
def c21, -0.001, 3.1, 1.5, 0.1
def c22, 0.5, 0.0001, 0.01, 7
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
mul r0.xy, c22.x, v4
rcp r0.z, v4.w
mad r0.xy, r0, r0.z, c22.x
mad r0.z, v4.z, r0.z, -c15.x
add r0.w, -r0.y, c20.z
texld r1, r0.xwzw, s6
texldb r2, v2, s1
mad r0.xy, r2, c20.x, c20.y
add r1.yz, r2.xxyw, r2.xxyw
dp2add r0.x, r0, -r0, c20.z
rsq r0.x, r0.x
rcp r1.w, r0.x
add r0.xyw, r1.yzzw, c20.y
mov r1.w, v3.w
mul r1.y, r1.w, v0.w
mad r0.xyw, r1.y, r0, c20.wwz
min r2.x, c10.x, r1.y
nrm r3.xyz, r0.xyw
nrm r4.xyz, v6
nrm r5.xyz, v7
mul r0.xyw, r4.zxzy, r5.yzzx
mad r0.xyw, r4.yzzx, r5.zxzy, -r0
mul r0.xyw, r3.y, r0
mad r0.xyw, r3.x, r5.xyz, r0
mad r0.xyw, r3.z, r4.xyz, r0
dp3_sat r1.y, c3, r0.xyw
mov_sat r1.z, r1.y
mul r2.yzw, r1.y, c6.xxyz
max r3.x, c21.w, r1.z
add r1.y, -r3.x, c20.z
mad r0.z, c15.y, -r1.y, r0.z
add r0.z, r1.x, -r0.z
cmp r0.z, r0.z, c20.z, c20.w
add_sat r0.z, r0.z, c22.x
dp3_sat r1.x, c4, r0.xyw
mul r1.xyz, r1.x, c7
mad r1.xyz, r2.yzw, r0.z, r1
add r0.z, r0.z, -c22.x
dp3_sat r1.w, c5, r0.xyw
mad r1.xyz, c8, r1.w, r1
texldb r3, v2, s4
mul r2.yzw, r1.xxyz, r3.xxyz
mad r1.w, r3.w, -r2.x, c20.z
add r2.xyz, r2.yzw, r2.yzw
mul r3.xyz, c21.y, v3
texld r3, r3, s2
texld r4, v3, s2
add r3.xyz, r3, r4
add r3.xyz, r3, c20.y
mad r3.xyz, r3, v5.w, r0.xyw
nrm r4.xyz, r3
add r2.w, c21.x, v5.w
cmp r2.w, r2.w, c20.w, c20.z
add r2.w, r2.w, c9.x
cmp r3.xyz, -r2.w, r4, r0.xyw
nrm r4.xyz, v5
dp3 r2.w, -r4, r3
add r2.w, r2.w, r2.w
mad r3.xyz, r3, -r2.w, -r4
dp3_sat r2.w, r3, c3
pow r3.x, r2.w, c16.y
mov_pp r5.xyz, c13
mad r3.yzw, r5.xxyz, r3.x, c12.xxyz
mul r3.yzw, r3, c6.xxyz
texldb r5, v2, s0
min r6.xy, c14.yzzw, r5.w
add r6.xy, -r6, c20.z
mul r2.w, r3.x, r6.x
mul r3.xyz, r3.yzw, r2.w
add r2.w, -r1.w, c20.z
mul r6.xzw, r3.xyyz, r2.w
mul r3.xyz, r1.w, r3
mad r2.xyz, r6.xzw, c22.w, r2
dp3_sat r2.w, r4, r0.xyw
add r2.w, r2.w, c22.y
pow r3.w, r2.w, c16.x
min r2.w, c17.x, r3.w
mul r2.w, r2.w, c17.z
mov r7.xyz, c19
mad r6.xzw, r2.w, r7.xyyz, c18.xyyz
mad r7.xyz, r1, r6.xzw, -v1.w
mul r6.xzw, r1.xyyz, r6
mad r7.xyz, c14.x, r7, v1.w
mul r1.xyz, r1, r7
mad r5.xyz, r5, r6.xzw, -r6.xzw
mad r5.xyz, c14.x, r5, r6.xzw
mov_pp oC0.w, r5.w
texldb r7, v2, s5
mad r1.xyz, r1, r7, -r5
min r2.w, c10.x, r7.w
mad r1.xyz, r2.w, r1, r5
add_sat r2.w, -r2.w, c21.z
lrp r5.xyz, r1.w, r1, r2
mul r1.xyz, r5, v2.z
add r0.z, r0.z, r0.z
mul r2.xyz, r3, v2.z
mad r1.xyz, r2, r0.z, r1
mul r0.z, r6.y, r2.w
dp3 r2.x, -r4, r0.xyw
add r2.x, r2.x, r2.x
mad r0.xyw, r0, -r2.x, -r4.xyz
dp3 r2.x, r0.xyw, c0
dp3 r2.y, r0.xyw, c1
dp3 r2.z, r0.xyw, c2
texld r2, r2, s3
add r0.xyw, -r2.xyz, c11.x
max r3.xyz, c22.z, r0.xyw
rcp r0.x, r3.x
rcp r0.y, r3.y
rcp r0.w, r3.z
mul r0.xyw, r2.xyz, r0
mul r0.xyw, r0, v1.xyz
mul r0.xyz, r0.z, r0.xyw
mul r0.xyz, r1.w, r0
mul r0.xyz, r0, v6.w
mad r0.xyz, r0, v2.z, r1
add r1.xyz, r0, c11.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul_pp oC0.xyz, r0, r2
