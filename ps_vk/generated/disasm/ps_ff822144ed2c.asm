; PS_ff822144ed2c  sha1_dxvk=ff822144ed2c7e210d75f4742363d0bd12e78794  bytes=2756  instrs=83
; used_by: IDI_CAR_FX.MatrixPalette.p0, IDI_CAR_FX.NoMatrixPalette.p0
; ctab_consts: 10  max_c=c15  samplers=[(0, 'DIFFUSE_SAMPLER'), (2, 'ENVIROMAP_SAMPLER'), (3, 'SHADOWMAP_SAMPLER'), (1, 'VOLUMEMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=2 ops=['neg', 'cmp']
; fp16_audit: tier=fp32_only safe=11/83 (13.3%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c13, -0.001, 0, 1, 3.1
def c14, 0.333, 0.01, 0.1, 0.5
def c15, 0, 0.5, 10, 0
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
mul r0.xy, c14.w, v4
rcp r0.z, v4.w
mul r1.x, r0.x, r0.z
mad r1.y, r0.y, -r0.z, -c14.w
mad r0.xy, r0, r0.z, c14.w
mad r0.z, v4.z, r0.z, -c9.x
add r1.xy, r1, c15
add r1.xy, r1, r1
mul r1.xy, r1, r1
mad_sat r1.xy, r1, -r1, c13.z
add r0.w, -r0.y, c13.z
texld r2, r0.xwzw, s3
nrm r3.xyz, v6
dp3_sat r0.x, c4, r3
max r1.z, c14.z, r0.x
add r0.x, -r1.z, c13.z
add r0.y, r1.z, -c14.z
mad r0.x, c9.y, -r0.x, r0.z
add r0.x, r2.x, -r0.x
cmp r0.x, r0.x, c13.z, c13.y
mad r0.x, r1.x, r1.y, -r0.x
add r0.x, -r0.x, c13.z
mul_sat r0.y, r0.y, c15.z
mad r0.x, r0.y, r0.x, -c10.x
add_sat r0.x, r0.x, c13.z
add_sat r0.y, r0.x, c14.w
dp3 r0.z, v0, c14.x
texldb r1, v2, s0
add r0.w, -r1.w, c13.z
mul r0.w, r0.w, c8.x
lrp r2.xyz, r0.w, v0, r0.z
mul r1.xyz, r1, r2
mul r0.yzw, r0.y, r1.xxyz
mul r0.yzw, r0, v2.z
add r1.x, c13.x, v5.w
cmp r1.x, r1.x, c13.y, c13.z
add r1.x, r1.x, c12.x
mul r2.xyz, c13.w, v3
texld r2, r2, s1
texld r4, v3, s1
add r2.xyz, r2, r4
add r2.xyz, r2, -c13.z
mad r2.xyz, r2, v5.w, r3
nrm r4.xyz, r2
cmp r1.xyz, -r1.x, r4, r3
nrm r2.xyz, v5
dp3 r2.w, -r2, r1
add r2.w, r2.w, r2.w
mad r1.xyz, r1, -r2.w, -r2
dp3_sat r1.x, r1, c4
pow r2.w, r1.x, c11.y
mov r1.xyz, c7
mad r1.xyz, r1, r2.w, c6
mul r1.xyz, r1, c5
min r4.xy, c8.yzzw, r1.w
mov oC0.w, r1.w
add r4.xy, -r4, c13.z
mul r1.w, r2.w, r4.x
mul r1.xyz, r1, r1.w
mul r1.xyz, r1, v2.z
mad r0.xyz, r1, r0.x, r0.yzw
dp3 r0.w, -r2, r3
add r0.w, r0.w, r0.w
mad r1.xyz, r3, -r0.w, -r2
dp3 r2.x, r1, c0
dp3 r2.y, r1, c1
dp3 r2.z, r1, c2
texld r1, r2, s2
add r2.xyz, -r1, c3.x
max r3.xyz, c14.y, r2
rcp r2.x, r3.x
rcp r2.y, r3.y
rcp r2.z, r3.z
mul r1.xyz, r1, r2
mul r1.xyz, r1, v1
mul r1.xyz, r4.y, r1
mul r1.xyz, r1, v6.w
mad r0.xyz, r1, v2.z, r0
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
