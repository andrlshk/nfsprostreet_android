; PS_744b977e25c3  sha1_dxvk=744b977e25c31412bfa599299a8700cdd872e6e0  bytes=1704  instrs=60
; used_by: IDI_WORLDBAKEDLIGHTING_FX.world.p0
; ctab_consts: 7  max_c=c10  samplers=[(2, 'AMBIENT_SAMPLER'), (1, 'DIFFUSE_SAMPLER'), (0, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=13/60 (21.7%) pp_dst=0 reasons=['shadow_R32F_samplers:[0]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c7, 1, 0, 0.1, 0.5
def c8, -1, 0, 1, 0.5
def c9, 0.2, 10, 0.833333, 1
def c10, 0.3, 0.7, 1.5, 0
dcl_color v0.yzw
dcl_texcoord v1
dcl_texcoord1 v2
dcl_texcoord2 v3.x
dcl_2d s0
dcl_2d s1
dcl_2d s2
mul r0.xyz, c7.xxyw, v1.xyxw
mov r0.w, c3.x
texldb r0, r0, s1
mul oC0.w, r0.w, v0.y
texld r1, v1.zwzw, s2
mul r0.xyz, r0, r1.x
mov r1, c8
mad r2, c5.w, r1.yzyx, r1.wywy
mul r3.xy, c7.w, v2
rcp r0.w, v2.w
mul r3.z, r3.x, r0.w
mad r3.w, r3.y, -r0.w, c7.w
mad r4.xy, r3, r0.w, c7.w
mad r0.w, v2.z, r0.w, -c6.x
add r2, r2, r3.zwzw
texld r3, r2, s0
mov r3.z, r3.x
texld r2, r2.zwzw, s0
mov r3.w, r2.x
mov_sat r1.w, v0.w
max r2.x, c7.z, r1.w
add r1.w, -r2.x, c7.x
add r2.x, r2.x, -c7.z
mad r0.w, c6.y, -r1.w, r0.w
mov r4.w, -r4.y
mad r1, c5.w, r1.xyzy, r1.yzyz
add r1, r4.xwxw, r1
texld r5, r1, s0
mov r3.x, r5.x
texld r1, r1.zwzw, s0
mov r3.y, r1.x
add r1, r3, -r0.w
cmp r1, r1, c7.x, c7.y
dp4 r1.x, r1, r1
add r4.z, -r4.y, c7.x
texld r3, r4.xzzw, s0
add r0.w, -r0.w, r3.x
cmp r0.w, r0.w, c7.x, c7.y
add r0.w, r1.x, r0.w
mad r0.w, r0.w, c9.x, v3.x
mul_sat r1.x, r2.x, c9.y
mul_sat r0.w, r0.w, r1.x
add r1.x, c9.x, v0.w
mul r1.y, r1.x, c9.z
mad_sat r1.x, r1.x, c9.z, c9.w
max r2.x, r1.y, c7.y
mul r0.w, r0.w, r2.x
mad r1.x, r1.x, c10.x, c10.y
mul r1.xyz, r1.x, c2
mad r2.xyz, c1, r0.w, r1
mad r1.xyz, r1, c10.z, r2
mul r0.xyz, r0, r1
add r0.w, c7.x, -v0.z
mul r1.xyz, r0.w, c4
mad r0.xyz, r0, v0.z, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
