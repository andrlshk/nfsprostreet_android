; PS_9b4083cc5bf6  sha1_dxvk=9b4083cc5bf6132857c27eb95f11c90d90e3944f  bytes=3140  instrs=103
; used_by: IDI_CAR_FX.MatrixPalette.p0, IDI_CAR_FX.NoMatrixPalette.p0
; ctab_consts: 11  max_c=c17  samplers=[(0, 'DIFFUSE_SAMPLER'), (2, 'ENVIROMAP_SAMPLER'), (3, 'SHADOWMAP_SAMPLER'), (1, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=2 ops=['neg', 'cmp']
; fp16_audit: tier=fp32_only safe=13/103 (12.6%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c14, -0.001, 0, 1, 3.1
def c15, 0.333, 0.01, 0.1, 0.5
def c16, 0.2, 10, 0, 0
def c17, 0, 0.5, -1, 1
dcl_color v0.xyz
dcl_color1 v1.xyz
dcl_texcoord v2
dcl_texcoord1 v3.xyz
dcl_texcoord2 v4
dcl_texcoord4 v5
dcl_texcoord5 v6
dcl_2d s0
dcl_3d s1
dcl_cube s2
dcl_2d s3
mov r0, c17
mad r1, c9.w, r0.zxwx, r0.xwxw
mul r2.xy, c15.w, v4
rcp r2.z, v4.w
mad r3.w, r2.x, r2.z, c15.w
mad r3.z, r2.y, -r2.z, -c15.w
add r1.xy, r1, r3.wzzw
texld r4, r1, s3
mul r3.xy, r2, r2.z
mad r2.xy, r2, r2.z, c15.w
mad r1.x, v4.z, r2.z, -c10.x
add r5, r3.xzxz, c17.xyyx
mad r3.xy, r3, c17.wzzw, c17
add r1.yz, r1.xzw, r5.xzw
add r3.zw, r5.xyxy, r5.xyxy
texld r5, r1.yzzw, s3
mov r4.y, r5.x
mad r0, c9.w, r0.xwxz, r0.yxyx
add r0, r3.xyxy, r0
texld r5, r0, s3
mov r4.z, r5.x
texld r0, r0.zwzw, s3
mov r4.w, r0.x
nrm r0.xyz, v6
dp3_sat r0.w, c4, r0
max r1.y, c15.z, r0.w
add r0.w, -r1.y, c14.z
add r1.y, r1.y, -c15.z
mad r0.w, c10.y, -r0.w, r1.x
add r4, r4, -r0.w
cmp r4, r4, c14.z, c14.y
dp4 r1.x, r4, r4
add r2.w, -r2.y, c14.z
texld r2, r2.xwzw, s3
add r0.w, -r0.w, r2.x
cmp r0.w, r0.w, c14.z, c14.y
add r0.w, r1.x, r0.w
mul r0.w, r0.w, c16.x
mul r1.xz, r3.zyw, r3.zyw
mad_sat r1.xz, r1, -r1, c14.z
mad r0.w, r1.x, r1.z, -r0.w
add r0.w, -r0.w, c14.z
mul_sat r1.x, r1.y, c16.y
mad r0.w, r1.x, r0.w, -c11.x
add_sat r0.w, r0.w, c14.z
add_sat r1.x, r0.w, c15.w
dp3 r1.y, v0, c15.x
texldb r2, v2, s0
add r1.z, -r2.w, c14.z
mul r1.z, r1.z, c8.x
lrp r3.xyz, r1.z, v0, r1.y
mul r1.yzw, r2.xxyz, r3.xxyz
mul r1.xyz, r1.x, r1.yzw
mul r1.xyz, r1, v2.z
add r1.w, c14.x, v5.w
cmp r1.w, r1.w, c14.y, c14.z
add r1.w, r1.w, c13.x
mul r2.xyz, c14.w, v3
texld r3, r2, s1
texld r4, v3, s1
add r2.xyz, r3, r4
add r2.xyz, r2, -c14.z
mad r2.xyz, r2, v5.w, r0
nrm r3.xyz, r2
cmp r2.xyz, -r1.w, r3, r0
nrm r3.xyz, v5
dp3 r1.w, -r3, r2
add r1.w, r1.w, r1.w
mad r2.xyz, r2, -r1.w, -r3
dp3_sat r1.w, r2, c4
pow r2.x, r1.w, c12.y
mov r4.xyz, c7
mad r4.xyz, r4, r2.x, c6
mul r4.xyz, r4, c5
min r5.xy, c8.yzzw, r2.w
mov oC0.w, r2.w
add r2.yz, -r5.xxyw, c14.z
mul r1.w, r2.x, r2.y
mul r2.xyw, r4.xyz, r1.w
mul r2.xyw, r2, v2.z
mad r1.xyz, r2.xyw, r0.w, r1
dp3 r0.w, -r3, r0
add r0.w, r0.w, r0.w
mad r0.xyz, r0, -r0.w, -r3
dp3 r2.x, r0, c0
dp3 r2.y, r0, c1
dp3 r2.w, r0, c2
texld r0, r2.xyw, s2
add r2.xyw, -r0.xyz, c3.x
max r3.xyz, c15.y, r2.xyw
rcp r2.x, r3.x
rcp r2.y, r3.y
rcp r2.w, r3.z
mul r0.xyz, r0, r2.xyw
mul r0.xyz, r0, v1
mul r0.xyz, r2.z, r0
mul r0.xyz, r0, v6.w
mad r0.xyz, r0, v2.z, r1
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
