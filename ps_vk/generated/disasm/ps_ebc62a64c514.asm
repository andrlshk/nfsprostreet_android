; PS_ebc62a64c514  sha1_dxvk=ebc62a64c514c8eaa8a036e4f23f25ddce914875  bytes=2836  instrs=67
; used_by: IDI_WORLDNORMALMAP_FX.worldnormalmap.p0
; ctab_consts: 8  max_c=c14  samplers=[(3, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (1, 'NORMALMAP_SAMPLER'), (4, 'SHADOWMAP_SAMPLER'), (2, 'SPECULAR_SAMPLER')]
; preshader: nin=3 nlit=0 nins=9 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul', 'mul']
; fp16_audit: tier=fp32_only safe=27/67 (40.3%) pp_dst=0 reasons=['shadow_R32F_samplers:[4]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c12, 1, 0, -0.75, -0.5
def c13, 0.1, 0.2, 0.833333, 1
def c14, 0.3, 0.7, 1.5, 0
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
mul r0.xyz, c12.xxyw, v1.xyxw
mov r0.w, c6.x
texldb r1, r0, s0
texldb r0, r0, s1
mul oC0.w, r1.w, v0.y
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
dp3 r0.x, v3, v3
rsq r0.x, r0.x
mad r0.xyz, v3, r0.x, c3
nrm r3.xyz, r0
dp3_sat r0.x, r3, r2
dp3 r0.y, r2, c3
pow r1.w, r0.x, c9.x
mad r2, v1.xyx, c12.xxy, c12.yyyz
texldb r2, r2, s2
mul r0.xzw, r2.xyyz, c4.xyyz
mul r0.xzw, r1.w, r0
mov_sat r1.w, r0.y
add r0.y, r0.y, c13.y
max r2.x, c13.x, r1.w
add r1.w, -r2.x, c12.x
rcp r2.x, v5.w
mad r2.y, v5.z, r2.x, -c11.x
mad r1.w, c11.y, -r1.w, r2.y
mul r2.yz, -c12.w, v5.xxyw
mad r2.xy, r2.yzzw, r2.x, -c12.w
add r2.z, -r2.y, c12.x
texld r2, r2.xzzw, s4
add r1.w, -r1.w, r2.x
cmp r1.w, r1.w, c12.x, c12.y
add r1.w, r1.w, v3.w
mul r2.x, r0.y, c13.z
mad_sat r0.y, r0.y, c13.z, c13.w
max r3.x, r2.x, c12.y
mul r2.x, r1.w, r3.x
mad r0.y, r0.y, c14.x, c14.y
mul r2.yzw, r0.y, c8.xxyz
mad r3.xyz, c7, r2.x, r2.yzw
mad r2.xyz, r2.yzw, c14.z, r3
texld r3, v1.zwzw, s3
mul r1.xyz, r1, r3.x
mad r3.yzw, r1.xxyz, -r2.xxyz, c12.x
mul r1.xyz, r2, r1
mul r0.xyz, r0.xzw, r3.yzw
mul r0.xyz, r1.w, r0
mad r0.xyz, r0, r3.x, r1
add r0.w, c12.x, -v0.z
mul r1.xyz, r0.w, c10
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c5.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
