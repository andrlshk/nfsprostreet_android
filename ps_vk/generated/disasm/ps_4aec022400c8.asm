; PS_4aec022400c8  sha1_dxvk=4aec022400c8f85340cb998c10a920ae772fc88c  bytes=2248  instrs=75
; used_by: IDI_FLAG_FX.lowlod.p0
; ctab_consts: 7  max_c=c12  samplers=[(1, 'DIFFUSE_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=1 ops=['mul']
; fp16_audit: tier=fp32_only safe=12/75 (16.0%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c8, 1, 0, 0.1, 0.5
def c9, 0.111111, 10, 0.2, 0.833333
def c10, 0.833333, 1, 0.3, 0.7
def c11, 1.5, 0, 0, 0
def c12, -1, 0, 1, 0.5
dcl_texcoord v0
dcl_texcoord1 v1
dcl_2d s0
dcl_2d s1
mov_sat r0.x, v0.z
max r1.x, c8.z, r0.x
add r0.x, -r1.x, c8.x
add r0.y, r1.x, -c8.z
rcp r0.z, v1.w
mad r0.w, v1.z, r0.z, -c6.x
mul r1.xy, r0.z, v1
mad r0.x, c6.y, -r0.x, r0.w
mov r2, c12
mad r3, c5.w, r2.xyzy, r2.yzyz
mad r4.xy, r1, c8.w, c8.w
mov r4.w, -r4.y
add r0.zw, r3.xyxy, r4.xyxw
add r1.zw, r3, r4.xyxw
texld r3, r0.zwzw, s0
texld r5, r1.zwzw, s0
mov r3.y, r5.x
mad r2, c5.w, r2.yzyx, r2.wywy
mul r5.x, r1.x, c8.w
mad r5.y, r1.y, -c8.w, c8.w
add r0.zw, r2.xyxy, r5.xyxy
add r1.zw, r2, r5.xyxy
add r2.xy, r5, c8.wyzw
texld r6, r0.zwzw, s0
mov r3.z, r6.x
texld r6, r1.zwzw, s0
mov r3.w, r6.x
add r3, -r0.x, r3
cmp r3, r3, c8.x, c8.y
dp4 r0.z, r3, r3
add r4.z, -r4.y, c8.x
texld r3, r4.xzzw, s0
add r0.w, -r0.x, r3.x
cmp r0.w, r0.w, c8.x, c8.y
add r0.z, r0.z, r0.w
mad r5.z, r1.x, c8.w, c8.w
mul r1.xy, r1, r1
add r1.zw, r5.xyzy, c7.x
texld r3, r1.zwzw, s0
add r1.zw, r2.xyxy, -c7.x
texld r2, r2, s0
mov r3.yz, r2.x
texld r2, r1.zwzw, s0
mov r3.w, r2.x
add r2, -r0.x, r3
cmp r2, r2, c8.x, c8.y
dp4 r0.x, r2, r2
add r0.x, r0.z, r0.x
mad_sat r0.zw, r1.xyxy, -r1.xyxy, c8.x
mad r0.z, r0.z, -r0.w, c8.x
mad r0.x, r0.x, c9.x, r0.z
mul_sat r0.y, r0.y, c9.y
mul_sat r0.x, r0.x, r0.y
add r0.y, c9.z, v0.z
mul r0.z, r0.y, c9.w
mad_sat r0.y, r0.y, c10.x, c10.y
max r1.x, r0.z, c8.y
mul r0.x, r0.x, r1.x
mad r0.y, r0.y, c10.z, c10.w
mul r0.yzw, r0.y, c4.xxyz
mad r1.xyz, c3, r0.x, r0.yzw
mad r0.xyz, r0.yzw, c11.x, r1
mul r1.xyz, c8.xxyw, v0.xyxw
mov r1.w, c1.x
texldb r1, r1, s1
mul r0.xyz, r0, r1
add r0.w, c8.x, -v0.w
mul r1.xyz, r0.w, c2
mad r0.xyz, r0, v0.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c8.x
