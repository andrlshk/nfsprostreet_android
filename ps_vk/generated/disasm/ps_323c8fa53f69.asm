; PS_323c8fa53f69  sha1_dxvk=323c8fa53f698e10ea3c0e1e0cf98693015ba14c  bytes=3120  instrs=93
; used_by: IDI_CARVINYL_FX.MatrixPalette.p0, IDI_CARVINYL_FX.NoMatrixPalette.p0
; ctab_consts: 10  max_c=c16  samplers=[(1, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (3, 'ENVIROMAP_SAMPLER'), (4, 'SHADOWMAP_SAMPLER'), (2, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=2 nlit=12 nins=4 ops=['neg', 'cmp', 'neg', 'add']
; fp16_audit: tier=fp32_only safe=19/93 (20.4%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[4]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c14, -0.001, 0, 1, 3.1
def c15, 4, 0.01, 0.1, 0.5
def c16, 0, 0.5, 10, 0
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
mul r0.xy, c15.w, v4
rcp r0.z, v4.w
mul r1.x, r0.x, r0.z
mad r1.y, r0.y, -r0.z, -c15.w
mad r0.xy, r0, r0.z, c15.w
mad r0.z, v4.z, r0.z, -c11.x
add r1.xy, r1, c16
add r1.xy, r1, r1
mul r1.xy, r1, r1
mad_sat r1.xy, r1, -r1, c14.z
add r0.w, -r0.y, c14.z
texld r2, r0.xwzw, s4
nrm r3.xyz, v6
dp3_sat r0.x, c6, r3
max r1.z, c15.z, r0.x
add r0.x, -r1.z, c14.z
add r0.y, r1.z, -c15.z
mad r0.x, c11.y, -r0.x, r0.z
add r0.x, r2.x, -r0.x
cmp r0.x, r0.x, c14.z, c14.y
mad r0.x, r1.x, r1.y, -r0.x
add r0.x, -r0.x, c14.z
mul_sat r0.y, r0.y, c16.z
mad r0.x, r0.y, r0.x, -c12.x
add_sat r0.x, r0.x, c14.z
add_sat r0.x, r0.x, c15.w
mov r1.xyz, v0
lrp r0.yzw, c10.x, r1.xxyz, v1.w
mov r1.xzw, v2
mov r1.y, v7.x
texldb r1, r1, s1
mul r2.xyz, r0.yzw, r1
min r0.y, c4.x, r1.w
texldb r4, v2, s0
mul_sat r0.z, r4.w, c15.x
mul r2.w, r1.w, r0.z
mad r1, v0, r4, -v0
mad r1, c10.w, r1, v0
lrp r5, r0.y, r2, r1
mul r0.xyz, r0.x, r5
mov oC0.w, r5.w
mul r0.xyz, r0, v2.z
max r0.w, r4.w, c14.y
min r1.x, c10.w, r4.w
min r1.yz, c10, r0.w
add r1.yz, -r1, c14.z
add r0.w, -r1.x, c14.z
mul r1.xy, r1.zyzw, r0.w
add r0.w, c14.x, v5.w
cmp r0.w, r0.w, c14.y, c14.z
add r0.w, r0.w, c3.x
mul r2.xyz, c14.w, v3
texld r2, r2, s2
texld r4, v3, s2
add r2.xyz, r2, r4
add r2.xyz, r2, -c14.z
mad r2.xyz, r2, v5.w, r3
nrm r4.xyz, r2
cmp r2.xyz, -r0.w, r4, r3
nrm r4.xyz, v5
dp3 r0.w, -r4, r2
add r0.w, r0.w, r0.w
mad r2.xyz, r2, -r0.w, -r4
dp3_sat r0.w, r2, c6
pow r1.z, r0.w, c13.y
mul r0.w, r1.y, r1.z
mov r2.xyz, c9
mad r1.yzw, r2.xxyz, r1.z, c8.xxyz
mul r1.yzw, r1, c7.xxyz
mul r1.yzw, r0.w, r1
mad r0.xyz, r1.yzw, v2.z, r0
dp3 r0.w, -r4, r3
add r0.w, r0.w, r0.w
mad r1.yzw, r3.xxyz, -r0.w, -r4.xxyz
dp3 r2.x, r1.yzw, c0
dp3 r2.y, r1.yzw, c1
dp3 r2.z, r1.yzw, c2
texld r2, r2, s3
add r1.yzw, -r2.xxyz, c5.x
max r3.xyz, c15.y, r1.yzw
rcp r1.y, r3.x
rcp r1.z, r3.y
rcp r1.w, r3.z
mul r1.yzw, r2.xxyz, r1
mul r1.yzw, r1, v1.xxyz
mul r1.xyz, r1.x, r1.yzw
mul r1.xyz, r1, v6.w
mad r0.xyz, r1, v2.z, r0
add r1.xyz, r0, c5.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
