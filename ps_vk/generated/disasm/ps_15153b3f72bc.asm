; PS_15153b3f72bc  sha1_dxvk=15153b3f72bc6258192ecc275a7d22fb038e283c  bytes=2844  instrs=69
; used_by: IDI_GLASSREFLECTSHADER_FX.glassreflect.p0
; ctab_consts: 4  max_c=c13  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'ENVIROMAP_SAMPLER'), (2, 'HEADLIGHT_SAMPLER')]
; preshader: nin=2 nlit=0 nins=16 ops=['mul', 'mul', 'mul', 'neg', 'mul', 'mul', 'mul', 'add', 'mul', 'mul', 'mul', 'neg', 'mul', 'mul', 'mul', 'add']
; fp16_audit: tier=fp32_only safe=5/69 (7.2%) pp_dst=29 reasons=['hdr_env_un_tonemap', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c11, 0.00425532, 1, 3.5, 5.7
def c12, -2.7, 2.7, 0.5, -0.4
def c13, 2.47, 0, 2, 0
dcl_color v0.xyz
dcl_texcoord v1.xy
dcl_texcoord1 v2.xyz
dcl_texcoord2 v3.xyz
dcl_texcoord3 v4.xyz
dcl_2d s0
dcl_cube s1
dcl_2d s2
add r0.xyz, c9, -v4
dp3 r0.w, r0, r0
rsq r0.w, r0.w
rcp r1.x, r0.w
mul r0.xyz, r0, r0.w
mad_sat r0.w, r1.x, -c11.x, c11.y
mul r0.w, r0.w, r0.w
mul_pp r0.w, r0.w, c11.z
dp3_sat r1.x, r0, -c7
pow_pp r2.x, r1.x, c11.w
mul_pp r0.w, r0.w, r2.x
min_pp r1.x, r0.w, c12.y
mul r1.yzw, c1.xxyz, v3.y
mad r1.yzw, c0.xxyz, v3.x, r1
mad_pp r1.yzw, c2.xxyz, v3.z, r1
dp3 r0.w, r0, r1.yzw
abs_sat r0.w, r0.w
mul r0.w, r1.x, r0.w
dp3 r1.x, r0, c10
dp3 r0.x, r0, -c5
add r0.y, -|r1.x|, c11.y
add r0.z, r1.x, c11.y
mul r1.x, r0.y, r0.y
mad_pp_sat r0.y, r0.y, r1.x, c12.w
mul_pp r0.y, r0.y, c13.x
mul r0.y, r0.w, r0.y
mul_pp r0.w, r0.z, c12.z
add r0.x, r0.x, c11.y
mul_pp r0.z, r0.x, c12.z
texld r2, r0.zwzw, s2
mul_pp r0.xyz, r0.y, r2
add r2.xyz, c8, -v4
dp3 r0.w, r2, r2
rsq r0.w, r0.w
rcp r1.x, r0.w
mul r2.xyz, r2, r0.w
mad_sat r0.w, r1.x, -c11.x, c11.y
mul r0.w, r0.w, r0.w
mul_pp r0.w, r0.w, c11.z
dp3_sat r1.x, r2, -c6
pow_pp r2.w, r1.x, c11.w
mul_pp r1.x, r0.w, r2.w
mad_pp r0.w, r2.w, r0.w, c12.x
cmp_pp r0.w, r0.w, c12.y, r1.x
dp3 r1.x, r2, r1.yzw
abs_sat r1.x, r1.x
mul r0.w, r0.w, r1.x
dp3 r1.x, r2, c10
dp3 r1.y, r2, -c3
add r1.z, -|r1.x|, c11.y
add r1.x, r1.x, c11.y
mul r1.w, r1.z, r1.z
mad_pp_sat r1.z, r1.z, r1.w, c12.w
mul_pp r1.z, r1.z, c13.x
mul r0.w, r0.w, r1.z
mul_pp r1.z, r1.x, c12.z
add r1.y, r1.y, c11.y
mul_pp r1.x, r1.y, c12.z
texld r1, r1.xzzw, s2
mad_pp r0.xyz, r0.w, r1, r0
max_pp r1.xyz, r0, c13.y
min_pp r0.xyz, r1, c13.z
add_pp r0.xyz, r0, v0
texld_pp r1, v1, s0
mul_pp r1.xyz, r0, r1
texld_pp r0, v2, s1
mov_pp_sat r2.x, r1.w
add_pp r0, -r1, r0
mad_pp oC0, r2.x, r0, r1
