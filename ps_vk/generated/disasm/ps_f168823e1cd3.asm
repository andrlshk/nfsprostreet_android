; PS_f168823e1cd3  sha1_dxvk=f168823e1cd3cf701f80a63f27548effe0943955  bytes=3284  instrs=88
; used_by: IDI_TUNNEL_FX.tunnel.p0
; ctab_consts: 8  max_c=c16  samplers=[(1, 'DIFFUSE_SAMPLER'), (2, 'LIGHTMAP_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=3 nlit=24 nins=9 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul', 'mul']
; fp16_audit: tier=fp32_only safe=23/88 (26.1%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c12, 1, 0, 0.1, 0.5
def c13, 0.111111, 10, 0.2, 0.833333
def c14, 0.833333, 1, 0.3, 0.7
def c15, 1.5, 1.7, 0, 0
def c16, -1, 0, 1, 0.5
dcl_color v0.yz
dcl_texcoord v1
dcl_texcoord1 v2.xyz
dcl_texcoord3 v3
dcl_2d s0
dcl_2d s1
dcl_2d s2
mul r0.xyz, c12.xxyw, v1.xyxw
mov r0.w, c6.x
texldb r0, r0, s1
mul oC0.w, r0.w, v0.y
mul r1.xyz, c1, v2.y
mad r1.xyz, c0, v2.x, r1
mad r1.xyz, c2, v2.z, r1
nrm r2.xyz, r1
dp3 r0.w, r2, c3
mov_sat r1.x, r0.w
add r0.w, r0.w, c13.z
max r2.x, c12.z, r1.x
add r1.x, -r2.x, c12.x
add r1.y, r2.x, -c12.z
rcp r1.z, v3.w
mad r1.w, v3.z, r1.z, -c10.x
mul r2.xy, r1.z, v3
mad r1.x, c10.y, -r1.x, r1.w
mov r3, c16
mad r4, c9.w, r3.xyzy, r3.yzyz
mad r5.xy, r2, c12.w, c12.w
mov r5.w, -r5.y
add r1.zw, r4.xyxy, r5.xyxw
add r2.zw, r4, r5.xyxw
texld r4, r1.zwzw, s0
texld r6, r2.zwzw, s0
mov r4.y, r6.x
mad r3, c9.w, r3.yzyx, r3.wywy
mul r6.x, r2.x, c12.w
mad r6.y, r2.y, -c12.w, c12.w
add r1.zw, r3.xyxy, r6.xyxy
add r2.zw, r3, r6.xyxy
add r3.xy, r6, c12.wyzw
texld r7, r1.zwzw, s0
mov r4.z, r7.x
texld r7, r2.zwzw, s0
mov r4.w, r7.x
add r4, -r1.x, r4
cmp r4, r4, c12.x, c12.y
dp4 r1.z, r4, r4
add r5.z, -r5.y, c12.x
texld r4, r5.xzzw, s0
add r1.w, -r1.x, r4.x
cmp r1.w, r1.w, c12.x, c12.y
add r1.z, r1.z, r1.w
mad r6.z, r2.x, c12.w, c12.w
mul r2.xy, r2, r2
add r2.zw, r6.xyzy, c4.x
texld r4, r2.zwzw, s0
add r2.zw, r3.xyxy, -c4.x
texld r3, r3, s0
mov r4.yz, r3.x
texld r3, r2.zwzw, s0
mov r4.w, r3.x
add r3, -r1.x, r4
cmp r3, r3, c12.x, c12.y
dp4 r1.x, r3, r3
add r1.x, r1.z, r1.x
mad_sat r1.zw, r2.xyxy, -r2.xyxy, c12.x
mad r1.z, r1.z, -r1.w, c12.x
mad r1.x, r1.x, c13.x, r1.z
mul_sat r1.y, r1.y, c13.y
mul_sat r1.x, r1.x, r1.y
mul r1.y, r0.w, c13.w
mad_sat r0.w, r0.w, c14.x, c14.y
max r2.x, r1.y, c12.y
mul r1.x, r1.x, r2.x
mad r0.w, r0.w, c14.z, c14.w
mul r1.yzw, r0.w, c8.xxyz
mad r2.xyz, c7, r1.x, r1.yzw
mad r1.xyz, r1.yzw, c15.x, r2
mul r1.xyz, r0, r1
mul r2.xyz, c12.xxyw, v1.zwxw
mov r2.w, c6.x
texldb r2, r2, s2
mul r0.xyz, r0, r2
mul r0.xyz, r0, c15.y
mad r0.xyz, r2.w, r1, r0
mad r0.w, r2.w, v0.z, -r2.w
add r0.w, r0.w, c12.x
add r1.x, -r0.w, c12.x
mul r1.xyz, r1.x, c11
mad r0.xyz, r0, r0.w, r1
add r1.xyz, r0, c5.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
