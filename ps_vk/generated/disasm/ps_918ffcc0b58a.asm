; PS_918ffcc0b58a  sha1_dxvk=918ffcc0b58a0c6fe7713fe7bedb5192f6d7de3a  bytes=3752  instrs=141
; used_by: IDI_WATER_FX.water.p0
; ctab_consts: 9  max_c=c21  samplers=[(2, 'MISCMAP1_SAMPLER'), (0, 'PCA_COMPONENTS0_SAMPLER'), (1, 'PCA_COMPONENTS1_SAMPLER'), (3, 'SHADOWMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=1 ops=['mul']
; fp16_audit: tier=fp32_only safe=34/141 (24.1%) pp_dst=0 reasons=['shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c13, 1, 0, -0.5, -2
def c14, 0.00391389, -1, -2, -0.212114
def c15, 0.63662, 0.159155, -1, 1
def c16, -0.0187293, 0.074261, -2, 3.14159
def c17, 0.21, 0, 1, 1.57073
def c18, 0.784, 0.28, 5, -0.1
def c19, -1, 0, 1, 0.5
def c20, 0.111111, 10, 0.7, 0.3
def c21, 0.2, 0.075, 0.085, 2.7
dcl_texcoord v0
dcl_texcoord1 v1.xyz
dcl_texcoord2 v2.xyz
dcl_texcoord3 v3.xy
dcl_texcoord4 v4.xyz
dcl_texcoord5 v5
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
mad r0, v0.xyx, c13.xxy, c13.yyyz
texldb r1, r0, s0
texldb r0, r0, s1
mad r1, r1, -c13.w, -c13.x
dp4 r2.x, r1, c0
mad r0, r0, -c13.w, -c13.x
dp4 r2.y, r0, c1
add r2.x, r2.x, r2.y
add r2.x, r2.x, c7.x
dp4 r2.w, r1, c2
dp4 r1.x, r1, c4
dp4 r1.y, r0, c3
dp4 r0.x, r0, c5
add r0.y, r2.w, r1.y
add r2.z, r0.y, c7.y
add r0.x, r1.x, r0.x
add r2.y, r0.x, c7.z
mad r0.xyz, r2, c14.x, c14.yyzw
mad r1.xyz, r2, c14.x, c14.y
mad r0.xyz, r0, c17.x, c17.yyzw
nrm r2.xyz, r0
nrm r0.xyz, v2
dp3 r0.x, r0, r2
mov_sat r0.y, r0.x
max r1.w, -c18.w, r0.y
add r0.y, -r1.w, c13.x
add r0.z, r1.w, c18.w
rcp r0.w, v5.w
mad r1.w, v5.z, r0.w, -c11.x
mul r3.xy, r0.w, v5
mad r0.y, c11.y, -r0.y, r1.w
mov r4, c19
mad r5, c10.w, r4.xyzy, r4.yzyz
mad r6.xy, r3, -c13.z, -c13.z
mov r6.w, -r6.y
add r3.zw, r5.xyxy, r6.xyxw
add r5.xy, r5.zwzw, r6.xwzw
texld r7, r3.zwzw, s3
texld r5, r5, s3
mov r7.y, r5.x
mad r4, c10.w, r4.yzyx, r4.wywy
mul r5.x, r3.x, -c13.z
mad r5.y, r3.y, c13.z, -c13.z
add r3.zw, r4.xyxy, r5.xyxy
add r4.xy, r4.zwzw, r5
add r4.zw, r5.xyxy, |c13.xyzy|
texld r8, r3.zwzw, s3
mov r7.z, r8.x
texld r8, r4, s3
mov r7.w, r8.x
add r7, -r0.y, r7
cmp r7, r7, c13.x, c13.y
dp4 r0.w, r7, r7
add r6.z, -r6.y, c13.x
texld r6, r6.xzzw, s3
add r1.w, -r0.y, r6.x
cmp r1.w, r1.w, c13.x, c13.y
add r0.w, r0.w, r1.w
mad r5.z, r3.x, -c13.z, -c13.z
mul r3.xy, r3, r3
add r3.zw, r5.xyzy, c12.x
texld r5, r3.zwzw, s3
add r3.zw, r4, -c12.x
texld r4, r4.zwzw, s3
mov r5.yz, r4.x
texld r4, r3.zwzw, s3
mov r5.w, r4.x
add r4, -r0.y, r5
cmp r4, r4, c13.x, c13.y
dp4 r0.y, r4, r4
add r0.y, r0.w, r0.y
mad_sat r3.xy, r3, -r3, c13.x
mad r0.w, r3.x, -r3.y, c13.x
mad r0.y, r0.y, c20.x, r0.w
mul_sat r0.z, r0.z, c20.y
mul_sat r0.y, r0.y, r0.z
mad r0.z, r0.y, c20.z, c20.w
nrm r3.xyz, v1
dp3 r0.w, -r3, r2
add r0.w, r0.w, r0.w
mad r4.xyz, r2, -r0.w, -r3
dp3 r0.w, r3, r2
mad r1.w, |r4.z|, c16.x, c16.y
mad r1.w, r1.w, |r4.z|, c14.w
mad r1.w, r1.w, |r4.z|, c17.w
add r2.x, -|r4.z|, c13.x
rsq r2.x, r2.x
rcp r2.x, r2.x
mul r1.w, r1.w, r2.x
mad r2.x, r1.w, c16.z, c16.w
cmp r2.y, r4.z, c13.y, c13.x
mad r1.w, r2.x, r2.y, r1.w
mul r2.y, r1.w, c15.x
dp2add r1.w, r4, r4, c13.y
rsq r1.w, r1.w
mul r2.zw, r4.xyxy, r1.w
mul r3.xy, c15.zwzw, v3.yxzw
dp2add r1.w, r3, r2.zwzw, c13.y
dp2add r2.z, v3, r2.zwzw, c13.y
mad r2.w, |r2.z|, c16.x, c16.y
mad r2.w, r2.w, |r2.z|, c14.w
mad r2.w, r2.w, |r2.z|, c17.w
add r3.x, -|r2.z|, c13.x
cmp r2.z, r2.z, c13.y, c13.x
rsq r3.x, r3.x
rcp r3.x, r3.x
mul r2.w, r2.w, r3.x
mad r3.x, r2.w, c16.z, c16.w
mad r2.z, r3.x, r2.z, r2.w
mul r2.w, r2.z, c15.y
mad r2.z, r2.z, -c15.y, c15.w
cmp r2.x, r1.w, r2.w, r2.z
texld r2, r2, s2
mul r1.w, r2.w, r2.w
mul r1.w, r1.w, r1.w
mad r1.w, r1.w, c18.x, c18.y
mul r2.xyz, r2, r1.w
mul r2.xyz, r0.z, r2
pow r1.w, r0.w, c21.x
add r0.z, -r1.w, c13.x
mul r2.xyz, r2, r0.z
mul r0.z, r1.y, c21.x
dp3_sat r0.w, v4, r1
mad r1.xyz, r0.x, c21.yyzw, r0.z
mad r1.xyz, r2, c21.w, r1
mul r0.x, r0.w, c18.z
mad r0.z, r0.w, c18.z, c18.w
cmp r0.x, r0.z, -c18.w, r0.x
mul r0.x, r0.y, r0.x
mad r0.xyz, r0.x, c8, r1
rcp r0.w, v0.z
mul r0.xyz, r0, r0.w
add r0.w, c13.x, -v0.w
mul r1.xyz, r0.w, c9
mad r0.xyz, r0, v0.w, r1
add r1.xyz, r0, c6.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, v0.z
