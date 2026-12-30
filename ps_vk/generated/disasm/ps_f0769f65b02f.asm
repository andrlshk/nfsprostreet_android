; PS_f0769f65b02f  sha1_dxvk=f0769f65b02fe9ce8966f9ab8bf5033ddc7b53b2  bytes=2968  instrs=101
; used_by: IDI_ROADLIGHTMAP_FX.main.p0
; ctab_consts: 9  max_c=c16  samplers=[(2, 'LIGHTMAP_SAMPLER'), (0, 'ROADBASE_SAMPLER'), (1, 'ROADELEMENTS_SAMPLER'), (3, 'SHADOWMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=1 ops=['mul']
; fp16_audit: tier=fp32_only safe=13/101 (12.9%) pp_dst=0 reasons=['shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c10, 1, 0, -1, -3
def c11, 0.1, 0.5, 0, 0.111111
def c12, 10, 0.7, 0.8, 0.2
def c13, 0.833333, 1, 0.3, 0.7
def c14, 1.5, 1.7, -0.96, 1
def c15, 0.05, 0, 0, 0
def c16, 0, 1, -1, 0.5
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
mov_sat r1.x, v3.w
max r2.x, c11.x, r1.x
add r1.x, -r2.x, c10.x
add r1.y, r2.x, -c11.x
rcp r1.z, v5.w
mad r1.w, v5.z, r1.z, -c8.x
mad r1.x, c8.y, -r1.x, r1.w
mov r1.w, c7.w
mad r2, r1.w, c16.xyxz, c16.wxwx
mul r3.xy, c11.y, v5
mul r4.x, r1.z, r3.x
mad r4.y, r3.y, -r1.z, c11.y
add r2, r2, r4.xyxy
add r3.zw, r4.xyxy, c11.xyyz
texld r5, r2, s3
mov r5.z, r5.x
texld r2, r2.zwzw, s3
mov r5.w, r2.x
mad r2, r1.w, c10.zyxy, c10.yxyx
mad r6.xy, r3, r1.z, c11.y
mad r4.z, r3.x, r1.z, c11.y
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
mad r1.x, r1.x, c11.w, v2.z
mul_sat r1.y, r1.y, c12.x
mul_sat r1.x, r1.x, r1.y
mad r1.y, r1.x, c12.z, c12.w
mul r0.w, r0.w, r1.x
add r1.x, c12.w, v3.w
mul r1.z, r1.x, c13.x
mad_sat r1.x, r1.x, c13.x, c13.y
max r2.x, r1.z, c10.y
mul r1.y, r1.y, r2.x
mad r1.x, r1.x, c13.z, c13.w
mul r1.xzw, r1.x, c4.xyyz
mad r2.xyz, c3, r1.y, r1.xzw
mad r1.xyz, r1.xzw, c14.x, r2
mul r2.xyz, r0, c12.y
mad r3, v1.zwxz, c10.xxy, c10.yyyw
texldb r3, r3, s1
mad r0.xyz, r0, -c12.y, r3
mad r0.xyz, r3.w, r0, r2
mul r2.xyz, r0, v0.x
mul r1.xyz, r1, r2
mad r2, v2.xyx, c10.xxy, c10.yyyz
texldb r2, r2, s2
mul r0.xyz, r0, r2
mul r0.xyz, r0, c14.y
mad r0.xyz, r2.w, r1, r0
dp3 r1.x, v4, v4
rsq r1.x, r1.x
mad r1.xyz, v4, r1.x, c1
nrm r2.xyz, r1
dp3_sat r1.x, r2, v3
pow r2.x, r1.x, c6.y
mad r1.y, r2.x, c14.z, c14.w
rcp r1.y, r1.y
mul r1.y, r1.y, c15.x
mul r1.y, r1.y, r1.y
mul r1.x, r1.x, r1.y
mul r1.xyz, r1.x, c5
mul r1.xyz, r1, c5.w
mul r0.w, r0.w, r2.w
mad r1.w, r2.w, v0.z, -r2.w
mad r0.xyz, r1, r0.w, r0
add r0.w, r1.w, c10.x
add r1.x, -r0.w, c10.x
mul r1.xyz, r1.x, c2
mad r0.xyz, r0, r0.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
