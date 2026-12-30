; PS_9621f6942a3d  sha1_dxvk=9621f6942a3d05cdc0072142c82286023fb59554  bytes=2500  instrs=93
; used_by: IDI_ROAD_FX.world.p0
; ctab_consts: 9  max_c=c15  samplers=[(0, 'ROADBASE_SAMPLER'), (2, 'ROADDAMAGE_SAMPLER'), (1, 'ROADELEMENTS_SAMPLER'), (3, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=29/93 (31.2%) pp_dst=0 reasons=['shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c9, 1, 0, -1, -3
def c10, 1, 0, -4, 0.1
def c11, 0.2, 10, 0.7, 0.8
def c12, 0.3, 0.59, 0.11, 0.833333
def c13, 1.5, -0.96, 1, 0.05
def c14, 0.5, 0, 1, -1
def c15, 0.833333, 1, 0.3, 0.7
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
mad r0, v1.xyx, c9.xxy, c9.yyyz
texldb r0, r0, s0
mul oC0.w, r0.w, v0.y
mul r1.xyz, r0, c11.z
mad r2, v1.zwxz, c9.xxy, c9.yyyw
texldb r2, r2, s1
mad r0.xyz, r0, -c11.z, r2
mad r0.xyz, r2.w, r0, r1
add r1.xyz, -r0, c9.x
mad r2, v2.xyx, c10.xxy, c10.yyyz
texldb r2, r2, s2
add r3.xyz, -r2, c9.x
add r3.xyz, r3, r3
mad r1.xyz, r3, -r1, c9.x
mul r3.xyz, r0, r2
add r3.xyz, r3, r3
dp3 r1.w, r2, c12
add r1.w, r1.w, -c14.x
cmp r1.xyz, r1.w, r1, r3
lrp r3.xyz, r2.w, r1, r0
mul r0.xyz, r3, v0.x
mov r1, c14
mad r1, c7.w, r1.yzyw, r1.xyxy
mul r2.xy, c14.x, v5
rcp r2.z, v5.w
mul r3.x, r2.x, r2.z
mad r3.y, r2.y, -r2.z, c14.x
mad r4.xy, r2, r2.z, c14.x
mad r2.x, v5.z, r2.z, -c8.x
add r1, r1, r3.xyxy
texld r3, r1, s3
mov r3.z, r3.x
texld r1, r1.zwzw, s3
mov r3.w, r1.x
mov_sat r1.x, v3.w
max r2.y, c10.w, r1.x
add r1.x, -r2.y, c9.x
add r1.y, r2.y, -c10.w
mad r1.x, c8.y, -r1.x, r2.x
mov r4.w, -r4.y
mov r2.xyz, c9
mad r2, c7.w, r2.zyxy, r2.yxyx
add r1.zw, r4.xyxw, r2.xyxy
add r2.xy, r4.xwzw, r2.zwzw
texld r5, r1.zwzw, s3
mov r3.x, r5.x
texld r2, r2, s3
mov r3.y, r2.x
add r2, r3, -r1.x
cmp r2, r2, c9.x, c9.y
dp4 r1.z, r2, r2
add r4.z, -r4.y, c9.x
texld r2, r4.xzzw, s3
add r1.x, -r1.x, r2.x
cmp r1.x, r1.x, c9.x, c9.y
add r1.x, r1.z, r1.x
mad r1.x, r1.x, c11.x, v2.z
mul_sat r1.y, r1.y, c11.y
mul_sat r1.x, r1.x, r1.y
mad r1.y, r1.x, c11.w, c11.x
mul r0.w, r0.w, r1.x
add r1.x, c11.x, v3.w
mul r1.z, r1.x, c12.w
mad_sat r1.x, r1.x, c15.x, c15.y
max r2.x, r1.z, c9.y
mul r1.y, r1.y, r2.x
mad r1.x, r1.x, c15.z, c15.w
mul r1.xzw, r1.x, c4.xyyz
mad r2.xyz, c3, r1.y, r1.xzw
mad r1.xyz, r1.xzw, c13.x, r2
dp3 r1.w, v4, v4
rsq r1.w, r1.w
mad r2.xyz, v4, r1.w, c1
nrm r3.xyz, r2
dp3_sat r1.w, r3, v3
pow r2.x, r1.w, c6.y
mad r2.x, r2.x, c13.y, c13.z
rcp r2.x, r2.x
mul r2.x, r2.x, c13.w
mul r2.x, r2.x, r2.x
mul r1.w, r1.w, r2.x
mul r2.xyz, r1.w, c5
mul r2.xyz, r2, c5.w
mul r2.xyz, r0.w, r2
mad r0.xyz, r0, r1, r2
add r0.w, c9.x, -v0.z
mul r1.xyz, r0.w, c2
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
