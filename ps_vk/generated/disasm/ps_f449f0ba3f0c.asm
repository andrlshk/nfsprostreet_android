; PS_f449f0ba3f0c  sha1_dxvk=f449f0ba3f0cc15976558412f6f4b3ff4293e328  bytes=1680  instrs=52
; used_by: IDI_ROAD_FX.world.p0
; ctab_consts: 7  max_c=c12  samplers=[(0, 'ROADBASE_SAMPLER'), (2, 'ROADDAMAGE_SAMPLER'), (1, 'ROADELEMENTS_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=31/52 (59.6%) pp_dst=0 reasons=['transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c7, 1, 0, -1, -3
def c8, 1, 0, -4, 0.7
def c9, 0.3, 0.59, 0.11, -0.5
def c10, 0.2, 0.833333, 1, 1.5
def c11, 0.05, 0, 0, 0
def c12, 0.3, 0.7, -0.96, 1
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
mul r1.xyz, r0, c8.w
mad r2, v1.zwxz, c7.xxy, c7.yyyw
texldb r2, r2, s1
mad r0.xyz, r0, -c8.w, r2
mad r0.xyz, r2.w, r0, r1
add r1.xyz, -r0, c7.x
mad r2, v2.xyx, c8.xxy, c8.yyyz
texldb r2, r2, s2
add r3.xyz, -r2, c7.x
add r3.xyz, r3, r3
mad r1.xyz, r3, -r1, c7.x
mul r3.xyz, r0, r2
add r3.xyz, r3, r3
dp3 r1.w, r2, c9
add r1.w, r1.w, c9.w
cmp r1.xyz, r1.w, r1, r3
lrp r3.xyz, r2.w, r1, r0
mul r0.xyz, r3, v0.x
add r1.x, c10.x, v3.w
mul r1.y, r1.x, c10.y
mad_sat r1.x, r1.x, c10.y, c10.z
max r2.x, r1.y, c7.y
mad r1.x, r1.x, c12.x, c12.y
mul r1.xyz, r1.x, c4
mad r2.xyz, c3, r2.x, r1
mad r1.xyz, r1, c10.w, r2
dp3 r1.w, v4, v4
rsq r1.w, r1.w
mad r2.xyz, v4, r1.w, c1
nrm r3.xyz, r2
dp3_sat r1.w, r3, v3
pow r2.x, r1.w, c6.y
mad r2.x, r2.x, c12.z, c12.w
rcp r2.x, r2.x
mul r2.x, r2.x, c11.x
mul r2.x, r2.x, r2.x
mul r1.w, r1.w, r2.x
mul r2.xyz, r1.w, c5
mul r2.xyz, r2, c5.w
mul r2.xyz, r0.w, r2
mad r0.xyz, r0, r1, r2
add r0.w, c7.x, -v0.z
mul r1.xyz, r0.w, c2
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
