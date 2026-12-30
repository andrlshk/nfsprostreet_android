; PS_341e8a96cb71  sha1_dxvk=341e8a96cb7126989490f4c271becad9cc35cbc6  bytes=5648  instrs=105
; used_by: IDI_WORLDBONE_FX.world.p0
; ctab_consts: 14  max_c=c35  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (2, 'SPECULAR_SAMPLER')]
; preshader: nin=10 nlit=64 nins=43 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul', 'add', 'add', 'add', 'frc', 'mul', 'add', 'cos', 'sin', 'mul', 'mov', 'add', 'add', 'add', 'add', 'dot', 'add', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul', 'add', 'add', 'add', 'mov', 'mov', 'mov', 'add', 'frc', 'mul', 'add', 'cos', 'sin', 'mov']
; fp16_audit: tier=fp32_only safe=17/105 (16.2%) pp_dst=0 reasons=['transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c33, 1, 0, -1, -0.5
def c34, 100, 0.2, 0.833333, 1
def c35, 0.3, 0.7, 1.5, 2
dcl_texcoord v0.xyz
dcl_texcoord1 v1
dcl_texcoord2 v2
dcl_texcoord3 v3.xyz
dcl_texcoord4 v4.xyz
dcl_texcoord5 v5
dcl_2d s0
dcl_2d s1
dcl_2d s2
dp4 r0.x, v2, v2
rsq r0.x, r0.x
mul r0.xyz, r0.x, v2
dp4 r0.w, v1, v1
rsq r0.w, r0.w
mul r1.xyz, r0.w, v1
mul r2.xyz, r0.yzxw, r1.zxyw
mad r2.xyz, r1.yzxw, r0.zxyw, -r2
mul r2.xyz, r2, v2.w
mul r3.xyz, c33.xxyw, v3.xyxw
mov r3.w, c25.x
texldb r4, r3, s1
texldb r3, r3, s0
add r4.xy, r4, c33.w
add r4.xy, r4, r4
mul r2.xyz, r2, r4.y
mad r0.xyz, r4.x, r0, r2
dp2add r0.w, r4, -r4, c33.x
rsq r0.w, r0.w
rcp r0.w, r0.w
mad r0.xyz, r0.w, r1, r0
mul r1.xyz, r0.y, c21
mad r0.xyw, c20.xyz, r0.x, r1.xyz
mad r0.xyz, c22, r0.z, r0.xyw
nrm r1.xyz, r0
add r0.xyz, c24, -v0
nrm r2.xyz, r0
mul r0.xyz, r2, c34.x
mov r2.x, c34.x
mad r2.z, r2.z, r2.x, c6.x
dp3 r4.x, r0, c17
dp3 r4.y, r0, c18
dp3 r4.z, r0, c19
dp3 r0.z, r4, r4
rsq r0.z, r0.z
mad r5.xyz, r4, r0.z, c0
mul r4.xyz, r4, r0.z
add r5.xyz, r5, c4
nrm r6.xyz, r5
dp3_sat r0.z, r6, r1
pow r1.w, r0.z, c5.x
nrm r5.xyz, r4
dp3_sat r0.z, r5, r1
pow r2.w, r0.z, c5.x
mad r0.z, r2.w, c27.x, r1.w
mul r4.xyz, r0.z, c31
mul r4.xyz, r4, c28.y
mad r5, v3.xyx, c33.xxy, c33.yyyz
texldb r5, r5, s2
mul r4.xyz, r4, r5.y
mul r4.xyz, r4, c31
dp3 r0.z, r1, c0
add r0.z, r0.z, c34.y
mul r1.w, r0.z, c34.z
mad_sat r0.z, r0.z, c34.z, c34.w
max r2.w, r1.w, c33.y
mad r0.z, r0.z, c35.x, c35.y
mul r6.xyz, r0.z, c32
mad r7.xyz, c31, r2.w, r6
mad r6.xyz, r6, c35.z, r7
mul r7, r3, v5
mul r7.xyz, r5.w, r7
mov oC0.w, r7.w
mul r6.xyz, r6, r7
mul r6.xyz, r6, c29.y
mad r3.xyz, r3, v5, -r6
mad r7.x, c1.x, r3.x, r6.x
mad r7.y, c2.x, r3.y, r6.y
mad r7.z, c3.x, r3.z, r6.z
add r3.xyz, -r7, c33.x
mul r3.xyz, r4, r3
mul r3.xyz, r5.w, r3
mad r3.xyz, r3, c35.w, r7
add r4.xyz, -r3, c33.x
nrm r6.xyz, v4
dp3_sat r0.z, c12, r6
pow r1.w, r0.z, c27.y
mul r6.xyz, r1.w, c16
mul r5.xyz, r5.y, r6
mul r5.xyz, r5.w, r5
mul r5.xyz, r5, c26
mul r4.xyz, r4, r5
mul r4.xyz, r4, c29.x
mad r3.xyz, r4, c35.w, r3
mov r0.w, c33.z
mov r2.xy, c7
add r0.xyz, r0.xyw, r2
dp3 r2.x, r0, c17
dp3 r2.y, r0, c18
dp3 r2.z, r0, c19
nrm r0.xyz, r2
dp3 r0.x, r0, r1
mad r0.x, |r0.x|, c33.w, -c33.z
pow r1.x, r0.x, c28.x
mul r0.xyz, r1.x, c8
mul r0.xyz, r5.w, r0
mad r0.xyz, r0, c31, r3
add r0.w, c33.x, -v3.z
mul r1.xyz, r0.w, c30
mad r0.xyz, r0, v3.z, r1
add r1.xyz, r0, c23.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
