; PS_eb7bac75a3ce  sha1_dxvk=eb7bac75a3ce9a5e15c08cbe5967ae35f4289e11  bytes=3832  instrs=118
; used_by: IDI_GRASSTERRAIN_FX.grassterrain.p0
; ctab_consts: 8  max_c=c18  samplers=[(5, 'MISCMAP1_SAMPLER'), (4, 'NORMALMAP2_SAMPLER'), (3, 'NORMALMAP_SAMPLER'), (0, 'SHADOWMAP_SAMPLER'), (1, 'TERRAINONE_SAMPLER'), (2, 'TERRAINTWO_SAMPLER')]
; preshader: nin=3 nlit=24 nins=7 ops=['dot', 'dot', 'dot', 'log2', 'mul', 'exp2', 'mul']
; fp16_audit: tier=fp32_only safe=20/118 (16.9%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c13, 1, 0, 0.7, 0.5
def c14, 0.1, -1, 0, 1
def c15, 0.111111, 10, 0.2, 0.833333
def c16, 14, 7, 1.5, 0.68
def c17, 0.833333, 1, 0.3, 0.7
def c18, 0, 1, -1, 0.5
dcl_texcoord v0
dcl_texcoord1 v1
dcl_texcoord2 v2.xyz
dcl_texcoord3 v3
dcl_texcoord4 v4
dcl_texcoord5 v5.yzw
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dcl_2d s4
dcl_2d s5
pow r0.x, |v2.z|, c16.x
add r0.x, -r0.x, c13.x
mov r1.xy, v1
mul r2.xyz, c13.xxyw, v0.zwxw
mov r2.w, c7.x
mov r1.zw, r2
texldb r2, r2, s2
texldb r3, r1, s3
texldb r1, r1, s4
dp3 r0.y, r1, r1
rsq r0.y, r0.y
mad r0.zw, r1.xyxy, -r0.y, r3.xyxy
mul r1.xy, r1, r0.y
mad r0.xy, r0.x, r0.zwzw, r1
add r0.xy, r0, -c13.w
add r0.xy, r0, r0
dp2add r0.z, r0, -r0, c13.x
mul r0.xy, r0, c3.x
rsq r0.z, r0.z
rcp r0.w, r0.z
nrm r1.xyz, r0.xyw
dp4 r0.x, v3, v3
rsq r0.x, r0.x
mul r0.xyz, r0.x, v3
nrm r3.xyz, v2
mul r4.xyz, r0.yzxw, r3.zxyw
mad r4.xyz, r3.yzxw, r0.zxyw, -r4
mul r4.xyz, r4, v3.w
mul r4.xyz, r1.y, r4
mad r0.xyz, r1.x, r0, r4
mad r0.xyz, r1.z, r3, r0
dp3 r1.x, r0, c0
dp3 r1.y, r0, c1
dp3 r1.z, r0, c2
nrm r0.xyz, r1
dp3 r0.x, r0, c4
pow r1.x, |r0.z|, c16.y
mov_sat r0.y, r0.x
add r0.x, r0.x, c15.z
max r1.y, c14.x, r0.y
add r0.y, -r1.y, c13.x
add r0.z, r1.y, -c14.x
rcp r0.w, v4.w
mad r1.y, v4.z, r0.w, -c12.x
mad r0.y, c12.y, -r0.y, r1.y
mov r1.w, c11.w
mad r3, r1.w, c18.xyxz, c18.wxwx
mul r1.yz, c13.w, v4.xxyw
mul r4.x, r0.w, r1.y
mad r4.y, r1.z, -r0.w, c13.w
add r3, r3, r4.xyxy
add r4.xw, r4.xyzy, c13.wyzy
texld r5, r3, s0
mov r5.z, r5.x
texld r3, r3.zwzw, s0
mov r5.w, r3.x
mad r3, r1.w, c14.yzwz, c14.zwzw
mad r6.xy, r1.yzzw, r0.w, c13.w
mad r4.z, r1.y, r0.w, c13.w
mov r6.w, -r6.y
add r1.yz, r3.xxyw, r6.xxw
add r3.xy, r3.zwzw, r6.xwzw
texld r7, r1.yzzw, s0
mov r5.x, r7.x
texld r3, r3, s0
mov r5.y, r3.x
add r3, -r0.y, r5
cmp r3, r3, c13.x, c13.y
dp4 r0.w, r3, r3
add r6.z, -r6.y, c13.x
texld r3, r6.xzzw, s0
add r1.y, -r0.y, r3.x
cmp r1.y, r1.y, c13.x, c13.y
add r0.w, r0.w, r1.y
add r1.yz, r4.xzyw, c5.x
texld r3, r1.yzzw, s0
add r1.yz, r4.xxw, -c5.x
texld r4, r4.xwzw, s0
mov r3.yz, r4.x
texld r4, r1.yzzw, s0
mov r3.w, r4.x
add r3, -r0.y, r3
cmp r3, r3, c13.x, c13.y
dp4 r0.y, r3, r3
add r0.y, r0.w, r0.y
mad r0.y, r0.y, c15.x, v5.w
mul_sat r0.z, r0.z, c15.y
mul_sat r0.y, r0.y, r0.z
mul r0.z, r0.x, c15.w
mad_sat r0.x, r0.x, c17.x, c17.y
max r1.y, r0.z, c13.y
mul r0.y, r0.y, r1.y
mad r0.x, r0.x, c17.z, c17.w
mul r0.xzw, r0.x, c10.xyyz
mad r1.yzw, c9.xxyz, r0.y, r0.xxzw
mad r0.xyz, r0.xzw, c16.z, r1.yzw
mad r3.xyz, v0.yxxw, c13.xxyw, c13.zwyw
mov r3.w, c7.x
texldb r3, r3, s1
mul r4.xyz, c13.xxyw, v0.xyxw
mov r4.w, c7.x
texldb r4, r4, s1
mad r1.yzw, r3.xxyz, c16.w, -r4.xxyz
texld r3, v1.zwzw, s5
mul r0.w, r3.y, c16.z
mad r1.yzw, r0.w, r1, r4.xxyz
lrp r3.xyz, r1.x, r1.yzw, r2
mul r1.xyz, r3, v5.y
mad_sat r0.xyz, r3, r0, r1
add r0.w, c13.x, -v5.z
mul r1.xyz, r0.w, c8
mad r0.xyz, r0, v5.z, r1
add r1.xyz, r0, c6.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c13.x
