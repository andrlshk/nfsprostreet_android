; PS_446410bb68bb  sha1_dxvk=446410bb68bbcdddbee6c9ac137c3dcd58880ed2  bytes=2776  instrs=75
; used_by: IDI_TUNNEL_FX.tunnel.p0
; ctab_consts: 8  max_c=c14  samplers=[(1, 'DIFFUSE_SAMPLER'), (2, 'LIGHTMAP_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=2 nlit=0 nins=8 ops=['mul', 'mul', 'add', 'mul', 'add', 'dot', 'rsq', 'mul']
; fp16_audit: tier=fp32_only safe=23/75 (30.7%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c11, 1, 0, 0.1, 0.5
def c12, 0.2, 10, 0.833333, 1
def c13, 0.3, 0.7, 1.5, 1.7
def c14, -1, 0, 1, 0.5
dcl_color v0.yz
dcl_texcoord v1
dcl_texcoord1 v2.xyz
dcl_texcoord3 v3
dcl_2d s0
dcl_2d s1
dcl_2d s2
mul r0.xyz, c11.xxyw, v1.xyxw
mov r0.w, c4.x
texldb r0, r0, s1
mul oC0.w, r0.w, v0.y
mul r1.xyz, c1, v2.y
mad r1.xyz, c0, v2.x, r1
mad r1.xyz, c2, v2.z, r1
nrm r2.xyz, r1
dp3 r0.w, r2, c10
mov_sat r1.x, r0.w
add r0.w, r0.w, c12.x
max r2.x, c11.z, r1.x
add r1.x, -r2.x, c11.x
add r1.y, r2.x, -c11.z
rcp r1.z, v3.w
mad r1.w, v3.z, r1.z, -c8.x
mul r2.xy, r1.z, v3
mad r1.x, c8.y, -r1.x, r1.w
mul r1.z, r2.x, c11.w
mad r1.w, r2.y, -c11.w, c11.w
mov r3, c14
mad r4, c7.w, r3.yzyx, r3.wywy
add r2.zw, r1, r4.xyxy
add r1.zw, r1, r4
texld r4, r2.zwzw, s0
mov r4.z, r4.x
texld r5, r1.zwzw, s0
mov r4.w, r5.x
mad r3, c7.w, r3.xyzy, r3.yzyz
mad r5.xy, r2, c11.w, c11.w
mul r1.zw, r2.xyxy, r2.xyxy
mov r5.w, -r5.y
add r2, r3, r5.xwxw
texld r3, r2, s0
mov r4.x, r3.x
texld r2, r2.zwzw, s0
mov r4.y, r2.x
add r2, -r1.x, r4
cmp r2, r2, c11.x, c11.y
dp4 r2.x, r2, r2
add r5.z, -r5.y, c11.x
texld r3, r5.xzzw, s0
add r1.x, -r1.x, r3.x
cmp r1.x, r1.x, c11.x, c11.y
add r1.x, r2.x, r1.x
mad_sat r1.zw, r1, -r1, c11.x
mad r1.z, r1.z, -r1.w, c11.x
mad r1.x, r1.x, c12.x, r1.z
mul_sat r1.y, r1.y, c12.y
mul_sat r1.x, r1.x, r1.y
mul r1.y, r0.w, c12.z
mad_sat r0.w, r0.w, c12.z, c12.w
max r2.x, r1.y, c11.y
mul r1.x, r1.x, r2.x
mad r0.w, r0.w, c13.x, c13.y
mul r1.yzw, r0.w, c6.xxyz
mad r2.xyz, c5, r1.x, r1.yzw
mad r1.xyz, r1.yzw, c13.z, r2
mul r1.xyz, r0, r1
mul r2.xyz, c11.xxyw, v1.zwxw
mov r2.w, c4.x
texldb r2, r2, s2
mul r0.xyz, r0, r2
mul r0.xyz, r0, c13.w
mad r0.xyz, r2.w, r1, r0
mad r0.w, r2.w, v0.z, -r2.w
add r0.w, r0.w, c11.x
add r1.x, -r0.w, c11.x
mul r1.xyz, r1.x, c9
mad r0.xyz, r0, r0.w, r1
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
