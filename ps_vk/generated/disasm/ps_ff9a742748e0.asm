; PS_ff9a742748e0  sha1_dxvk=ff9a742748e0c9f1a5da46cb281bb7c2d417cb27  bytes=1956  instrs=37
; used_by: IDI_TUNNEL_FX.tunnel.p0
; ctab_consts: 6  max_c=c10  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'LIGHTMAP_SAMPLER')]
; preshader: nin=2 nlit=0 nins=8 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul']
; fp16_audit: tier=fp32_only safe=5/37 (13.5%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c9, 0, 0.2, 0.833333, 1
def c10, 0.3, 0.7, 1.5, 1.7
dcl v0.xyz
dcl t0
dcl t1.xyz
dcl_2d s0
dcl_2d s1
mul r0.xyz, t1.y, c1
mad r0.xyz, c0, t1.x, r0
mad r0.xyz, c2, t1.z, r0
nrm r1.xyz, r0
dp3 r0.x, r1, c8
add r0.x, r0.x, c9.y
mul r0.y, r0.x, c9.z
mad_sat r0.x, r0.x, c9.z, c9.w
max r1.x, r0.y, c9.x
mad r0.x, r0.x, c10.x, c10.y
mul r0.xyz, r0.x, c6
mad r1.xyz, c5, r1.x, r0
mad r0.xyz, r0, c10.z, r1
mov r1.xy, t0
mov r1.z, c9.x
mov r1.w, c4.x
mov r2.zw, r1
mov r2.x, t0.z
mov r2.y, t0.w
texldb r1, r1, s0
texldb r2, r2, s1
mul r0.xyz, r0, r1
mul r1.xyz, r1, r2
mul r3.w, r1.w, v0.y
mul r1.xyz, r1, c10.w
mad r0.xyz, r2.w, r0, r1
mad r0.w, r2.w, v0.z, -r2.w
add r0.w, r0.w, c9.w
add r1.x, -r0.w, c9.w
mul r1.xyz, r1.x, c7
mad r0.xyz, r0, r0.w, r1
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul r3.xyz, r0, r2
mov oC0, r3
