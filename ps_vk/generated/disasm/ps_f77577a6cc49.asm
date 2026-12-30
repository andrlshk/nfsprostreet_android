; PS_f77577a6cc49  sha1_dxvk=f77577a6cc49e84e68de317a24b3d83af8c0a3c7  bytes=4040  instrs=125
; used_by: IDI_WORLDREFLECT_FX.raining_on_road.p0
; ctab_consts: 6  max_c=c20  samplers=[(0, 'DIFFUSE_SAMPLER'), (4, 'HEADLIGHT_SAMPLER'), (1, 'MISCMAP1_SAMPLER'), (2, 'MISCMAP2_SAMPLER'), (3, 'NORMALMAP_SAMPLER')]
; preshader: nin=2 nlit=0 nins=16 ops=['mul', 'mul', 'mul', 'neg', 'mul', 'mul', 'mul', 'add', 'mul', 'mul', 'mul', 'neg', 'mul', 'mul', 'mul', 'add']
; fp16_audit: tier=fp32_only safe=39/125 (31.2%) pp_dst=73 reasons=['transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq', 'uses_dsx_dsy']

ps_3_0
def c12, 1, 0, -1.3, -2.17
def c13, -2, 1, 0.25, -0.5
def c14, 0.1, 0.85, 0.588235, 7.7
def c15, 0.00425532, 1, 3.7, 0.07
def c16, 1.5, 0.5, 0.25, 0
def c17, 0.5, 0.4, 0.2, -1.8
def c18, 1.7, 1, 0, 0
def c19, 0.2125, 0.7154, 0.0721, 0
def c20, -1, 0, 1, 20
defi i0, 4, 0, 0, 0
dcl_color v0
dcl_texcoord v1
dcl_texcoord1 v2.xyw
dcl_texcoord2 v3
dcl_texcoord3 v4.xyz
dcl_texcoord4 v5.xyz
dcl_fog v6.x
dcl_texcoord5 v7.xyz
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dcl_2d s4
texld_pp r0, v1.zwzw, s2
mul_pp r0.yz, c16.x, v1.xzw
texld_pp r1, r0.yzzw, s2
add_pp r0.x, r0.x, r1.x
mul_pp r0.x, r0.x, c11.x
dsx_pp r0.yz, v1.xxyw
dsy_pp r1.xy, v1
max_pp r2.x, |r1.x|, |r0.y|
max_pp r2.y, |r0.z|, |r1.y|
mul_pp r0.yz, r2.xxyw, c16.z
mov_pp r1.zw, c12.xyyw
mov r2.xyz, c12.y
mov r3.x, c12.y
rep i0
add r3.xy, r3.x, c13.yxzw
mad_pp r1.xy, r3.y, r0.yzzw, v1
texldb_pp r4, r1, s3
add_pp r2.xyz, r2, r4
endrep
mad_pp r0.yzw, r2.xxyz, c13.z, c13.w
add_pp r0.yzw, r0, r0
mad_pp r1.yzw, r0.x, c16.y, v2.xxyw
rcp r0.x, r1.w
mov_pp r2.xyz, v3
mul_pp r3.xyz, r2.yzxw, v5.zxyw
mad_pp r2.xyz, v5.yzxw, r2.zxyw, -r3
mul_pp r2.xyz, r2, v3.w
mul_pp r2.xyz, r0.z, r2
mad_pp r2.xyz, v3, r0.y, r2
mad_pp r0.yzw, v5.xxyz, r0.w, r2.xxyz
mad_pp r1.x, r0.y, c16.y, r1.y
mul_pp r1.xy, r1.xzzw, r0.x
mul_pp r0.x, c10.x, v0.w
add r2.z, c8.z, -v4.z
mov r2.xy, c8
mad r3.xyz, v4.xyxw, c20.xxyw, c20.yyzw
add r2.xyz, r2, r3
dp3 r1.z, r2, r2
rsq r1.z, r1.z
mul r2.xyz, r2, r1.z
dp3_sat r1.w, r2, r0.yzw
rcp r1.z, r1.z
mad_sat r1.z, r1.z, -c15.x, c15.y
mul r1.z, r1.z, r1.z
mul_pp r1.z, r1.z, c14.w
dp3_sat r2.w, r2, -c4
pow_pp r3.w, r2.w, c15.z
mul_pp r1.z, r1.z, r3.w
add r1.w, r1.w, c15.w
mul r1.w, r1.z, r1.w
add r4.z, c7.z, -v4.z
mov r4.xy, c7
add r3.xyz, r3, r4
dp3 r2.w, r3, r3
rsq r2.w, r2.w
mul r3.xyz, r3, r2.w
dp3_sat r3.w, r3, r0.yzw
rcp r2.w, r2.w
mad_sat r2.w, r2.w, -c15.x, c15.y
mul r2.w, r2.w, r2.w
mul_pp r2.w, r2.w, c14.w
dp3_sat r4.x, r3, -c3
pow_pp r5.x, r4.x, c15.z
mul_pp r2.w, r2.w, r5.x
add r3.w, r3.w, c15.w
mul r3.w, r2.w, r3.w
dp3 r4.x, r2, c6
add r4.x, r4.x, c14.y
mul_pp r4.y, r4.x, c14.z
dp3 r4.z, r2, -c2
add r4.z, r4.z, c12.x
mul_pp r4.x, r4.z, c16.y
texld r4, r4, s4
mul_pp r4.xyz, r1.w, r4
dp3 r1.w, r3, c5
add r1.w, r1.w, c14.y
mul_pp r5.y, r1.w, c14.z
dp3 r1.w, r3, -c0
add r1.w, r1.w, c12.x
mul_pp r5.x, r1.w, c16.y
texld r5, r5, s4
mad_pp r4.xyz, r3.w, r5, r4
pow_pp r1.w, |r0.w|, c17.z
mul_pp r4.xyz, r4, r1.w
mul_pp r1.w, |r0.w|, r0.z
texld_pp r5, r1, s1
mad_pp r6, v1.xyx, c12.xxy, c12.yyyz
texldb_pp r6, r6, s0
mul_pp r0.x, r0.x, r6.w
mul_pp r5.xyz, r5, r0.x
mad_pp r7.xyz, v0, c17.x, c17.y
mad_pp r1.xyw, r1.w, r7.xyz, v0.xyz
mad_pp r7.xyz, r5, c18.x, c18.y
mad_pp r1.xyw, r4.xyz, r7.xyz, r1
add_pp r0.x, r6.w, c17.y
mul_pp r0.x, r5.w, r0.x
mad_pp r1.xyw, r0.x, c16.x, r1
dp3_pp r0.x, c19, r1.xyw
rcp r3.w, r0.x
max_pp r4.x, r0.x, c12.y
min_pp r0.x, -c17.w, r4.x
mul_pp r0.x, r3.w, r0.x
mul_pp r1.xyw, r1, r0.x
mad_pp r1.xyw, r1, r6.xyz, r5.xyz
mov r4.xyz, v4
add r4.xyz, -r4, v7
dp3 r0.x, r4, r4
rsq r0.x, r0.x
mad r2.xyz, r4, r0.x, r2
nrm_pp r5.xyz, r2
dp3_pp r2.x, r0.yzw, r5
pow_pp r3.w, r2.x, c20.w
mul_pp r2.x, r3.w, c14.x
mul_pp r1.z, r1.z, r2.x
mad r2.xyz, r4, r0.x, r3
nrm_pp r3.xyz, r2
dp3_pp r0.x, r0.yzw, r3
pow_pp r2.x, r0.x, c20.w
mul_pp r0.x, r2.x, c14.x
mad_pp_sat r0.x, r2.w, r0.x, r1.z
add_pp r0.xyz, r1.xyw, r0.x
add r0.w, c12.x, -v6.x
mul r1.xyz, r0.w, c9
mad_pp oC0.xyz, r0, v6.x, r1
mov_pp oC0.w, c12.x
