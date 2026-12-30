; PS_a890eda73e63  sha1_dxvk=a890eda73e63c4232aad4d4c4b795f495cd3fc27  bytes=1624  instrs=55
; used_by: IDI_TERRAIN_FX.lowlod.p0
; ctab_consts: 6  max_c=c8  samplers=[(3, 'NORMALMAP2_SAMPLER'), (2, 'NORMALMAP_SAMPLER'), (0, 'TERRAINONE_SAMPLER'), (1, 'TERRAINTWO_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=14/55 (25.5%) pp_dst=0 reasons=['transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c6, 1, 0, 14, -0.5
def c7, 7, 0.2, 0.833333, 1
def c8, 0.3, 0.7, 1.5, 0
dcl_color v0
dcl_texcoord v1
dcl_texcoord1 v2.xyw
dcl_texcoord2 v3.xyz
dcl_texcoord3 v4
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dp4 r0.x, v4, v4
rsq r0.x, r0.x
mul r0.xyz, r0.x, v4
mul r1.xyz, r0.yzxw, v3.zxyw
mad r1.xyz, v3.yzxw, r0.zxyw, -r1
mul r1.xyz, r1, v4.w
pow r0.w, |v3.z|, c6.z
add r0.w, -r0.w, c6.x
mov r2.xy, v2
mul r3.xyz, c6.xxyw, v1.zwxw
mov r3.w, c2.x
mov r2.zw, r3
texldb r3, r3, s1
texldb r4, r2, s2
texldb r2, r2, s3
dp3 r1.w, r2, r2
rsq r1.w, r1.w
mad r2.zw, r2.xyxy, -r1.w, r4.xyxy
mul r2.xy, r2, r1.w
mad r2.xy, r0.w, r2.zwzw, r2
add r2.xy, r2, c6.w
add r2.xy, r2, r2
mul r1.xyz, r1, r2.y
mad r0.xyz, r2.x, r0, r1
dp2add r0.w, r2, -r2, c6.x
rsq r0.w, r0.w
rcp r0.w, r0.w
mad r0.xyz, r0.w, v3, r0
nrm r1.xyz, r0
pow r0.x, |r1.z|, c7.x
dp3 r0.y, r1, c1
mul r1.xyz, c6.xxyw, v1.xyxw
mov r1.w, c2.x
texldb r1, r1, s0
lrp r2.xyz, r0.x, r1, r3
add r0.xzw, r2.xyyz, v0.xyyz
mul r0.xzw, r0, v0.w
add r0.y, r0.y, c7.y
mul r1.x, r0.y, c7.z
mad_sat r0.y, r0.y, c7.z, c7.w
max r2.x, r1.x, c6.y
mad r0.y, r0.y, c8.x, c8.y
mul r1.xyz, r0.y, c5
mad r2.xyz, c4, r2.x, r1
mad r1.xyz, r1, c8.z, r2
mul r0.xyz, r0.xzw, r1
add r0.w, c6.x, -v2.w
mul r1.xyz, r0.w, c3
mad r0.xyz, r0, v2.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c6.x
