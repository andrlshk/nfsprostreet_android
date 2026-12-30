; PS_d10600edc5d7  sha1_dxvk=d10600edc5d71a66652c7a47728ca56389cdbf4f  bytes=2048  instrs=68
; used_by: IDI_ROAD_FX.world.p0
; ctab_consts: 8  max_c=c13  samplers=[(0, 'ROADBASE_SAMPLER'), (2, 'ROADDAMAGE_SAMPLER'), (1, 'ROADELEMENTS_SAMPLER'), (3, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=28/68 (41.2%) pp_dst=0 reasons=['shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c8, 1, 0, -1, -3
def c9, 1, 0, -4, 0.1
def c10, 0.5, 0.7, 0.8, 0.2
def c11, 0.3, 0.59, 0.11, 0.833333
def c12, 1.5, -0.96, 1, 0.05
def c13, 0.833333, 1, 0.3, 0.7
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
mad r0, v1.xyx, c8.xxy, c8.yyyz
texldb r0, r0, s0
mul oC0.w, r0.w, v0.y
mul r1.xyz, r0, c10.y
mad r2, v1.zwxz, c8.xxy, c8.yyyw
texldb r2, r2, s1
mad r0.xyz, r0, -c10.y, r2
mad r0.xyz, r2.w, r0, r1
add r1.xyz, -r0, c8.x
mad r2, v2.xyx, c9.xxy, c9.yyyz
texldb r2, r2, s2
add r3.xyz, -r2, c8.x
add r3.xyz, r3, r3
mad r1.xyz, r3, -r1, c8.x
mul r3.xyz, r0, r2
add r3.xyz, r3, r3
dp3 r1.w, r2, c11
add r1.w, r1.w, -c10.x
cmp r1.xyz, r1.w, r1, r3
lrp r3.xyz, r2.w, r1, r0
mul r0.xyz, r3, v0.x
mov_sat r1.x, v3.w
max r2.x, c9.w, r1.x
add r1.x, -r2.x, c8.x
rcp r1.y, v5.w
mad r1.z, v5.z, r1.y, -c7.x
mad r1.x, c7.y, -r1.x, r1.z
mul r1.zw, c10.x, v5.xyxy
mad r1.yz, r1.xzw, r1.y, c10.x
add r1.w, -r1.z, c8.x
texld r2, r1.ywzw, s3
add r1.x, -r1.x, r2.x
cmp r1.x, r1.x, c8.x, c8.y
add r1.x, r1.x, v2.z
mad r1.y, r1.x, c10.z, c10.w
mul r0.w, r0.w, r1.x
add r1.x, c10.w, v3.w
mul r1.z, r1.x, c11.w
mad_sat r1.x, r1.x, c13.x, c13.y
max r2.x, r1.z, c8.y
mul r1.y, r1.y, r2.x
mad r1.x, r1.x, c13.z, c13.w
mul r1.xzw, r1.x, c4.xyyz
mad r2.xyz, c3, r1.y, r1.xzw
mad r1.xyz, r1.xzw, c12.x, r2
dp3 r1.w, v4, v4
rsq r1.w, r1.w
mad r2.xyz, v4, r1.w, c1
nrm r3.xyz, r2
dp3_sat r1.w, r3, v3
pow r2.x, r1.w, c6.y
mad r2.x, r2.x, c12.y, c12.z
rcp r2.x, r2.x
mul r2.x, r2.x, c12.w
mul r2.x, r2.x, r2.x
mul r1.w, r1.w, r2.x
mul r2.xyz, r1.w, c5
mul r2.xyz, r2, c5.w
mul r2.xyz, r0.w, r2
mad r0.xyz, r0, r1, r2
add r0.w, c8.x, -v0.z
mul r1.xyz, r0.w, c2
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
