; PS_b54bef3c69c5  sha1_dxvk=b54bef3c69c5fd5f50c611780e145db3b7922325  bytes=1660  instrs=40
; used_by: IDI_VISUALTREATMENT_FX.visualtreatment.p0
; ctab_consts: 4  max_c=c8  samplers=[(1, 'BLOOM_SAMPLER'), (0, 'DIFFUSE_SAMPLER')]
; preshader: nin=4 nlit=0 nins=5 ops=['rcp', 'mul', 'rcp', 'neg', 'add']
; fp16_audit: tier=fp32_only safe=8/40 (20.0%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:exp', 'transcendental_or_rcp:log', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_2_0
def c7, 0.01, 1.8, 1, 0.4
def c8, 0, 0, 0, 0
dcl t0.xy
dcl_2d s0
dcl_2d s1
texld r0, t0, s1
texld r1, t0, s0
add r0.w, t0.y, -c4.y
mov r2.w, c4.y
mad r2.y, r0.w, -c0.x, r2.w
mov r2.x, t0.x
add r2.xy, -r2, c4
dp2add r0.w, r2, r2, c8.x
rsq r0.w, r0.w
rcp r0.w, r0.w
min r2.x, c4.z, r0.w
add r0.w, -r2.x, c4.z
mov r2.z, c7.z
mad r2.x, r0.w, -c1.x, r2.z
mul r0.w, r0.w, c1.x
mov r3.xyz, c2
mad r2.xyz, r2.x, r3, c5
log r3.x, r0.x
log r3.y, r0.y
log r3.z, r0.z
mul r0.xyz, r3, c7.y
exp r3.x, r0.x
exp r3.y, r0.y
exp r3.z, r0.z
mul r0.xyz, r3, c6.x
add_sat r3.xyz, r0, r0
add r3.xyz, -r3, c7.z
add r4.xyz, -r1, c3.x
max r5.xyz, c7.x, r4
rcp r4.x, r5.x
rcp r4.y, r5.y
rcp r4.z, r5.z
mul_sat r4.xyz, r1, r4
add r4.xyz, -r4, c7.z
mad r3.xyz, r3, -r4, c7.z
mad r0.xyz, r0, c7.w, r3
mad r2.xyz, r2, c4.w, -r0
mad r2.xyz, r0.w, r2, r0
mad r1.xyz, r0.w, r0, r2
mov oC0, r1
