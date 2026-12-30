; PS_bb03ab395d5a  sha1_dxvk=bb03ab395d5a53f3222b560bae5ff0e9614c9db6  bytes=3800  instrs=125
; used_by: IDI_CARVINYL_FX.MatrixPalette.p0, IDI_CARVINYL_FX.NoMatrixPalette.p0
; ctab_consts: 11  max_c=c19  samplers=[(1, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (3, 'ENVIROMAP_SAMPLER'), (4, 'SHADOWMAP_SAMPLER'), (2, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=3 nlit=16 nins=5 ops=['neg', 'cmp', 'neg', 'add', 'mul']
; fp16_audit: tier=fp32_only safe=16/125 (12.8%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[4]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c16, -0.001, 0, 1, 3.1
def c17, 4, 0.01, 0.1, 0.5
def c18, 0, 0.5, -1, 1
def c19, 0.111111, 10, 0, 0
dcl_color v0
dcl_color1 v1
dcl_texcoord v2
dcl_texcoord1 v3.xyz
dcl_texcoord2 v4
dcl_texcoord4 v5
dcl_texcoord5 v6
dcl_texcoord6 v7.x
dcl_2d s0
dcl_2d s1
dcl_3d s2
dcl_cube s3
dcl_2d s4
mov r0, c18
mad r1, c12.w, r0.zxwx, r0.xwxw
mul r2.xy, c17.w, v4
rcp r2.z, v4.w
mad r3.w, r2.x, r2.z, c17.w
mad r3.z, r2.y, -r2.z, -c17.w
add r1.xy, r1, r3.wzzw
texld r4, r1, s4
mul r3.xy, r2, r2.z
mad r2.xy, r2, r2.z, c17.w
mad r1.x, v4.z, r2.z, -c13.x
add r5, r3.xzxz, c18.xyyx
mad r3, r3.xyxy, c18.wzwz, c18.xy
add r1.yz, r1.xzw, r5.xzw
add r5.xy, r5, r5
texld r6, r1.yzzw, s4
mov r4.y, r6.x
nrm r6.xyz, v6
dp3_sat r1.y, c7, r6
max r2.z, c17.z, r1.y
add r1.y, -r2.z, c16.z
add r1.z, r2.z, -c17.z
mad r1.x, c13.y, -r1.y, r1.x
mad r0, c12.w, r0.xwxz, r0.yxyx
add r0, r3.xyxy, r0
texld r7, r0, s4
mov r4.z, r7.x
texld r0, r0.zwzw, s4
mov r4.w, r0.x
add r0, r4, -r1.x
cmp r0, r0, c16.z, c16.y
dp4 r0.x, r0, r0
add r2.w, -r2.y, c16.z
texld r2, r2.xwzw, s4
add r0.y, -r1.x, r2.x
cmp r0.y, r0.y, c16.z, c16.y
add r0.x, r0.x, r0.y
add r0.yz, r3.xzw, c5.x
texld r2, r0.yzzw, s4
mov r0.yz, r3.xzw
add r1.yw, r3.xzzw, -c5.x
texld r3, r0.yzzw, s4
mov r2.yz, r3.x
texld r3, r1.ywzw, s4
mov r2.w, r3.x
add r2, -r1.x, r2
cmp r2, r2, c16.z, c16.y
dp4 r0.y, r2, r2
add r0.x, r0.x, r0.y
mul r0.x, r0.x, c19.x
mul r0.yz, r5.xxyw, r5.xxyw
mad_sat r0.yz, r0, -r0, c16.z
mad r0.x, r0.y, r0.z, -r0.x
add r0.x, -r0.x, c16.z
mul_sat r0.y, r1.z, c19.y
mad r0.x, r0.y, r0.x, -c14.x
add_sat r0.x, r0.x, c16.z
add_sat r0.x, r0.x, c17.w
mov r1.xyz, v0
lrp r0.yzw, c11.x, r1.xxyz, v1.w
mov r1.xzw, v2
mov r1.y, v7.x
texldb r1, r1, s1
mul r2.xyz, r0.yzw, r1
min r0.y, c4.x, r1.w
texldb r3, v2, s0
mul_sat r0.z, r3.w, c17.x
mul r2.w, r1.w, r0.z
mad r1, v0, r3, -v0
mad r1, c11.w, r1, v0
lrp r4, r0.y, r2, r1
mul r0.xyz, r0.x, r4
mov oC0.w, r4.w
mul r0.xyz, r0, v2.z
max r0.w, r3.w, c16.y
min r1.x, c11.w, r3.w
min r1.yz, c11, r0.w
add r1.yz, -r1, c16.z
add r0.w, -r1.x, c16.z
mul r1.xy, r1.zyzw, r0.w
add r0.w, c16.x, v5.w
cmp r0.w, r0.w, c16.y, c16.z
add r0.w, r0.w, c3.x
mul r2.xyz, c16.w, v3
texld r2, r2, s2
texld r3, v3, s2
add r2.xyz, r2, r3
add r2.xyz, r2, -c16.z
mad r2.xyz, r2, v5.w, r6
nrm r3.xyz, r2
cmp r2.xyz, -r0.w, r3, r6
nrm r3.xyz, v5
dp3 r0.w, -r3, r2
add r0.w, r0.w, r0.w
mad r2.xyz, r2, -r0.w, -r3
dp3_sat r0.w, r2, c7
pow r1.z, r0.w, c15.y
mul r0.w, r1.y, r1.z
mov r2.xyz, c10
mad r1.yzw, r2.xxyz, r1.z, c9.xxyz
mul r1.yzw, r1, c8.xxyz
mul r1.yzw, r0.w, r1
mad r0.xyz, r1.yzw, v2.z, r0
dp3 r0.w, -r3, r6
add r0.w, r0.w, r0.w
mad r1.yzw, r6.xxyz, -r0.w, -r3.xxyz
dp3 r2.x, r1.yzw, c0
dp3 r2.y, r1.yzw, c1
dp3 r2.z, r1.yzw, c2
texld r2, r2, s3
add r1.yzw, -r2.xxyz, c6.x
max r3.xyz, c17.y, r1.yzw
rcp r1.y, r3.x
rcp r1.z, r3.y
rcp r1.w, r3.z
mul r1.yzw, r2.xxyz, r1
mul r1.yzw, r1, v1.xxyz
mul r1.xyz, r1.x, r1.yzw
mul r1.xyz, r1, v6.w
mad r0.xyz, r1, v2.z, r0
add r1.xyz, r0, c6.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
