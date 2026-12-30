; PS_2e1203148fe3  sha1_dxvk=2e1203148fe34ee1e3225f25c78000886fa003ca  bytes=1836  instrs=77
; used_by: IDI_FLAG_FX.flag.p0
; ctab_consts: 6  max_c=c8  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'NORMALMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=24/77 (31.2%) pp_dst=0 reasons=['transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq', 'uses_dsx_dsy']

ps_3_0
def c6, 0, 1, -0.5, 0.2
def c7, 0.833333, 1, 0.3, 0.7
def c8, 2.5, 0, 0, 0
dcl_texcoord v0.xyz
dcl_texcoord1 v1.xy
dcl_texcoord3 v2.xyz
dcl_texcoord4 v3.x
dcl_2d s0
dcl_2d s1
dsy r0.xyz, v2
mov r1.x, r0.z
dsx r2.xyz, v2
mul r3.xyz, r0.yzxw, r2.zxyw
mad r3.xyz, r2.yzxw, r0.zxyw, -r3
mov r0.w, r3.y
mov r2.w, r0.w
mov r1.y, r3.z
mul r1.zw, r1.xyxy, r2.xywy
mov r3.w, r2.z
mad r1.zw, r0.xyyw, r3, -r1
dp3 r0.z, r3, r3
rcp r0.z, r0.z
mul r1.zw, r1, r0.z
dsx r4.xy, v1
dp2add r5.x, r1.zwzw, r4.x, c6.x
dp2add r6.x, r1.zwzw, r4.y, c6.x
mov r7.z, r0.x
mov r7.x, r3.x
mul r1.zw, r3, r7.xyzx
mov r7.y, r2.x
mad r1.xy, r1, r7, -r1.zwzw
mul r0.xy, r0.ywzw, r7
mad r0.xy, r7.zxzw, r2.wyzw, -r0
mul r1.xy, r0.z, r1
mul r0.xy, r0.z, r0
dp2add r5.y, r1, r4.x, c6.x
dp2add r6.y, r1, r4.y, c6.x
dp2add r5.z, r0, r4.x, c6.x
dp2add r6.z, r0, r4.y, c6.x
dp3 r0.x, r5, r5
rsq r0.x, r0.x
rcp r0.x, r0.x
dp3 r0.y, r6, r6
rsq r0.y, r0.y
rcp r0.y, r0.y
max r1.x, r0.x, r0.y
rcp r0.x, r1.x
mul r0.yzw, r5.xxyz, r0.x
mul r1.xyz, r6, r0.x
mad r2, v1.xyx, c6.yyx, c6.xxxz
texldb r2, r2, s1
add r2.xy, r2, c6.z
add r2.xy, r2, r2
mul r3.xyz, r1, r2.y
mul r1.xyz, r1, c1.y
mad r3.xyz, r2.x, r0.yzw, r3
mad r0.xyz, c1.x, r0.yzw, r1
dp2add r0.w, r2, -r2, c6.y
rsq r0.w, r0.w
rcp r0.w, r0.w
mad r1.xyz, r0.w, v0, r3
nrm r2.xyz, r1
mad r0.xyz, c1.z, v0, r0
nrm r1.xyz, r0
dp3 r0.x, r2, r1
add r0.x, r0.x, c6.w
mad_sat r0.y, r0.x, c7.x, c7.y
mul r0.x, r0.x, c7.x
mad r0.y, r0.y, c7.z, c7.w
mul r0.yzw, r0.y, c5.xxyz
mul r0.yzw, r0, c8.x
max r1.x, r0.x, c6.x
mad r0.xyz, c4, r1.x, r0.yzw
mul r1.xyz, c6.yyxw, v1.xyxw
mov r1.w, c2.x
texldb r1, r1, s0
mul r0.xyz, r0, r1
add r0.w, c6.y, -v3.x
mul r1.xyz, r0.w, c3
mad r0.xyz, r0, v3.x, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c6.y
