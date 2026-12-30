; PS_b437771d9e76  sha1_dxvk=b437771d9e76c1008d4bd1ad12306f69bd2a71ee  bytes=1456  instrs=25
; used_by: IDI_ALWAYSFACING_FX.lowlod.p0, IDI_ALWAYSFACING_FX.grasscard.p0
; ctab_consts: 4  max_c=c8  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=2 nlit=12 nins=5 ops=['mul', 'log2', 'mul', 'exp2', 'mul']
; fp16_audit: tier=mixed_fp16_fp32 safe=14/25 (56.0%) pp_dst=0 reasons=['transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_3_0
def c6, 1, 0, 1.2, 1.5
def c7, 0.6, 0.3, 0.4, 2.6
def c8, 1.32193, 0, 0, 0
dcl_texcoord v0
dcl_texcoord1 v1.x
dcl_2d s0
mul r0.xy, c6.zwzw, v0.zwzw
mov_sat r0.x, r0.x
pow r1.x, r0.y, c8.x
mad r0.x, r0.x, c7.x, c7.y
mul r0.x, r0.x, c0.x
mov r2.xyz, c5
mad r0.xyz, r2, r0.x, c1
mul r2.xyz, c6.xxyw, v0.xyxw
mov r2.w, c3.x
texldb r2, r2, s0
mul r0.xyz, r0, r2
mov oC0.w, r2.w
mul r0.xyz, r0, c7.z
mul r1.yzw, r0.xxyz, r0.xxyz
mad r0.xyz, r0, -r1.yzw, r0
mul r0.xyz, r0, c7.w
mul r0.xyz, r1.x, r0
add r0.w, c6.x, -v1.x
mul r1.xyz, r0.w, c4
mad r0.xyz, r0, v1.x, r1
add r1.xyz, r0, c2.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
