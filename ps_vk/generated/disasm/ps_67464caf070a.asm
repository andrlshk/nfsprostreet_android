; PS_67464caf070a  sha1_dxvk=67464caf070a94df2651aa68bd59f7bf190b837c  bytes=2636  instrs=62
; used_by: IDI_WORLDREFLECT_FX.dryroad.p0, IDI_WORLDREFLECT_FX.raining_on_road.p0
; ctab_consts: 4  max_c=c11  samplers=[(0, 'DIFFUSE_SAMPLER'), (3, 'HEADLIGHT_SAMPLER'), (1, 'MISCMAP1_SAMPLER'), (2, 'NORMALMAP_SAMPLER')]
; preshader: nin=3 nlit=16 nins=9 ops=['add', 'mul', 'mul', 'mul', 'neg', 'mul', 'mul', 'mul', 'add']
; fp16_audit: tier=fp32_only safe=9/62 (14.5%) pp_dst=42 reasons=['shadow_or_fp32_cmp', 'texcoord_math', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_2_0
def c7, -0.5, 0.5, 0.85, 0.588235
def c8, 1, 0.00425532, 7.7, 3.7
def c9, 0.07, 0.5, 0.4, 0.2
def c10, 1.5, 0.0721, 0.7154, 0.2125
def c11, 0, -1.8, 1.8, 0
dcl v0
dcl t0.xy
dcl t1
dcl t2
dcl t3.xyz
dcl t4.xyz
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
texld_pp r0, t0, s2
mov r1.xy, c6
mov r1.z, c0.x
add r1.xyz, r1, -t3
dp3 r0.w, r1, r1
rsq r0.w, r0.w
rcp r1.w, r0.w
mul r1.xyz, r1, r0.w
mad_sat r0.w, r1.w, -c8.y, c8.x
mul r0.w, r0.w, r0.w
mul_pp r0.w, r0.w, c8.z
dp3_sat r1.w, r1, -c4
pow_pp r2.w, r1.w, c8.w
mul_pp r0.w, r0.w, r2.w
mov_pp r2.xyz, t2
mul_pp r3.xyz, r2.yzxw, t4.zxyw
mad_pp r2.xyz, t4.yzxw, r2.zxyw, -r3
mul_pp r2.xyz, r2, t2.w
add_pp r0.xyz, r0, c7.x
add_pp r0.xyz, r0, r0
mul_pp r2.xyz, r2, r0.y
mad_pp r2.xyz, t2, r0.x, r2
mad_pp r0.xyz, t4, r0.z, r2
dp3_sat r1.w, r1, r0
add r1.w, r1.w, c9.x
mul r0.w, r0.w, r1.w
dp3 r1.w, r1, c5
dp3 r1.x, r1, -c2
add r1.y, r1.w, c7.z
mul_pp r2.y, r1.y, c7.w
add r1.x, r1.x, c8.x
mul_pp r2.x, r1.x, c7.y
mad_pp r1.x, r0.x, c7.y, t1.x
rcp r0.x, t1.w
mov_pp r1.y, t1.y
mul_pp r1.xy, r1, r0.x
texld r2, r2, s3
texld_pp r1, r1, s1
texld_pp r3, t0, s0
mul_pp r2.xyz, r0.w, r2
abs_pp r2.w, r0.z
mul_pp r0.x, r0.y, r2.w
pow_pp r0.y, r2.w, c9.w
mad_pp r4.xyz, v0, c9.y, c9.z
mad_pp r4.xyz, r0.x, r4, v0
mad_pp r0.xyz, r0.y, r2, r4
add_pp r0.w, r3.w, c9.z
mul_pp r0.w, r1.w, r0.w
mad_pp r0.xyz, r0.w, c10.x, r0
dp3_pp r0.w, c10.wzyx, r0
max_pp r1.w, r0.w, c11.x
rcp r0.w, r0.w
add_pp r2.x, r1.w, c11.y
cmp_pp r1.w, r2.x, c11.z, r1.w
mul_pp r0.w, r0.w, r1.w
mul_pp r0.xyz, r0, r0.w
mul_pp r0.w, v0.w, c3.x
mul_pp r0.w, r3.w, r0.w
mul_pp r1.xyz, r1, r0.w
mad_pp r0.xyz, r0, r3, r1
mov_pp r0.w, c8.x
mov_pp oC0, r0
