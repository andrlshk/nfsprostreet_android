; PS_fef838f6a7f9  sha1_dxvk=fef838f6a7f9cbdeca574ca422d4fd1ba7d01646  bytes=4616  instrs=136
; used_by: IDI_UCAP_FX.main.p0
; ctab_consts: 9  max_c=c39  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'SPECULARMAP_SAMPLER')]
; preshader: nin=6 nlit=40 nins=7 ops=['add', 'mul', 'mul', 'add', 'mul', 'mul', 'add']
; fp16_audit: tier=mixed_fp16_fp32 safe=73/136 (53.7%) pp_dst=118 reasons=['shadow_or_fp32_cmp', 'transcendental_or_rcp:exp', 'transcendental_or_rcp:log', 'transcendental_or_rcp:pow']

ps_3_0
def c32, 1, 0, 0.25, 0.5
def c33, 0.5, -0.25, -0.75, -0.125
def c34, 0.5, 0.5625, 2, -1
def c35, 0.5, 0.625, -0.625, -0.0625
def c36, 2.2, 1.5, 0.1, 10
def c37, 0.2125, 0.7154, 0.0721, 40
def c38, 0.3, 0.7, 10, 1
def c39, 0.588235, 0, 0, 0
dcl_texcoord v0.xy
dcl_texcoord1 v1.xyz
dcl_texcoord2 v2.xyz
dcl_texcoord3 v3.xyz
dcl_2d s0
dcl_2d s1
add r0.xy, c35.zwzw, v0.y
mad_pp r0.z, r0.x, c34.x, c34.y
cmp_pp r0.x, r0.x, r0.z, r0.y
mul_pp r0.yz, c33.x, v0.xxyw
add r1, c33.yzw, v0.xxxy
cmp_pp r0.x, r1.w, r0.x, r0.z
mad_pp r0.z, r1.y, c35.x, c35.y
cmp_pp r0.z, r1.y, r0.z, r1.z
cmp_pp r0.y, r1.x, r0.z, r0.y
mad_pp r0.z, r0.x, c35.x, c35.y
texld r0, r0.yzzw, s0
mad_pp r0, r0, c34.z, c34.w
dp4_pp r1.w, c16, r0
cmp r1.x, r1.x, c32.x, c32.y
add r2.x, -c33.z, -v0.x
cmp r2.x, r2.x, c32.x, c32.y
mul r1.x, r1.x, r2.x
add r2.x, -c0.x, v0.y
cmp r2.x, r2.x, c32.x, c32.y
mul r1.x, r1.x, r2.x
add r2.x, c1.x, -v0.y
cmp r2.x, r2.x, c32.x, c32.y
mul r1.x, r1.x, r2.x
dp4_pp r1.y, c6, r0
dp4_pp r1.z, c11, r0
mov_pp r0.xy, c32.zyzw
add_pp r0.xy, -r0, v0
mad_pp r0.zw, r0.xyxy, c32.xyxw, c32.xywz
texld r2, r0.zwzw, s0
mad_pp r2, r2, c34.z, c34.w
dp4_pp r0.z, c19, r2
mad_pp r3.xy, r0, c32.xwzw, c32.wyzw
texld r3, r3, s0
mad_pp r3, r3, c34.z, c34.w
dp4_pp r0.w, c20, r3
mul_pp r4.xy, r0, |c34.wxzw|
texld r4, r4, s0
mad_pp r4, r4, c34.z, c34.w
dp4_pp r5.x, c18, r4
mad_pp r0.xy, r0, c32.xwzw, c32.yzzw
texld r6, r0, s0
mad_pp r6, r6, c34.z, c34.w
dp4_pp r0.x, c17, r6
add_pp r0.x, r1.w, r0.x
add_pp r0.x, r5.x, r0.x
add_pp r0.x, r0.z, r0.x
add_pp r0.z, r0.w, r0.x
dp4_pp r0.w, c7, r6
add_pp r0.w, r1.y, r0.w
dp4_pp r5.x, c8, r4
add_pp r0.w, r0.w, r5.x
dp4_pp r5.x, c12, r6
add_pp r5.x, r1.z, r5.x
dp4_pp r4.x, c13, r4
add_pp r4.x, r5.x, r4.x
dp4_pp r4.y, c9, r2
add_pp r0.w, r0.w, r4.y
dp4_pp r2.x, c14, r2
add_pp r2.x, r4.x, r2.x
dp4_pp r2.y, c10, r3
add_pp r0.x, r0.w, r2.y
dp4_pp r0.w, c15, r3
add_pp r0.y, r2.x, r0.w
cmp_pp_sat r0.xyz, -r1.x, r1.yzw, r0
mov_pp r0.xyz, r0
log_pp r1.x, r0.x
log_pp r1.y, r0.y
log_pp r1.z, r0.z
mul_pp r0.xyz, r1, c36.x
exp_pp r1.x, r0.x
exp_pp r1.y, r0.y
exp_pp r1.z, r0.z
mul_pp r0.xyz, r1, c2
nrm_pp r1.xyz, v3
dp3_pp_sat r0.w, c23, r1
dp3_pp_sat r1.w, c21, r1
pow_pp r2.x, r1.w, c36.y
dp3_pp_sat r1.x, c22, r1
mul_pp r1.x, r1.x, r1.x
mul_pp r1.xyz, r1.x, c26
texld_pp r3, v0, s1
mul_pp r1.xyz, r1, r3.z
mad_pp r1.xyz, c25, r2.x, r1
mad_pp r1.xyz, c27, r0.w, r1
mad_pp r0.w, r3.w, c38.x, c38.y
mul_pp r2.xyz, r1, c36.z
dp3_pp r1.w, c37, r2
mad_pp r1.xyz, r1, c36.z, -r1.w
mad_pp r1.xyz, c31.x, r1, r1.w
mul_pp r1.xyz, r1, v2
mul_pp r1.xyz, r0, r1
mul_pp r1.xyz, r3.x, r1
mul_pp r1.xyz, r1, c36.w
nrm_pp r2.xyz, v1
dp3_pp_sat r1.w, c24, r2
dp3_pp_sat r2.x, c21, r2
pow_pp r3.z, r2.x, c29.y
mul_pp r2.xyz, r3.z, c3
mul_pp r2.xyz, r3.w, r2
mul_pp r2.xyz, r3.x, r2
mul_pp r2.xyz, r3.y, r2
mad_pp r1.xyz, r1, r0.w, r2
pow_pp r0.w, r1.w, c29.y
mul_pp r2.xyz, r0.w, c4
mul_pp r2.xyz, r3.w, r2
mul_pp r2.xyz, r3.x, r2
mul_pp r2.xyz, r3.y, r2
mad_pp r1.xyz, r2, r3.x, r1
mul_pp r2.xyz, r0, r3.x
add r0.w, c33.x, -v0.y
add_pp r3.y, -r3.y, -c34.w
mov_pp r3.z, c32.y
cmp_pp r3.yz, r0.w, r3, r3.xzyw
max_pp r0.w, r3.z, c32.y
min_pp r1.w, c36.z, r0.w
mad_pp r0.w, r1.w, -c38.z, c38.w
add_pp r2.w, -r3.y, -c34.w
mul_pp r0.w, r0.w, r2.w
mul_pp r2.xyz, r2, c29.z
mad_pp r1.xyz, r1, r0.w, r2
mul_pp r2.xyz, r0, c28
mad_pp r1.xyz, r3.y, r2, r1
mul_pp r0.w, r1.w, c37.w
mul_pp r0.xyz, r0, c5
mul_pp r0.xyz, r3.x, r0
mad_pp r0.xyz, r0.w, r0, r1
dp3_pp r0.w, c37, r0
lrp_pp r1.xyz, c30.y, r0, r0.w
log_pp r0.x, r1.x
log_pp r0.y, r1.y
log_pp r0.z, r1.z
mul_pp r0.xyz, r0, c39.x
exp_pp oC0.x, r0.x
exp_pp oC0.y, r0.y
exp_pp oC0.z, r0.z
mov_pp oC0.w, -c34.w
