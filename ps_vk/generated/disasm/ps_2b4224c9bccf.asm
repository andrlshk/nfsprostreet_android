; PS_2b4224c9bccf  sha1_dxvk=2b4224c9bccfc4f3da9eedaf24c3391e42205feb  bytes=2432  instrs=89
; used_by: IDI_ROADLIGHTMAP_FX.main.p0
; ctab_consts: 9  max_c=c15  samplers=[(2, 'LIGHTMAP_SAMPLER'), (0, 'ROADBASE_SAMPLER'), (1, 'ROADELEMENTS_SAMPLER'), (3, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=11/89 (12.4%) pp_dst=0 reasons=['shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c9, 1, 0, -1, -3
def c10, 0.1, 0.5, 0.2, -0.1
def c11, 10, 0.7, 0.8, 0.2
def c12, 0.833333, 1, 0.3, 0.7
def c13, 1.5, 1.7, -0.96, 1
def c14, 0.05, 0, 0, 0
def c15, 0, 1, -1, 0.5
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
mov r1.w, c7.w
mad r2, r1.w, c15.xyxz, c15.wxwx
mul r1.xy, c10.y, v5
rcp r1.z, v5.w
mul r3.x, r1.x, r1.z
mad r3.y, r1.y, -r1.z, c10.y
mad r4.xy, r1, r1.z, c10.y
mad r1.x, v5.z, r1.z, -c8.x
add r1.yz, r2.xxyw, r3.xxyw
add r2.xy, r2.zwzw, r3
texld r3, r1.yzzw, s3
mov r3.z, r3.x
texld r2, r2, s3
mov r3.w, r2.x
mov_sat r1.y, v3.w
max r2.x, c10.x, r1.y
add r1.y, -r2.x, c9.x
add r1.z, r2.x, c10.w
mad r1.x, c8.y, -r1.y, r1.x
mov r4.w, -r4.y
mad r2, r1.w, c9.zyxy, c9.yxyx
add r1.yw, r4.xxzw, r2.xxzy
add r2.xy, r4.xwzw, r2.zwzw
texld r5, r1.ywzw, s3
mov r3.x, r5.x
texld r2, r2, s3
mov r3.y, r2.x
add r2, r3, -r1.x
cmp r2, r2, c9.x, c9.y
dp4 r1.y, r2, r2
add r4.z, -r4.y, c9.x
texld r2, r4.xzzw, s3
add r1.x, -r1.x, r2.x
cmp r1.x, r1.x, c9.x, c9.y
add r1.x, r1.y, r1.x
mad r1.x, r1.x, c10.z, v2.z
mul_sat r1.y, r1.z, c11.x
mul_sat r1.x, r1.x, r1.y
mad r1.y, r1.x, c11.z, c11.w
mul r0.w, r0.w, r1.x
add r1.x, c10.z, v3.w
mul r1.z, r1.x, c12.x
mad_sat r1.x, r1.x, c12.x, c12.y
max r2.x, r1.z, c9.y
mul r1.y, r1.y, r2.x
mad r1.x, r1.x, c12.z, c12.w
mul r1.xzw, r1.x, c4.xyyz
mad r2.xyz, c3, r1.y, r1.xzw
mad r1.xyz, r1.xzw, c13.x, r2
mul r2.xyz, r0, c11.y
mad r3, v1.zwxz, c9.xxy, c9.yyyw
texldb r3, r3, s1
mad r0.xyz, r0, -c11.y, r3
mad r0.xyz, r3.w, r0, r2
mul r2.xyz, r0, v0.x
mul r1.xyz, r1, r2
mad r2, v2.xyx, c9.xxy, c9.yyyz
texldb r2, r2, s2
mul r0.xyz, r0, r2
mul r0.xyz, r0, c13.y
mad r0.xyz, r2.w, r1, r0
dp3 r1.x, v4, v4
rsq r1.x, r1.x
mad r1.xyz, v4, r1.x, c1
nrm r2.xyz, r1
dp3_sat r1.x, r2, v3
pow r2.x, r1.x, c6.y
mad r1.y, r2.x, c13.z, c13.w
rcp r1.y, r1.y
mul r1.y, r1.y, c14.x
mul r1.y, r1.y, r1.y
mul r1.x, r1.x, r1.y
mul r1.xyz, r1.x, c5
mul r1.xyz, r1, c5.w
mul r0.w, r0.w, r2.w
mad r1.w, r2.w, v0.z, -r2.w
mad r0.xyz, r1, r0.w, r0
add r0.w, r1.w, c9.x
add r1.x, -r0.w, c9.x
mul r1.xyz, r1.x, c2
mad r0.xyz, r0, r0.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
