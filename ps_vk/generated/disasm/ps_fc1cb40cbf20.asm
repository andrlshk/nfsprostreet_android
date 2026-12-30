; PS_fc1cb40cbf20  sha1_dxvk=fc1cb40cbf20ec08443c73535cbd6230287d585c  bytes=2224  instrs=94
; used_by: IDI_FLAG_FX.flag.p0
; ctab_consts: 7  max_c=c9  samplers=[(1, 'DIFFUSE_SAMPLER'), (2, 'NORMALMAP_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=25/94 (26.6%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq', 'uses_dsx_dsy']

ps_3_0
def c7, 0, 1, -0.5, 0.1
def c8, 0.2, 0.833333, 1, 2.5
def c9, 0.3, 0.7, 0, 0
dcl_texcoord v0.xyz
dcl_texcoord1 v1.xyz
dcl_texcoord2 v2
dcl_texcoord3 v3.xyz
dcl_texcoord4 v4.x
dcl_2d s0
dcl_2d s1
dcl_2d s2
dsy r0.xyz, v3
mov r1.x, r0.z
dsx r2.xyz, v3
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
dp2add r5.x, r1.zwzw, r4.x, c7.x
dp2add r6.x, r1.zwzw, r4.y, c7.x
mov r7.z, r0.x
mov r7.x, r3.x
mul r1.zw, r3, r7.xyzx
mov r7.y, r2.x
mad r1.xy, r1, r7, -r1.zwzw
mul r0.xy, r0.ywzw, r7
mad r0.xy, r7.zxzw, r2.wyzw, -r0
mul r1.xy, r0.z, r1
mul r0.xy, r0.z, r0
dp2add r5.y, r1, r4.x, c7.x
dp2add r6.y, r1, r4.y, c7.x
dp2add r5.z, r0, r4.x, c7.x
dp2add r6.z, r0, r4.y, c7.x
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
mad r2, v1.xyx, c7.yyx, c7.xxxz
texldb r2, r2, s2
add r2.xy, r2, c7.z
add r2.xy, r2, r2
mul r3.xyz, r1, r2.y
mul r1.xyz, r1, c1.y
mad r3.xyz, r2.x, r0.yzw, r3
mad r0.xyz, c1.x, r0.yzw, r1
dp2add r0.w, r2, -r2, c7.y
rsq r0.w, r0.w
rcp r0.w, r0.w
mad r1.xyz, r0.w, v0, r3
nrm r2.xyz, r1
mad r0.xyz, c1.z, v0, r0
nrm r1.xyz, r0
dp3 r0.x, r2, r1
add r0.x, r0.x, c8.x
mul r0.y, r0.x, c8.y
mad_sat r0.x, r0.x, c8.y, c8.z
max r1.x, r0.y, c7.x
mov_sat r0.y, v1.z
max r1.y, c7.w, r0.y
add r0.y, -r1.y, c7.y
rcp r0.z, v2.w
mad r0.w, v2.z, r0.z, -c6.x
mul r1.yz, r0.z, v2.xxyw
mad r0.y, c6.y, -r0.y, r0.w
mad r2.xy, r1.yzzw, -c7.z, -c7.z
mul r0.zw, r1.xyyz, r1.xyyz
add r2.z, -r2.y, c7.y
texld r2, r2.xzzw, s0
add r0.y, -r0.y, r2.x
cmp r0.y, r0.y, c7.y, c7.x
mad_sat r0.zw, r0, -r0, c7.y
mad r0.z, r0.z, -r0.w, c7.y
add r0.y, r0.y, r0.z
mul r0.y, r1.x, r0.y
mad r0.x, r0.x, c9.x, c9.y
mul r0.xzw, r0.x, c5.xyyz
mul r0.xzw, r0, c8.w
mad r0.xyz, c4, r0.y, r0.xzw
mul r1.xyz, c7.yyxw, v1.xyxw
mov r1.w, c2.x
texldb r1, r1, s1
mul r0.xyz, r0, r1
add r0.w, c7.y, -v4.x
mul r1.xyz, r0.w, c3
mad r0.xyz, r0, v4.x, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c7.y
