; PS_72b5e70be323  sha1_dxvk=72b5e70be3238b1a1e9fb15365990a254e29be97  bytes=2664  instrs=118
; used_by: IDI_FLAG_FX.flag.p0
; ctab_consts: 8  max_c=c11  samplers=[(1, 'DIFFUSE_SAMPLER'), (2, 'NORMALMAP_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=15/118 (12.7%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq', 'uses_dsx_dsy']

ps_3_0
def c8, 0, 1, -0.5, 0.1
def c9, -1, 0, 1, 0.5
def c10, 0.2, 10, 0.833333, 1
def c11, 0.3, 0.7, 2.5, 0
dcl_texcoord v0.xyz
dcl_texcoord1 v1.xyz
dcl_texcoord2 v2
dcl_texcoord3 v3.xyz
dcl_texcoord4 v4.x
dcl_2d s0
dcl_2d s1
dcl_2d s2
mov_sat r0.x, v1.z
max r1.x, c8.w, r0.x
add r0.x, -r1.x, c8.y
add r0.y, r1.x, -c8.w
rcp r0.z, v2.w
mad r0.w, v2.z, r0.z, -c7.x
mul r1.xy, r0.z, v2
mad r0.x, c7.y, -r0.x, r0.w
mul r0.z, r1.x, -c8.z
mad r0.w, r1.y, c8.z, -c8.z
mov r2, c9
mad r3, c6.w, r2.yzyx, r2.wywy
add r1.zw, r0, r3.xyxy
add r0.zw, r0, r3
texld r3, r1.zwzw, s0
mov r3.z, r3.x
texld r4, r0.zwzw, s0
mov r3.w, r4.x
mad r2, c6.w, r2.xyzy, r2.yzyz
mad r4.xy, r1, -c8.z, -c8.z
mul r0.zw, r1.xyxy, r1.xyxy
mov r4.w, -r4.y
add r1, r2, r4.xwxw
texld r2, r1, s0
mov r3.x, r2.x
texld r1, r1.zwzw, s0
mov r3.y, r1.x
add r1, -r0.x, r3
cmp r1, r1, c8.y, c8.x
dp4 r1.x, r1, r1
add r4.z, -r4.y, c8.y
texld r2, r4.xzzw, s0
add r0.x, -r0.x, r2.x
cmp r0.x, r0.x, c8.y, c8.x
add r0.x, r1.x, r0.x
mad_sat r0.zw, r0, -r0, c8.y
mad r0.z, r0.z, -r0.w, c8.y
mad r0.x, r0.x, c10.x, r0.z
mul_sat r0.y, r0.y, c10.y
mul_sat r0.x, r0.x, r0.y
dsy r1.xyz, v3
mov r0.y, r1.z
dsx r2.xyz, v3
mul r3.xyz, r1.yzxw, r2.zxyw
mad r3.xyz, r2.yzxw, r1.zxyw, -r3
mov r1.w, r3.y
mov r2.w, r1.w
mov r0.z, r3.z
mul r4.xy, r0.yzzw, r2.wyzw
mov r3.w, r2.z
mad r4.xy, r1.ywzw, r3.zwzw, -r4
dp3 r0.w, r3, r3
rcp r0.w, r0.w
mul r4.xy, r4, r0.w
dsx r4.zw, v1.xyxy
dp2add r5.x, r4, r4.z, c8.x
dp2add r6.x, r4, r4.w, c8.x
mov r7.z, r1.x
mov r7.x, r3.x
mul r1.xz, r3.zyw, r7.zyxw
mov r7.y, r2.x
mad r0.yz, r0, r7.xxyw, -r1.xxzw
mul r1.xy, r1.ywzw, r7
mad r1.xy, r7.zxzw, r2.wyzw, -r1
mul r0.yz, r0.w, r0
mul r1.xy, r0.w, r1
dp2add r5.y, r0.yzzw, r4.z, c8.x
dp2add r6.y, r0.yzzw, r4.w, c8.x
dp2add r5.z, r1, r4.z, c8.x
dp2add r6.z, r1, r4.w, c8.x
dp3 r0.y, r5, r5
rsq r0.y, r0.y
rcp r0.y, r0.y
dp3 r0.z, r6, r6
rsq r0.z, r0.z
rcp r0.z, r0.z
max r1.x, r0.y, r0.z
rcp r0.y, r1.x
mul r1.xyz, r5, r0.y
mul r0.yzw, r6.xxyz, r0.y
mad r2, v1.xyx, c8.yyx, c8.xxxz
texldb r2, r2, s2
add r2.xy, r2, c8.z
add r2.xy, r2, r2
mul r3.xyz, r0.yzw, r2.y
mul r0.yzw, r0, c1.y
mad r3.xyz, r2.x, r1, r3
mad r0.yzw, c1.x, r1.xxyz, r0
dp2add r1.x, r2, -r2, c8.y
rsq r1.x, r1.x
rcp r1.x, r1.x
mad r1.xyz, r1.x, v0, r3
nrm r2.xyz, r1
mad r0.yzw, c1.z, v0.xxyz, r0
nrm r1.xyz, r0.yzw
dp3 r0.y, r2, r1
add r0.y, r0.y, c10.x
mul r0.z, r0.y, c10.z
mad_sat r0.y, r0.y, c10.z, c10.w
max r1.x, r0.z, c8.x
mul r0.x, r0.x, r1.x
mad r0.y, r0.y, c11.x, c11.y
mul r0.yzw, r0.y, c5.xxyz
mul r0.yzw, r0, c11.z
mad r0.xyz, c4, r0.x, r0.yzw
mul r1.xyz, c8.yyxw, v1.xyxw
mov r1.w, c2.x
texldb r1, r1, s1
mul r0.xyz, r0, r1
add r0.w, c8.y, -v4.x
mul r1.xyz, r0.w, c3
mad r0.xyz, r0, v4.x, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c8.y
