; PS_4589f2261dff  sha1_dxvk=4589f2261dfff9b2a1b4b5ddcbe36ee7c20b6ec2  bytes=3436  instrs=115
; used_by: IDI_CAR_FX.MatrixPalette.p0, IDI_CAR_FX.NoMatrixPalette.p0
; ctab_consts: 11  max_c=c18  samplers=[(0, 'DIFFUSE_SAMPLER'), (2, 'ENVIROMAP_SAMPLER'), (3, 'SHADOWMAP_SAMPLER'), (1, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=2 nlit=12 nins=3 ops=['neg', 'cmp', 'mul']
; fp16_audit: tier=fp32_only safe=13/115 (11.3%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c15, -0.001, 0, 1, 3.1
def c16, 0.333, 0.01, 0.1, 0.5
def c17, 0.111111, 10, 0, 0
def c18, 0, 0.5, -1, 1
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
mov r0, c18
mad r1, c11.w, r0.zxwx, r0.xwxw
mul r2.xy, c16.w, v4
rcp r2.z, v4.w
mad r3.w, r2.x, r2.z, c16.w
mad r3.z, r2.y, -r2.z, -c16.w
add r1.xy, r1, r3.wzzw
texld r4, r1, s3
mul r3.xy, r2, r2.z
mad r2.xy, r2, r2.z, c16.w
mad r1.x, v4.z, r2.z, -c12.x
add r5, r3.xzxz, c18.xyyx
mad r3, r3.xyxy, c18.wzwz, c18.xy
add r1.yz, r1.xzw, r5.xzw
add r5.xy, r5, r5
texld r6, r1.yzzw, s3
mov r4.y, r6.x
nrm r6.xyz, v6
dp3_sat r1.y, c6, r6
max r2.z, c16.z, r1.y
add r1.y, -r2.z, c15.z
add r1.z, r2.z, -c16.z
mad r1.x, c12.y, -r1.y, r1.x
mad r0, c11.w, r0.xwxz, r0.yxyx
add r0, r3.xyxy, r0
texld r7, r0, s3
mov r4.z, r7.x
texld r0, r0.zwzw, s3
mov r4.w, r0.x
add r0, r4, -r1.x
cmp r0, r0, c15.z, c15.y
dp4 r0.x, r0, r0
add r2.w, -r2.y, c15.z
texld r2, r2.xwzw, s3
add r0.y, -r1.x, r2.x
cmp r0.y, r0.y, c15.z, c15.y
add r0.x, r0.x, r0.y
add r0.yz, r3.xzw, c4.x
texld r2, r0.yzzw, s3
mov r0.yz, r3.xzw
add r1.yw, r3.xzzw, -c4.x
texld r3, r0.yzzw, s3
mov r2.yz, r3.x
texld r3, r1.ywzw, s3
mov r2.w, r3.x
add r2, -r1.x, r2
cmp r2, r2, c15.z, c15.y
dp4 r0.y, r2, r2
add r0.x, r0.x, r0.y
mul r0.x, r0.x, c17.x
mul r0.yz, r5.xxyw, r5.xxyw
mad_sat r0.yz, r0, -r0, c15.z
mad r0.x, r0.y, r0.z, -r0.x
add r0.x, -r0.x, c15.z
mul_sat r0.y, r1.z, c17.y
mad r0.x, r0.y, r0.x, -c13.x
add_sat r0.x, r0.x, c15.z
add_sat r0.y, r0.x, c16.w
dp3 r0.z, v0, c16.x
texldb r1, v2, s0
add r0.w, -r1.w, c15.z
mul r0.w, r0.w, c10.x
lrp r2.xyz, r0.w, v0, r0.z
mul r1.xyz, r1, r2
mul r0.yzw, r0.y, r1.xxyz
mul r0.yzw, r0, v2.z
add r1.x, c15.x, v5.w
cmp r1.x, r1.x, c15.y, c15.z
add r1.x, r1.x, c3.x
mul r2.xyz, c15.w, v3
texld r2, r2, s1
texld r3, v3, s1
add r2.xyz, r2, r3
add r2.xyz, r2, -c15.z
mad r2.xyz, r2, v5.w, r6
nrm r3.xyz, r2
cmp r1.xyz, -r1.x, r3, r6
nrm r2.xyz, v5
dp3 r2.w, -r2, r1
add r2.w, r2.w, r2.w
mad r1.xyz, r1, -r2.w, -r2
dp3_sat r1.x, r1, c6
pow r2.w, r1.x, c14.y
mov r1.xyz, c9
mad r1.xyz, r1, r2.w, c8
mul r1.xyz, r1, c7
min r3.xy, c10.yzzw, r1.w
mov oC0.w, r1.w
add r3.xy, -r3, c15.z
mul r1.w, r2.w, r3.x
mul r1.xyz, r1, r1.w
mul r1.xyz, r1, v2.z
mad r0.xyz, r1, r0.x, r0.yzw
dp3 r0.w, -r2, r6
add r0.w, r0.w, r0.w
mad r1.xyz, r6, -r0.w, -r2
dp3 r2.x, r1, c0
dp3 r2.y, r1, c1
dp3 r2.z, r1, c2
texld r1, r2, s2
add r2.xyz, -r1, c5.x
max r3.xzw, c16.y, r2.xyyz
rcp r2.x, r3.x
rcp r2.y, r3.z
rcp r2.z, r3.w
mul r1.xyz, r1, r2
mul r1.xyz, r1, v1
mul r1.xyz, r3.y, r1
mul r1.xyz, r1, v6.w
mad r0.xyz, r1, v2.z, r0
add r1.xyz, r0, c5.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
