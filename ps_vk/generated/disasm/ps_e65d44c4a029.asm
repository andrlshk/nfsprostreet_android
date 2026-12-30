; PS_e65d44c4a029  sha1_dxvk=e65d44c4a0291092c511947a9f958420e4ec83c1  bytes=1676  instrs=60
; used_by: IDI_TERRAIN_FX.terrain.p0
; ctab_consts: 6  max_c=c8  samplers=[(3, 'NORMALMAP2_SAMPLER'), (2, 'NORMALMAP_SAMPLER'), (0, 'TERRAINONE_SAMPLER'), (1, 'TERRAINTWO_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=16/60 (26.7%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_2_0
def c6, 0, 14, 1, -0.5
def c7, 7, 0.2, 0.833333, 1
def c8, 0.3, 0.7, 1.5, 0
dcl v0
dcl t0
dcl t1
dcl t2.xyz
dcl t3
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dp4 r0.w, t3, t3
rsq r0.x, r0.w
mul r0.xyz, r0.x, t3
mul r1.xyz, r0.yzxw, t2.zxyw
mad r1.xyz, t2.yzxw, r0.zxyw, -r1
mul r1.xyz, r1, t3.w
abs r0.w, t2.z
pow r1.w, r0.w, c6.y
add r0.w, -r1.w, c6.z
mov r2.xy, t1
mov r3.z, c6.x
mov r3.w, c2.x
mov r4.zw, r3
mov r2.zw, r4
mov r3.xy, t0
mov r4.x, t0.z
mov r4.y, t0.w
texldb r5, r2, s2
texldb r2, r2, s3
texldb r3, r3, s0
texldb r4, r4, s1
dp3 r1.w, r2, r2
rsq r1.w, r1.w
mad r2.zw, r2.wzyx, -r1.w, r5.wzyx
mul r2.xy, r2, r1.w
mad r2.xy, r0.w, r2.wzyx, r2
add r2.xy, r2, c6.w
add r2.xy, r2, r2
mul r1.xyz, r1, r2.y
mad r0.xyz, r2.x, r0, r1
dp2add r0.w, r2, -r2, c6.z
rsq r0.w, r0.w
rcp r0.w, r0.w
mad r0.xyz, r0.w, t2, r0
nrm r1.xyz, r0
abs r1.w, r1.z
dp3 r3.w, r1, c1
pow r4.w, r1.w, c7.x
lrp r0.xyz, r4.w, r3, r4
add r0.xyz, r0, v0
mul r0.xyz, r0, v0.w
add r0.w, r3.w, c7.y
mul r1.x, r0.w, c7.z
mad_sat r0.w, r0.w, c7.z, c7.w
max r2.x, r1.x, c6.x
mad r0.w, r0.w, c8.x, c8.y
mul r1.xyz, r0.w, c5
mad r2.xyz, c4, r2.x, r1
mad r1.xyz, r1, c8.z, r2
mul r0.xyz, r0, r1
add r0.w, -t1.w, c6.z
mul r1.xyz, r0.w, c3
mad r0.xyz, r0, t1.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul r0.xyz, r0, r2
mov r0.w, c6.z
mov oC0, r0
