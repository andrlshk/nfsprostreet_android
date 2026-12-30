; PS_d04109e21e7b  sha1_dxvk=d04109e21e7b408b879845da03292f8775d17690  bytes=1976  instrs=69
; used_by: IDI_TERRAIN_FX.terrain.p0
; ctab_consts: 7  max_c=c10  samplers=[(3, 'NORMALMAP2_SAMPLER'), (2, 'NORMALMAP_SAMPLER'), (4, 'SHADOWMAP_SAMPLER'), (0, 'TERRAINONE_SAMPLER'), (1, 'TERRAINTWO_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=16/69 (23.2%) pp_dst=0 reasons=['shadow_R32F_samplers:[4]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c7, 1, 0, 14, -0.5
def c8, 7, 0.1, 0.2, 0.833333
def c9, 0.833333, 1, 0.3, 0.7
def c10, 1.5, 0, 0, 0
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
dp4 r0.x, v4, v4
rsq r0.x, r0.x
mul r0.xyz, r0.x, v4
mul r1.xyz, r0.yzxw, v3.zxyw
mad r1.xyz, v3.yzxw, r0.zxyw, -r1
mul r1.xyz, r1, v4.w
pow r0.w, |v3.z|, c7.z
add r0.w, -r0.w, c7.x
mov r2.xy, v2
mul r3.xyz, c7.xxyw, v1.zwxw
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
add r2.xy, r2, c7.w
add r2.xy, r2, r2
mul r1.xyz, r1, r2.y
mad r0.xyz, r2.x, r0, r1
dp2add r0.w, r2, -r2, c7.x
rsq r0.w, r0.w
rcp r0.w, r0.w
mad r0.xyz, r0.w, v3, r0
nrm r1.xyz, r0
pow r0.x, |r1.z|, c8.x
dp3 r0.y, r1, c1
mul r1.xyz, c7.xxyw, v1.xyxw
mov r1.w, c2.x
texldb r1, r1, s0
lrp r2.xyz, r0.x, r1, r3
add r0.xzw, r2.xyyz, v0.xyyz
mul r0.xzw, r0, v0.w
add r0.y, r0.y, c8.z
mul r1.x, r0.y, c8.w
mad_sat r0.y, r0.y, c9.x, c9.y
max r2.x, r1.x, c7.y
mov_sat r1.x, v2.z
max r2.y, c8.y, r1.x
add r1.x, -r2.y, c7.x
rcp r1.y, v5.w
mad r1.z, v5.z, r1.y, -c6.x
mad r1.x, c6.y, -r1.x, r1.z
mul r1.zw, -c7.w, v5.xyxy
mad r1.yz, r1.xzw, r1.y, -c7.w
add r1.w, -r1.z, c7.x
texld r3, r1.ywzw, s4
add r1.x, -r1.x, r3.x
cmp r1.x, r1.x, c7.x, c7.y
add r1.x, r1.x, v3.w
mul r1.x, r2.x, r1.x
mad r0.y, r0.y, c9.z, c9.w
mul r1.yzw, r0.y, c5.xxyz
mad r2.xyz, c4, r1.x, r1.yzw
mad r1.xyz, r1.yzw, c10.x, r2
mul r0.xyz, r0.xzw, r1
add r0.w, c7.x, -v2.w
mul r1.xyz, r0.w, c3
mad r0.xyz, r0, v2.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c7.x
