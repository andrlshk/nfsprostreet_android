; PS_27806e384129  sha1_dxvk=27806e38412950290bfcd869a641817d290de502  bytes=1952  instrs=64
; used_by: IDI_ROADLIGHTMAP_FX.main.p0
; ctab_consts: 8  max_c=c12  samplers=[(2, 'LIGHTMAP_SAMPLER'), (0, 'ROADBASE_SAMPLER'), (1, 'ROADELEMENTS_SAMPLER'), (3, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=10/64 (15.6%) pp_dst=0 reasons=['shadow_R32F_samplers:[3]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c8, 1, 0, -1, -3
def c9, 0.1, 0.5, 0.7, 0.2
def c10, 0.8, 0.2, 0.833333, 1
def c11, 0.3, 0.7, 1.5, 1.7
def c12, -0.96, 1, 0.05, 0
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
dp3 r1.x, v4, v4
rsq r1.x, r1.x
mad r1.xyz, v4, r1.x, c1
nrm r2.xyz, r1
dp3_sat r1.x, r2, v3
pow r2.x, r1.x, c6.y
mad r1.y, r2.x, c12.x, c12.y
rcp r1.y, r1.y
mul r1.y, r1.y, c12.z
mul r1.y, r1.y, r1.y
mul r1.x, r1.x, r1.y
mul r1.xyz, r1.x, c5
mul r1.xyz, r1, c5.w
mov_sat r1.w, v3.w
max r2.x, c9.x, r1.w
add r1.w, -r2.x, c8.x
rcp r2.x, v5.w
mad r2.y, v5.z, r2.x, -c7.x
mad r1.w, c7.y, -r1.w, r2.y
mul r2.yz, c9.y, v5.xxyw
mad r2.xy, r2.yzzw, r2.x, c9.y
add r2.z, -r2.y, c8.x
texld r2, r2.xzzw, s3
add r1.w, -r1.w, r2.x
cmp r1.w, r1.w, c8.x, c8.y
add r1.w, r1.w, v2.z
mad r2.x, r1.w, c10.x, c10.y
mul r0.w, r0.w, r1.w
add r1.w, c9.w, v3.w
mul r2.y, r1.w, c10.z
mad_sat r1.w, r1.w, c10.z, c10.w
max r3.x, r2.y, c8.y
mul r2.x, r2.x, r3.x
mad r1.w, r1.w, c11.x, c11.y
mul r2.yzw, r1.w, c4.xxyz
mad r3.xyz, c3, r2.x, r2.yzw
mad r2.xyz, r2.yzw, c11.z, r3
mul r3.xyz, r0, c9.z
mad r4, v1.zwxz, c8.xxy, c8.yyyw
texldb r4, r4, s1
mad r0.xyz, r0, -c9.z, r4
mad r0.xyz, r4.w, r0, r3
mul r3.xyz, r0, v0.x
mul r2.xyz, r2, r3
mad r3, v2.xyx, c8.xxy, c8.yyyz
texldb r3, r3, s2
mul r0.xyz, r0, r3
mul r0.xyz, r0, c11.w
mad r0.xyz, r3.w, r2, r0
mul r0.w, r0.w, r3.w
mad r1.w, r3.w, v0.z, -r3.w
mad r0.xyz, r1, r0.w, r0
add r0.w, r1.w, c8.x
add r1.x, -r0.w, c8.x
mul r1.xyz, r1.x, c2
mad r0.xyz, r0, r0.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
