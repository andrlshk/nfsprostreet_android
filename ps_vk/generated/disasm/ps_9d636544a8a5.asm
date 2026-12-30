; PS_9d636544a8a5  sha1_dxvk=9d636544a8a53d6c1ca1b19c1da21558f2724ffd  bytes=2336  instrs=51
; used_by: IDI_TUNNEL_FX.tunnel.p0
; ctab_consts: 7  max_c=c12  samplers=[(1, 'DIFFUSE_SAMPLER'), (2, 'LIGHTMAP_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=2 nlit=0 nins=8 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul']
; fp16_audit: tier=fp32_only safe=19/51 (37.3%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c10, 1, 0, 0.1, 0.5
def c11, 0.2, 0.833333, 1, 1.5
def c12, 0.3, 0.7, 1.7, 0
dcl_color v0.yz
dcl_texcoord v1
dcl_texcoord1 v2.xyz
dcl_texcoord3 v3
dcl_2d s0
dcl_2d s1
dcl_2d s2
mul r0.xyz, c10.xxyw, v1.xyxw
mov r0.w, c4.x
texldb r0, r0, s1
mul oC0.w, r0.w, v0.y
mul r1.xyz, c1, v2.y
mad r1.xyz, c0, v2.x, r1
mad r1.xyz, c2, v2.z, r1
nrm r2.xyz, r1
dp3 r0.w, r2, c9
mov_sat r1.x, r0.w
add r0.w, r0.w, c11.x
max r2.x, c10.z, r1.x
add r1.x, -r2.x, c10.x
rcp r1.y, v3.w
mad r1.z, v3.z, r1.y, -c7.x
mul r1.yw, r1.y, v3.xxzy
mad r1.x, c7.y, -r1.x, r1.z
mad r2.xy, r1.ywzw, c10.w, c10.w
mul r1.yz, r1.xyw, r1.xyw
add r2.z, -r2.y, c10.x
texld r2, r2.xzzw, s0
add r1.x, -r1.x, r2.x
cmp r1.x, r1.x, c10.x, c10.y
mad_sat r1.yz, r1, -r1, c10.x
mad r1.y, r1.y, -r1.z, c10.x
add r1.x, r1.x, r1.y
mul r1.y, r0.w, c11.y
mad_sat r0.w, r0.w, c11.y, c11.z
max r2.x, r1.y, c10.y
mul r1.x, r1.x, r2.x
mad r0.w, r0.w, c12.x, c12.y
mul r1.yzw, r0.w, c6.xxyz
mad r2.xyz, c5, r1.x, r1.yzw
mad r1.xyz, r1.yzw, c11.w, r2
mul r1.xyz, r0, r1
mul r2.xyz, c10.xxyw, v1.zwxw
mov r2.w, c4.x
texldb r2, r2, s2
mul r0.xyz, r0, r2
mul r0.xyz, r0, c12.z
mad r0.xyz, r2.w, r1, r0
mad r0.w, r2.w, v0.z, -r2.w
add r0.w, r0.w, c10.x
add r1.x, -r0.w, c10.x
mul r1.xyz, r1.x, c8
mad r0.xyz, r0, r0.w, r1
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
