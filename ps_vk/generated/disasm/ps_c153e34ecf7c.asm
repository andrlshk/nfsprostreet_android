; PS_c153e34ecf7c  sha1_dxvk=c153e34ecf7c47867b15fd3d21d41172cd3bbaf1  bytes=3504  instrs=113
; used_by: IDI_CARVINYL_FX.MatrixPalette.p0, IDI_CARVINYL_FX.NoMatrixPalette.p0
; ctab_consts: 11  max_c=c18  samplers=[(1, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (3, 'ENVIROMAP_SAMPLER'), (4, 'SHADOWMAP_SAMPLER'), (2, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=2 nlit=12 nins=4 ops=['neg', 'cmp', 'neg', 'add']
; fp16_audit: tier=fp32_only safe=16/113 (14.2%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[4]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c15, -0.001, 0, 1, 3.1
def c16, 4, 0.01, 0.1, 0.5
def c17, 0.2, 10, 0, 0
def c18, 0, 0.5, -1, 1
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
mad r1, c11.w, r0.zxwx, r0.xwxw
mul r2.xy, c16.w, v4
rcp r2.z, v4.w
mad r3.w, r2.x, r2.z, c16.w
mad r3.z, r2.y, -r2.z, -c16.w
add r1.xy, r1, r3.wzzw
texld r4, r1, s4
mul r3.xy, r2, r2.z
mad r2.xy, r2, r2.z, c16.w
mad r1.x, v4.z, r2.z, -c12.x
add r5, r3.xzxz, c18.xyyx
mad r3.xy, r3, c18.wzzw, c18
add r1.yz, r1.xzw, r5.xzw
add r3.zw, r5.xyxy, r5.xyxy
texld r5, r1.yzzw, s4
mov r4.y, r5.x
mad r0, c11.w, r0.xwxz, r0.yxyx
add r0, r3.xyxy, r0
texld r5, r0, s4
mov r4.z, r5.x
texld r0, r0.zwzw, s4
mov r4.w, r0.x
nrm r0.xyz, v6
dp3_sat r0.w, c6, r0
max r1.y, c16.z, r0.w
add r0.w, -r1.y, c15.z
add r1.y, r1.y, -c16.z
mad r0.w, c12.y, -r0.w, r1.x
add r4, r4, -r0.w
cmp r4, r4, c15.z, c15.y
dp4 r1.x, r4, r4
add r2.w, -r2.y, c15.z
texld r2, r2.xwzw, s4
add r0.w, -r0.w, r2.x
cmp r0.w, r0.w, c15.z, c15.y
add r0.w, r1.x, r0.w
mul r0.w, r0.w, c17.x
mul r1.xz, r3.zyw, r3.zyw
mad_sat r1.xz, r1, -r1, c15.z
mad r0.w, r1.x, r1.z, -r0.w
add r0.w, -r0.w, c15.z
mul_sat r1.x, r1.y, c17.y
mad r0.w, r1.x, r0.w, -c13.x
add_sat r0.w, r0.w, c15.z
add_sat r0.w, r0.w, c16.w
mov r1.xyz, v0
lrp r2.xyz, c10.x, r1, v1.w
mov r1.xzw, v2
mov r1.y, v7.x
texldb r1, r1, s1
mul r2.xyz, r2, r1
min r3.x, c4.x, r1.w
texldb r4, v2, s0
mul_sat r1.x, r4.w, c16.x
mul r2.w, r1.w, r1.x
mad r1, v0, r4, -v0
mad r1, c10.w, r1, v0
lrp r5, r3.x, r2, r1
mul r1.xyz, r0.w, r5
mov oC0.w, r5.w
mul r1.xyz, r1, v2.z
max r0.w, r4.w, c15.y
min r1.w, c10.w, r4.w
min r2.xy, c10.yzzw, r0.w
add r2.xy, -r2, c15.z
add r0.w, -r1.w, c15.z
mul r2.xy, r2.yxzw, r0.w
add r0.w, c15.x, v5.w
cmp r0.w, r0.w, c15.y, c15.z
add r0.w, r0.w, c3.x
mul r3.xyz, c15.w, v3
texld r3, r3, s2
texld r4, v3, s2
add r3.xyz, r3, r4
add r3.xyz, r3, -c15.z
mad r3.xyz, r3, v5.w, r0
nrm r4.xyz, r3
cmp r3.xyz, -r0.w, r4, r0
nrm r4.xyz, v5
dp3 r0.w, -r4, r3
add r0.w, r0.w, r0.w
mad r3.xyz, r3, -r0.w, -r4
dp3_sat r0.w, r3, c6
pow r1.w, r0.w, c14.y
mul r0.w, r2.y, r1.w
mov r3.xyz, c9
mad r2.yzw, r3.xxyz, r1.w, c8.xxyz
mul r2.yzw, r2, c7.xxyz
mul r2.yzw, r0.w, r2
mad r1.xyz, r2.yzw, v2.z, r1
dp3 r0.w, -r4, r0
add r0.w, r0.w, r0.w
mad r0.xyz, r0, -r0.w, -r4
dp3 r2.y, r0, c0
dp3 r2.z, r0, c1
dp3 r2.w, r0, c2
texld r0, r2.yzw, s3
add r2.yzw, -r0.xxyz, c5.x
max r3.xyz, c16.y, r2.yzw
rcp r2.y, r3.x
rcp r2.z, r3.y
rcp r2.w, r3.z
mul r0.xyz, r0, r2.yzw
mul r0.xyz, r0, v1
mul r0.xyz, r2.x, r0
mul r0.xyz, r0, v6.w
mad r0.xyz, r0, v2.z, r1
add r1.xyz, r0, c5.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
