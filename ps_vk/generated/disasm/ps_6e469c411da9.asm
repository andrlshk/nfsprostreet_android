; PS_6e469c411da9  sha1_dxvk=6e469c411da954c542e708899278d4a704b62c61  bytes=3052  instrs=106
; used_by: IDI_ROAD_FX.world.p0
; ctab_consts: 9  max_c=c16  samplers=[(0, 'ROADBASE_SAMPLER'), (2, 'ROADDAMAGE_SAMPLER'), (1, 'ROADELEMENTS_SAMPLER'), (3, 'SHADOWMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=1 ops=['mul']
; fp16_audit: tier=fp32_only safe=32/106 (30.2%) pp_dst=0 reasons=['shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c10, 1, 0, -1, -3
def c11, 1, 0, -4, 0.1
def c12, 0.111111, 10, 0.7, 0.2
def c13, 0.3, 0.59, 0.11, 0.7
def c14, 0.8, 0.2, 0.833333, 1
def c15, 1.5, -0.96, 1, 0.05
def c16, 0.5, 0, 1, -1
dcl_color v0.xyz
dcl_texcoord v1
dcl_texcoord1 v2.xyz
dcl_texcoord2 v3
dcl_texcoord3 v4.xyz
dcl_texcoord4 v5
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
mad r0, v1.xyx, c10.xxy, c10.yyyz
texldb r0, r0, s0
mul oC0.w, r0.w, v0.y
mul r1.xyz, r0, c12.z
mad r2, v1.zwxz, c10.xxy, c10.yyyw
texldb r2, r2, s1
mad r0.xyz, r0, -c12.z, r2
mad r0.xyz, r2.w, r0, r1
add r1.xyz, -r0, c10.x
mad r2, v2.xyx, c11.xxy, c11.yyyz
texldb r2, r2, s2
add r3.xyz, -r2, c10.x
add r3.xyz, r3, r3
mad r1.xyz, r3, -r1, c10.x
mul r3.xyz, r0, r2
add r3.xyz, r3, r3
dp3 r1.w, r2, c13
add r1.w, r1.w, -c16.x
cmp r1.xyz, r1.w, r1, r3
lrp r3.xyz, r2.w, r1, r0
mul r0.xyz, r3, v0.x
mov_sat r1.x, v3.w
max r2.x, c11.w, r1.x
add r1.x, -r2.x, c10.x
add r1.y, r2.x, -c11.w
rcp r1.z, v5.w
mad r1.w, v5.z, r1.z, -c8.x
mad r1.x, c8.y, -r1.x, r1.w
mov r2, c16
mad r2, c7.w, r2.yzyw, r2.xyxy
mul r3.xy, c16.x, v5
mul r4.x, r1.z, r3.x
mad r4.y, r3.y, -r1.z, c16.x
add r2, r2, r4.xyxy
add r3.zw, r4.xyxy, c16.xyxy
texld r5, r2, s3
mov r5.z, r5.x
texld r2, r2.zwzw, s3
mov r5.w, r2.x
mov r2.xyz, c10
mad r2, c7.w, r2.zyxy, r2.yxyx
mad r6.xy, r3, r1.z, c16.x
mad r4.z, r3.x, r1.z, c16.x
mov r6.w, -r6.y
add r1.zw, r2.xyxy, r6.xyxw
add r2.xy, r2.zwzw, r6.xwzw
texld r7, r1.zwzw, s3
mov r5.x, r7.x
texld r2, r2, s3
mov r5.y, r2.x
add r2, -r1.x, r5
cmp r2, r2, c10.x, c10.y
dp4 r1.z, r2, r2
add r6.z, -r6.y, c10.x
texld r2, r6.xzzw, s3
add r1.w, -r1.x, r2.x
cmp r1.w, r1.w, c10.x, c10.y
add r1.z, r1.z, r1.w
add r2.xy, r4.zyzw, c9.x
texld r2, r2, s3
add r3.xy, r3.zwzw, -c9.x
texld r4, r3.zwzw, s3
mov r2.yz, r4.x
texld r3, r3, s3
mov r2.w, r3.x
add r2, -r1.x, r2
cmp r2, r2, c10.x, c10.y
dp4 r1.x, r2, r2
add r1.x, r1.z, r1.x
mad r1.x, r1.x, c12.x, v2.z
mul_sat r1.y, r1.y, c12.y
mul_sat r1.x, r1.x, r1.y
mad r1.y, r1.x, c14.x, c14.y
mul r0.w, r0.w, r1.x
add r1.x, c12.w, v3.w
mul r1.z, r1.x, c14.z
mad_sat r1.x, r1.x, c14.z, c14.w
max r2.x, r1.z, c10.y
mul r1.y, r1.y, r2.x
mad r1.x, r1.x, c13.x, c13.w
mul r1.xzw, r1.x, c4.xyyz
mad r2.xyz, c3, r1.y, r1.xzw
mad r1.xyz, r1.xzw, c15.x, r2
dp3 r1.w, v4, v4
rsq r1.w, r1.w
mad r2.xyz, v4, r1.w, c1
nrm r3.xyz, r2
dp3_sat r1.w, r3, v3
pow r2.x, r1.w, c6.y
mad r2.x, r2.x, c15.y, c15.z
rcp r2.x, r2.x
mul r2.x, r2.x, c15.w
mul r2.x, r2.x, r2.x
mul r1.w, r1.w, r2.x
mul r2.xyz, r1.w, c5
mul r2.xyz, r2, c5.w
mul r2.xyz, r0.w, r2
mad r0.xyz, r0, r1, r2
add r0.w, c10.x, -v0.z
mul r1.xyz, r0.w, c2
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
