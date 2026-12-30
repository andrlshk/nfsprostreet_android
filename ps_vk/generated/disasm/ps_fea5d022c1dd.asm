; PS_fea5d022c1dd  sha1_dxvk=fea5d022c1dd5eb087772a8c74c9b7202c266e43  bytes=4976  instrs=141
; used_by: IDI_WORLDENVIROMAP_FX.worldenviromap.p0
; ctab_consts: 8  max_c=c21  samplers=[(3, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (4, 'MISCMAP1_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (2, 'REFLECTION_SAMPLER'), (5, 'SHADOWMAP_SAMPLER')]
; preshader: nin=4 nlit=32 nins=20 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul', 'mul', 'mul', 'add', 'mul', 'add', 'frc', 'mul', 'add', 'cos', 'sin', 'mov', 'mov']
; fp16_audit: tier=fp32_only safe=40/141 (28.4%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[5]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c14, 1, 0, -0.75, -0.5
def c15, -2, 3.14159, 0.159155, 1
def c16, 0.31831, 0.5, 0.1, 0.111111
def c17, -0.0187293, 0.074261, -0.212114, 1.57073
def c18, 10, 0.2, 0.833333, 1
def c19, 0.3, 0.7, 1.5, 6
def c20, 0.75, 0.25, 0, 0
def c21, -1, 0, 1, 0.5
dcl_color v0.yz
dcl_texcoord v1
dcl_texcoord1 v2.xyz
dcl_texcoord2 v3
dcl_texcoord3 v4
dcl_texcoord4 v5
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dcl_2d s4
dcl_2d s5
mul r0.xyz, c14.xxyw, v1.xyxw
mov r0.w, c8.x
texldb r1, r0, s0
texldb r0, r0, s1
mul oC0.w, r1.w, v0.y
texld r2, v1.zwzw, s3
mul r1.xyz, r1, r2.x
add r0.xyz, r0, c14.w
add r0.xyz, r0, r0
nrm r2.xyz, v4
nrm r3.xyz, v2
mul r4.xyz, r2.yzxw, r3.zxyw
mad r4.xyz, r3.yzxw, r2.zxyw, -r4
mul r4.xyz, r4, v4.w
mul r4.xyz, r0.y, r4
mad r0.xyw, r0.x, r2.xyz, r4.xyz
mad r0.xyz, r0.z, r3, r0.xyw
mul r2.xyz, r0.y, c5
mad r0.xyw, c4.xyz, r0.x, r2.xyz
mad r0.xyz, c6, r0.z, r0.xyw
nrm r2.xyz, r0
nrm r0.xyz, v3
dp3 r0.w, -r0, r2
add r0.w, r0.w, r0.w
mad r3.xyz, r2, -r0.w, -r0
dp3_sat r0.x, r2, r0
dp3 r0.y, r2, c2
mad r0.z, |r3.z|, c17.x, c17.y
mad r0.z, r0.z, |r3.z|, c17.z
mad r0.z, r0.z, |r3.z|, c17.w
add r0.w, -|r3.z|, c14.x
rsq r0.w, r0.w
rcp r0.w, r0.w
mul r0.z, r0.z, r0.w
mad r0.w, r0.z, c15.x, c15.y
cmp r1.w, r3.z, c14.y, c14.x
mad r0.z, r0.w, r1.w, r0.z
mad r0.z, r0.z, c16.x, c16.y
mad r0.w, r0.z, -c15.x, -c15.w
dp2add r1.w, r3, r3, c14.y
rsq r1.w, r1.w
mul r2.xy, r3, r1.w
mov r3.z, -c0.x
mov r3.xw, c1.x
dp2add r1.w, r3.zwzw, r2, c14.y
mov r3.y, c0.x
dp2add r2.x, r3, r2, c14.y
mad r2.y, |r2.x|, c17.x, c17.y
mad r2.y, r2.y, |r2.x|, c17.z
mad r2.y, r2.y, |r2.x|, c17.w
add r2.z, -|r2.x|, c14.x
cmp r2.x, r2.x, c14.y, c14.x
rsq r2.z, r2.z
rcp r2.z, r2.z
mul r2.y, r2.y, r2.z
mad r2.z, r2.y, c15.x, c15.y
mad r2.x, r2.z, r2.x, r2.y
mul r2.y, r2.x, c15.z
mad r2.x, r2.x, -c15.z, c15.w
cmp r0.z, r1.w, r2.y, r2.x
texld r2, r0.zwzw, s4
mad r0.z, r0.y, -c14.w, -c14.w
mad r0.z, r2.w, c19.w, r0.z
add r0.x, -r0.x, c14.x
mul r0.w, r0.x, r0.x
mul r0.w, r0.w, r0.w
mul r0.x, r0.x, r0.w
mad r0.x, r0.x, c20.x, c20.y
mul r0.x, r0.z, r0.x
mad r3, v1.xyx, c14.xxy, c14.yyyz
texldb r3, r3, s2
mul r2.xyz, r2, r3
mul r0.xzw, r0.x, r2.xyyz
mov_sat r1.w, r0.y
add r0.y, r0.y, c18.y
max r2.x, c16.z, r1.w
add r1.w, -r2.x, c14.x
add r2.x, r2.x, -c16.z
rcp r2.y, v5.w
mad r2.z, v5.z, r2.y, -c13.x
mad r1.w, c13.y, -r1.w, r2.z
mov r3, c21
mad r4, c12.w, r3.yzyx, r3.wywy
mul r2.zw, -c14.w, v5.xyxy
mul r5.x, r2.y, r2.z
mad r5.y, r2.w, -r2.y, -c14.w
add r4, r4, r5.xyxy
add r5.xw, r5.xyzy, |c14.wyzy|
texld r6, r4, s5
mov r6.z, r6.x
texld r4, r4.zwzw, s5
mov r6.w, r4.x
mad r3, c12.w, r3.xyzy, r3.yzyz
mad r4.xy, r2.zwzw, r2.y, -c14.w
mad r5.z, r2.z, r2.y, -c14.w
mov r4.w, -r4.y
add r2.yz, r3.xxyw, r4.xxw
add r3.xy, r3.zwzw, r4.xwzw
texld r7, r2.yzzw, s5
mov r6.x, r7.x
texld r3, r3, s5
mov r6.y, r3.x
add r3, -r1.w, r6
cmp r3, r3, c14.x, c14.y
dp4 r2.y, r3, r3
add r4.z, -r4.y, c14.x
texld r3, r4.xzzw, s5
add r2.z, -r1.w, r3.x
cmp r2.z, r2.z, c14.x, c14.y
add r2.y, r2.y, r2.z
add r2.zw, r5.xyzy, c3.x
texld r3, r2.zwzw, s5
add r2.zw, r5.xyxw, -c3.x
texld r4, r5.xwzw, s5
mov r3.yz, r4.x
texld r4, r2.zwzw, s5
mov r3.w, r4.x
add r3, -r1.w, r3
cmp r3, r3, c14.x, c14.y
dp4 r1.w, r3, r3
add r1.w, r2.y, r1.w
mad r1.w, r1.w, c16.w, v3.w
mul_sat r2.x, r2.x, c18.x
mul_sat r1.w, r1.w, r2.x
mul r2.x, r0.y, c18.z
mad_sat r0.y, r0.y, c18.z, c18.w
max r3.x, r2.x, c14.y
mul r1.w, r1.w, r3.x
mad r0.y, r0.y, c19.x, c19.y
mul r2.xyz, r0.y, c10
mad r3.xyz, c9, r1.w, r2
mad r2.xyz, r2, c19.z, r3
mad r0.xyz, r1, r2, r0.xzw
add r0.w, c14.x, -v0.z
mul r1.xyz, r0.w, c11
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c7.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
