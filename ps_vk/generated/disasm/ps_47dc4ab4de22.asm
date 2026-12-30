; PS_47dc4ab4de22  sha1_dxvk=47dc4ab4de22405fb07d9f9d9770f7e6087a68fe  bytes=1564  instrs=48
; used_by: IDI_ROADLIGHTMAP_FX.main.p0
; ctab_consts: 7  max_c=c10  samplers=[(2, 'LIGHTMAP_SAMPLER'), (0, 'ROADBASE_SAMPLER'), (1, 'ROADELEMENTS_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=10/48 (20.8%) pp_dst=0 reasons=['transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c7, 1, 0, -1, -3
def c8, 0.7, 0.2, 0.833333, 1
def c9, 0.3, 0.7, 1.5, 1.7
def c10, -0.96, 1, 0.05, 0
dcl_color v0.xyz
dcl_texcoord v1
dcl_texcoord1 v2.xy
dcl_texcoord2 v3
dcl_texcoord3 v4.xyz
dcl_2d s0
dcl_2d s1
dcl_2d s2
mad r0, v1.xyx, c7.xxy, c7.yyyz
texldb r0, r0, s0
mul oC0.w, r0.w, v0.y
dp3 r1.x, v4, v4
rsq r1.x, r1.x
mad r1.xyz, v4, r1.x, c1
nrm r2.xyz, r1
dp3_sat r1.x, r2, v3
pow r2.x, r1.x, c6.y
mad r1.y, r2.x, c10.x, c10.y
rcp r1.y, r1.y
mul r1.y, r1.y, c10.z
mul r1.y, r1.y, r1.y
mul r1.x, r1.x, r1.y
mul r1.xyz, r1.x, c5
mul r1.xyz, r1, c5.w
mul r2.xyz, r0, c8.x
mad r3, v1.zwxz, c7.xxy, c7.yyyw
texldb r3, r3, s1
mad r0.xyz, r0, -c8.x, r3
mad r0.xyz, r3.w, r0, r2
mul r2.xyz, r0, v0.x
add r1.w, c8.y, v3.w
mul r2.w, r1.w, c8.z
mad_sat r1.w, r1.w, c8.z, c8.w
max r3.x, r2.w, c7.y
mad r1.w, r1.w, c9.x, c9.y
mul r3.yzw, r1.w, c4.xxyz
mad r4.xyz, c3, r3.x, r3.yzw
mad r3.xyz, r3.yzw, c9.z, r4
mul r2.xyz, r2, r3
mad r3, v2.xyx, c7.xxy, c7.yyyz
texldb r3, r3, s2
mul r0.xyz, r0, r3
mul r0.xyz, r0, c9.w
mad r0.xyz, r3.w, r2, r0
mul r0.w, r0.w, r3.w
mad r1.w, r3.w, v0.z, -r3.w
mad r0.xyz, r1, r0.w, r0
add r0.w, r1.w, c7.x
add r1.x, -r0.w, c7.x
mul r1.xyz, r1.x, c2
mad r0.xyz, r0, r0.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
