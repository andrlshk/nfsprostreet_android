; PS_2257c49c354a  sha1_dxvk=2257c49c354ab3b68500de07cb6cee759561af02  bytes=4192  instrs=104
; used_by: IDI_WORLDENVIROMAP_FX.worldenviromap.p0
; ctab_consts: 7  max_c=c17  samplers=[(3, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (4, 'MISCMAP1_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (2, 'REFLECTION_SAMPLER'), (5, 'SHADOWMAP_SAMPLER')]
; preshader: nin=3 nlit=28 nins=19 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul', 'mul', 'add', 'mul', 'add', 'frc', 'mul', 'add', 'cos', 'sin', 'mov', 'mov']
; fp16_audit: tier=fp32_only safe=39/104 (37.5%) pp_dst=0 reasons=['hdr_env_un_tonemap', 'shadow_R32F_samplers:[5]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c12, 1, 0, -0.75, -0.5
def c13, -2, 3.14159, 0.159155, 1
def c14, 0.31831, 0.5, 0.1, 0.2
def c15, -0.0187293, 0.074261, -0.212114, 1.57073
def c16, 0.833333, 1, 0.3, 0.7
def c17, 1.5, 0.75, 0.25, 6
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
mul r0.xyz, c12.xxyw, v1.xyxw
mov r0.w, c7.x
texldb r1, r0, s0
texldb r0, r0, s1
mul oC0.w, r1.w, v0.y
texld r2, v1.zwzw, s3
mul r1.xyz, r1, r2.x
add r0.xyz, r0, c12.w
add r0.xyz, r0, r0
nrm r2.xyz, v4
nrm r3.xyz, v2
mul r4.xyz, r2.yzxw, r3.zxyw
mad r4.xyz, r3.yzxw, r2.zxyw, -r4
mul r4.xyz, r4, v4.w
mul r4.xyz, r0.y, r4
mad r0.xyw, r0.x, r2.xyz, r4.xyz
mad r0.xyz, r0.z, r3, r0.xyw
mul r2.xyz, r0.y, c1
mad r0.xyw, c0.xyz, r0.x, r2.xyz
mad r0.xyz, c2, r0.z, r0.xyw
nrm r2.xyz, r0
nrm r0.xyz, v3
dp3 r0.w, -r0, r2
add r0.w, r0.w, r0.w
mad r3.xyz, r2, -r0.w, -r0
dp3_sat r0.x, r2, r0
dp3 r0.y, r2, c5
mad r0.z, |r3.z|, c15.x, c15.y
mad r0.z, r0.z, |r3.z|, c15.z
mad r0.z, r0.z, |r3.z|, c15.w
add r0.w, -|r3.z|, c12.x
rsq r0.w, r0.w
rcp r0.w, r0.w
mul r0.z, r0.z, r0.w
mad r0.w, r0.z, c13.x, c13.y
cmp r1.w, r3.z, c12.y, c12.x
mad r0.z, r0.w, r1.w, r0.z
mad r0.z, r0.z, c14.x, c14.y
mad r0.w, r0.z, -c13.x, -c13.w
dp2add r1.w, r3, r3, c12.y
rsq r1.w, r1.w
mul r2.xy, r3, r1.w
mov r3.z, -c3.x
mov r3.xw, c4.x
dp2add r1.w, r3.zwzw, r2, c12.y
mov r3.y, c3.x
dp2add r2.x, r3, r2, c12.y
mad r2.y, |r2.x|, c15.x, c15.y
mad r2.y, r2.y, |r2.x|, c15.z
mad r2.y, r2.y, |r2.x|, c15.w
add r2.z, -|r2.x|, c12.x
cmp r2.x, r2.x, c12.y, c12.x
rsq r2.z, r2.z
rcp r2.z, r2.z
mul r2.y, r2.y, r2.z
mad r2.z, r2.y, c13.x, c13.y
mad r2.x, r2.z, r2.x, r2.y
mul r2.y, r2.x, c13.z
mad r2.x, r2.x, -c13.z, c13.w
cmp r0.z, r1.w, r2.y, r2.x
texld r2, r0.zwzw, s4
mad r0.z, r0.y, -c12.w, -c12.w
mad r0.z, r2.w, c17.w, r0.z
add r0.x, -r0.x, c12.x
mul r0.w, r0.x, r0.x
mul r0.w, r0.w, r0.w
mul r0.x, r0.x, r0.w
mad r0.x, r0.x, c17.y, c17.z
mul r0.x, r0.z, r0.x
mad r3, v1.xyx, c12.xxy, c12.yyyz
texldb r3, r3, s2
mul r2.xyz, r2, r3
mul r0.xzw, r0.x, r2.xyyz
mov_sat r1.w, r0.y
add r0.y, r0.y, c14.w
max r2.x, c14.z, r1.w
add r1.w, -r2.x, c12.x
rcp r2.x, v5.w
mad r2.y, v5.z, r2.x, -c11.x
mad r1.w, c11.y, -r1.w, r2.y
mul r2.yz, -c12.w, v5.xxyw
mad r2.xy, r2.yzzw, r2.x, -c12.w
add r2.z, -r2.y, c12.x
texld r2, r2.xzzw, s5
add r1.w, -r1.w, r2.x
cmp r1.w, r1.w, c12.x, c12.y
add r1.w, r1.w, v3.w
mul r2.x, r0.y, c16.x
mad_sat r0.y, r0.y, c16.x, c16.y
max r3.x, r2.x, c12.y
mul r1.w, r1.w, r3.x
mad r0.y, r0.y, c16.z, c16.w
mul r2.xyz, r0.y, c9
mad r3.xyz, c8, r1.w, r2
mad r2.xyz, r2, c17.x, r3
mad r0.xyz, r1, r2, r0.xzw
add r0.w, c12.x, -v0.z
mul r1.xyz, r0.w, c10
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c6.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
