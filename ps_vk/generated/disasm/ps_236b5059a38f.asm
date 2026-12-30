; PS_236b5059a38f  sha1_dxvk=236b5059a38f01409d2c6134e8b189ac1e7aa2e5  bytes=1784  instrs=46
; used_by: IDI_UCAP_FX.main.p0
; ctab_consts: 3  max_c=c11  samplers=[(1, 'HEIGHTMAP_SAMPLER'), (0, 'SPECULARMAP_SAMPLER')]
; preshader: nin=3 nlit=0 nins=3 ops=['add', 'mul', 'mul']
; fp16_audit: tier=fp32_only safe=5/46 (10.9%) pp_dst=46 reasons=['transcendental_or_rcp:exp', 'transcendental_or_rcp:log', 'transcendental_or_rcp:pow']

ps_2_0
def c9, 2.2, 1.5, 0.1, 10
def c10, 0.2125, 0.7154, 0.0721, 0.588235
def c11, 0.3, 0.7, 1, 0
dcl t0.xy
dcl t1.xyz
dcl t2.xyz
dcl t3.xyz
dcl_2d s0
dcl_2d s1
texld_pp r0, t0, s1
texld_pp r1, t0, s0
log_pp r2.x, r0.x
log_pp r2.y, r0.y
log_pp r2.z, r0.z
mul_pp r0.xyz, r2, c9.x
exp_pp r2.x, r0.x
exp_pp r2.y, r0.y
exp_pp r2.z, r0.z
mul_pp r0.xyz, r2, c4
nrm_pp r2.xyz, t3
dp3_pp_sat r0.w, c0, r2
pow_pp r2.w, r0.w, c9.y
dp3_pp_sat r0.w, c1, r2
dp3_pp_sat r1.x, c2, r2
mul_pp r0.w, r0.w, r0.w
mad_pp r0.w, r1.z, r0.w, r2.w
add_pp r0.w, r1.x, r0.w
mul_pp r1.x, r0.w, c9.z
dp3_pp r1.x, c10, r1.x
mad_pp r0.w, r0.w, c9.z, -r1.x
mad_pp r0.w, c8.x, r0.w, r1.x
mul_pp r1.xyz, r0.w, t2
mul_pp r1.xyz, r0, r1
mul_pp r1.xyz, r1, c9.w
nrm_pp r2.xyz, t1
dp3_pp_sat r0.w, c0, r2
dp3_pp_sat r2.x, c3, r2
pow_pp r2.y, r0.w, c7.y
mul_pp r2.yzw, r2.y, c5.wzyx
mul_pp r2.yzw, r1.w, r2
mad_pp r0.w, r1.w, c11.x, c11.y
mad_pp r1.xyz, r1, r0.w, r2.wzyx
pow_pp r0.w, r2.x, c7.y
mul_pp r2.xyz, r0.w, c6
mad_pp r1.xyz, r2, r1.w, r1
mad_pp r0.xyz, r0, c7.z, r1
log_pp r1.x, r0.x
log_pp r1.y, r0.y
log_pp r1.z, r0.z
mul_pp r0.xyz, r1, c10.w
exp_pp r1.x, r0.x
exp_pp r1.y, r0.y
exp_pp r1.z, r0.z
mov_pp r1.w, c11.z
mov_pp oC0, r1
