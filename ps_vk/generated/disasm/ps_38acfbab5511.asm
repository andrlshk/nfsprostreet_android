; PS_38acfbab5511  sha1_dxvk=38acfbab55119b03985d15ee0f00388759ad1df2  bytes=1184  instrs=35
; used_by: IDI_WORLD_FX.world.p0
; ctab_consts: 6  max_c=c8  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'SHADOWMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=10/35 (28.6%) pp_dst=0 reasons=['shadow_R32F_samplers:[1]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:rcp']

ps_3_0
def c6, 1, 0, 0.1, 0.5
def c7, 0.2, 0.833333, 1, 2.5
def c8, 0.3, 0.7, 0, 0
dcl_color v0.xy
dcl_texcoord v1
dcl_texcoord1 v2
dcl_2d s0
dcl_2d s1
mul r0.xyz, c6.xxyw, v1.xyxw
mov r0.w, c4.x
texldb r0, r0, s0
mul oC0.w, r0.w, v0.x
mov_sat r0.w, v1.z
max r1.x, c6.z, r0.w
add r0.w, -r1.x, c6.x
rcp r1.x, v2.w
mad r1.y, v2.z, r1.x, -c5.x
mad r0.w, c5.y, -r0.w, r1.y
mul r1.yz, c6.w, v2.xxyw
mad r1.xy, r1.yzzw, r1.x, c6.w
add r1.z, -r1.y, c6.x
texld r1, r1.xzzw, s1
add r0.w, -r0.w, r1.x
cmp r0.w, r0.w, c6.x, c6.y
add r0.w, r0.w, v1.w
add r1.x, c7.x, v1.z
mul r1.y, r1.x, c7.y
mad_sat r1.x, r1.x, c7.y, c7.z
max r2.x, r1.y, c6.y
mul r0.w, r0.w, r2.x
mad r1.x, r1.x, c8.x, c8.y
mul r1.xyz, r1.x, c3
mul r1.xyz, r1, c7.w
mad r1.xyz, c2, r0.w, r1
mul r0.xyz, r0, r1
add r0.w, c6.x, -v0.y
mul r1.xyz, r0.w, c1
mad r0.xyz, r0, v0.y, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
