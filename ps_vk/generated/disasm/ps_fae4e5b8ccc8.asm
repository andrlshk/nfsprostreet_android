; PS_fae4e5b8ccc8  sha1_dxvk=fae4e5b8ccc881850a08143ae9a30eef458b3098  bytes=2056  instrs=42
; used_by: IDI_GLASSREFLECTSHADER_FX.glassreflect.p0
; ctab_consts: 4  max_c=c9  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'ENVIROMAP_SAMPLER'), (2, 'HEADLIGHT_SAMPLER')]
; preshader: nin=2 nlit=0 nins=8 ops=['mul', 'mul', 'mul', 'neg', 'mul', 'mul', 'mul', 'add']
; fp16_audit: tier=fp32_only safe=2/42 (4.8%) pp_dst=20 reasons=['hdr_env_un_tonemap', 'shadow_or_fp32_cmp', 'texcoord_math', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_2_0
def c7, 0.00425532, 1, 3.5, 5.7
def c8, -2.7, 2.7, 0.5, -0.4
def c9, 2.47, 0, 2, 0
dcl v0.xyz
dcl t0.xy
dcl t1.xyz
dcl t2.xyz
dcl t3.xyz
dcl_2d s0
dcl_cube s1
dcl_2d s2
add r0.xyz, -t3, c5
dp3 r0.w, r0, r0
rsq r0.w, r0.w
rcp r1.w, r0.w
mul r0.xyz, r0, r0.w
mad_sat r0.w, r1.w, -c7.x, c7.y
mul r0.w, r0.w, r0.w
mul_pp r0.w, r0.w, c7.z
dp3_sat r1.x, r0, -c3
pow_pp r2.w, r1.x, c7.w
mul_pp r1.x, r0.w, r2.w
mad_pp r0.w, r2.w, r0.w, c8.x
cmp_pp r0.w, r0.w, c8.y, r1.x
mul r1.xyz, t2.y, c1
mad r1.xyz, c0, t2.x, r1
mad_pp r1.xyz, c2, t2.z, r1
dp3 r1.x, r0, r1
abs_sat r1.x, r1.x
mul r0.w, r0.w, r1.x
dp3 r1.x, r0, c4
dp3 r0.x, r0, -c6
abs r0.y, r1.x
add r0.z, r1.x, c7.y
add r0.y, -r0.y, c7.y
mul r1.x, r0.y, r0.y
mad_pp_sat r0.y, r0.y, r1.x, c8.w
mul_pp r0.y, r0.y, c9.x
mul r0.y, r0.w, r0.y
mul_pp r1.y, r0.z, c8.z
add r0.x, r0.x, c7.y
mul_pp r1.x, r0.x, c8.z
texld r1, r1, s2
texld_pp r2, t0, s0
texld_pp r3, t1, s1
mul_pp r0.xyz, r0.y, r1
max_pp r1.xyz, r0, c9.y
min_pp r0.xyz, r1, c9.z
add_pp r0.xyz, r0, v0
mul_pp r2.xyz, r2, r0
mov_pp_sat r0.x, r2.w
lrp_pp r1, r0.x, r3, r2
mov_pp oC0, r1
