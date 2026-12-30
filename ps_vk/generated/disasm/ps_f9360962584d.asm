; PS_f9360962584d  sha1_dxvk=f9360962584dfe797faef8a5e23c098769e4e32b  bytes=2296  instrs=74
; used_by: IDI_WORLDBAKEDLIGHTING_FX.world.p0
; ctab_consts: 7  max_c=c12  samplers=[(2, 'AMBIENT_SAMPLER'), (1, 'DIFFUSE_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=1 ops=['mul']
; fp16_audit: tier=fp32_only safe=16/74 (21.6%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c8, 1, 0, 0.1, 0.5
def c9, 0.111111, 10, 0.2, 0.833333
def c10, 0.833333, 1, 0.3, 0.7
def c11, 1.5, 0, 0, 0
def c12, -1, 0, 1, 0.5
dcl_color v0.yzw
dcl_texcoord v1
dcl_texcoord1 v2
dcl_texcoord2 v3.x
dcl_2d s0
dcl_2d s1
dcl_2d s2
mul r0.xyz, c8.xxyw, v1.xyxw
mov r0.w, c3.x
texldb r0, r0, s1
mul oC0.w, r0.w, v0.y
texld r1, v1.zwzw, s2
mul r0.xyz, r0, r1.x
mov_sat r0.w, v0.w
max r1.x, c8.z, r0.w
add r0.w, -r1.x, c8.x
add r1.x, r1.x, -c8.z
rcp r1.y, v2.w
mad r1.z, v2.z, r1.y, -c6.x
mad r0.w, c6.y, -r0.w, r1.z
mov r2, c12
mad r3, c5.w, r2.yzyx, r2.wywy
mul r1.zw, c8.w, v2.xyxy
mul r4.x, r1.y, r1.z
mad r4.y, r1.w, -r1.y, c8.w
add r3, r3, r4.xyxy
add r4.xw, r4.xyzy, c8.wyzy
texld r5, r3, s0
mov r5.z, r5.x
texld r3, r3.zwzw, s0
mov r5.w, r3.x
mad r2, c5.w, r2.xyzy, r2.yzyz
mad r3.xy, r1.zwzw, r1.y, c8.w
mad r4.z, r1.z, r1.y, c8.w
mov r3.w, -r3.y
add r1.yz, r2.xxyw, r3.xxw
add r2.xy, r2.zwzw, r3.xwzw
texld r6, r1.yzzw, s0
mov r5.x, r6.x
texld r2, r2, s0
mov r5.y, r2.x
add r2, -r0.w, r5
cmp r2, r2, c8.x, c8.y
dp4 r1.y, r2, r2
add r3.z, -r3.y, c8.x
texld r2, r3.xzzw, s0
add r1.z, -r0.w, r2.x
cmp r1.z, r1.z, c8.x, c8.y
add r1.y, r1.y, r1.z
add r1.zw, r4.xyzy, c7.x
texld r2, r1.zwzw, s0
add r1.zw, r4.xyxw, -c7.x
texld r3, r4.xwzw, s0
mov r2.yz, r3.x
texld r3, r1.zwzw, s0
mov r2.w, r3.x
add r2, -r0.w, r2
cmp r2, r2, c8.x, c8.y
dp4 r0.w, r2, r2
add r0.w, r1.y, r0.w
mad r0.w, r0.w, c9.x, v3.x
mul_sat r1.x, r1.x, c9.y
mul_sat r0.w, r0.w, r1.x
add r1.x, c9.z, v0.w
mul r1.y, r1.x, c9.w
mad_sat r1.x, r1.x, c10.x, c10.y
max r2.x, r1.y, c8.y
mul r0.w, r0.w, r2.x
mad r1.x, r1.x, c10.z, c10.w
mul r1.xyz, r1.x, c2
mad r2.xyz, c1, r0.w, r1
mad r1.xyz, r1, c11.x, r2
mul r0.xyz, r0, r1
add r0.w, c8.x, -v0.z
mul r1.xyz, r0.w, c4
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
