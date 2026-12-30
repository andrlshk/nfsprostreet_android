; PS_5b9ffd32ccb4  sha1_dxvk=5b9ffd32ccb412d91c35c0fc8d933db8821a0fff  bytes=2968  instrs=106
; used_by: IDI_TERRAIN_FX.terrain.p0
; ctab_consts: 8  max_c=c13  samplers=[(3, 'NORMALMAP2_SAMPLER'), (2, 'NORMALMAP_SAMPLER'), (4, 'SHADOWMAP_SAMPLER'), (0, 'TERRAINONE_SAMPLER'), (1, 'TERRAINTWO_SAMPLER')]
; preshader: nin=1 nlit=8 nins=1 ops=['mul']
; fp16_audit: tier=fp32_only safe=17/106 (16.0%) pp_dst=0 reasons=['shadow_R32F_samplers:[4]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c9, 1, 0, 14, -0.5
def c10, 7, 0.1, 0.111111, -0.1
def c11, 10, 0.2, 0.833333, 1
def c12, 0.3, 0.7, 1.5, 0
def c13, -1, 0, 1, 0.5
dcl_color v0
dcl_texcoord v1
dcl_texcoord1 v2
dcl_texcoord2 v3
dcl_texcoord3 v4
dcl_texcoord4 v5
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dcl_2d s4
mov_sat r0.x, v2.z
max r1.x, c10.y, r0.x
add r0.x, -r1.x, c9.x
add r0.y, r1.x, c10.w
rcp r0.z, v5.w
mad r0.w, v5.z, r0.z, -c7.x
mad r0.x, c7.y, -r0.x, r0.w
mov r1, c13
mad r2, c6.w, r1.yzyx, r1.wywy
mul r3.xy, -c9.w, v5
mul r4.x, r0.z, r3.x
mad r4.y, r3.y, -r0.z, -c9.w
add r2, r2, r4.xyxy
add r3.zw, r4.xyxy, |c9.xywy|
texld r5, r2, s4
mov r5.z, r5.x
texld r2, r2.zwzw, s4
mov r5.w, r2.x
mad r1, c6.w, r1.xyzy, r1.yzyz
mad r2.xy, r3, r0.z, -c9.w
mad r4.z, r3.x, r0.z, -c9.w
mov r2.w, -r2.y
add r0.zw, r1.xyxy, r2.xyxw
add r1.xy, r1.zwzw, r2.xwzw
texld r6, r0.zwzw, s4
mov r5.x, r6.x
texld r1, r1, s4
mov r5.y, r1.x
add r1, -r0.x, r5
cmp r1, r1, c9.x, c9.y
dp4 r0.z, r1, r1
add r2.z, -r2.y, c9.x
texld r1, r2.xzzw, s4
add r0.w, -r0.x, r1.x
cmp r0.w, r0.w, c9.x, c9.y
add r0.z, r0.z, r0.w
add r1.xy, r4.zyzw, c8.x
texld r1, r1, s4
add r2.xy, r3.zwzw, -c8.x
texld r3, r3.zwzw, s4
mov r1.yz, r3.x
texld r2, r2, s4
mov r1.w, r2.x
add r1, -r0.x, r1
cmp r1, r1, c9.x, c9.y
dp4 r0.x, r1, r1
add r0.x, r0.z, r0.x
mad r0.x, r0.x, c10.z, v3.w
mul_sat r0.y, r0.y, c11.x
mul_sat r0.x, r0.x, r0.y
dp4 r0.y, v4, v4
rsq r0.y, r0.y
mul r0.yzw, r0.y, v4.xxyz
mul r1.xyz, r0.zwyw, v3.zxyw
mad r1.xyz, v3.yzxw, r0.wyzw, -r1
mul r1.xyz, r1, v4.w
pow r1.w, |v3.z|, c9.z
add r1.w, -r1.w, c9.x
mov r2.xy, v2
mul r3.xyz, c9.xxyw, v1.zwxw
mov r3.w, c2.x
mov r2.zw, r3
texldb r3, r3, s1
texldb r4, r2, s2
texldb r2, r2, s3
dp3 r2.z, r2, r2
rsq r2.z, r2.z
mad r4.xy, r2, -r2.z, r4
mul r2.xy, r2, r2.z
mad r2.xy, r1.w, r4, r2
add r2.xy, r2, c9.w
add r2.xy, r2, r2
mul r1.xyz, r1, r2.y
mad r0.yzw, r2.x, r0, r1.xxyz
dp2add r1.x, r2, -r2, c9.x
rsq r1.x, r1.x
rcp r1.x, r1.x
mad r0.yzw, r1.x, v3.xxyz, r0
nrm r1.xyz, r0.yzw
dp3 r0.y, r1, c1
pow r0.z, |r1.z|, c10.x
add r0.y, r0.y, c11.y
mul r0.w, r0.y, c11.z
mad_sat r0.y, r0.y, c11.z, c11.w
max r1.x, r0.w, c9.y
mul r0.x, r0.x, r1.x
mad r0.y, r0.y, c12.x, c12.y
mul r1.xyz, r0.y, c5
mad r0.xyw, c4.xyz, r0.x, r1.xyz
mad r0.xyw, r1.xyz, c12.z, r0
mul r1.xyz, c9.xxyw, v1.xyxw
mov r1.w, c2.x
texldb r1, r1, s0
lrp r2.xyz, r0.z, r1, r3
add r1.xyz, r2, v0
mul r1.xyz, r1, v0.w
mul r0.xyz, r0.xyw, r1
add r0.w, c9.x, -v2.w
mul r1.xyz, r0.w, c3
mad r0.xyz, r0, v2.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c9.x
