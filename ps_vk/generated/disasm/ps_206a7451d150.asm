; PS_206a7451d150  sha1_dxvk=206a7451d150e465b104412b05823309550f4f28  bytes=2416  instrs=93
; used_by: IDI_TERRAIN_FX.terrain.p0
; ctab_consts: 8  max_c=c12  samplers=[(3, 'NORMALMAP2_SAMPLER'), (2, 'NORMALMAP_SAMPLER'), (4, 'SHADOWMAP_SAMPLER'), (0, 'TERRAINONE_SAMPLER'), (1, 'TERRAINTWO_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=13/93 (14.0%) pp_dst=0 reasons=['shadow_R32F_samplers:[4]', 'shadow_R32F_texld', 'shadow_or_fp32_cmp', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp', 'transcendental_or_rcp:rsq']

ps_3_0
def c8, 1, 0, 14, -0.5
def c9, 7, 0.1, 0.2, -0.1
def c10, 10, 0.833333, 1, 1.5
def c11, 0.3, 0.7, 0, 0
def c12, -1, 0, 1, 0.5
dcl_color v0
dcl_texcoord v1
dcl_texcoord1 v2
dcl_texcoord2 v3
dcl_texcoord3 v4
dcl_texcoord4 v5
dcl_2d s0
dcl_2d s1
dcl_2d s2
dcl_2d s3
dcl_2d s4
mov r0, c12
mad r1, c6.w, r0.yzyx, r0.wywy
mul r2.xy, -c8.w, v5
rcp r0.w, v5.w
mul r2.z, r2.x, r0.w
mad r2.w, r2.y, -r0.w, -c8.w
mad r3.xy, r2, r0.w, -c8.w
mad r0.w, v5.z, r0.w, -c7.x
add r1, r1, r2.zwzw
texld r2, r1, s4
mov r2.z, r2.x
texld r1, r1.zwzw, s4
mov r2.w, r1.x
mov_sat r1.x, v2.z
max r4.x, c9.y, r1.x
add r1.x, -r4.x, c8.x
add r1.y, r4.x, c9.w
mad r0.w, c7.y, -r1.x, r0.w
mov r3.w, -r3.y
mad r4, c6.w, r0.xyzy, r0.yzyz
add r0.xy, r3.xwzw, r4
add r1.xz, r3.xyw, r4.zyw
texld r4, r0, s4
mov r2.x, r4.x
texld r4, r1.xzzw, s4
mov r2.y, r4.x
add r2, r2, -r0.w
cmp r2, r2, c8.x, c8.y
dp4 r0.x, r2, r2
add r3.z, -r3.y, c8.x
texld r2, r3.xzzw, s4
add r0.y, -r0.w, r2.x
cmp r0.y, r0.y, c8.x, c8.y
add r0.x, r0.x, r0.y
mad r0.x, r0.x, c9.z, v3.w
mul_sat r0.y, r1.y, c10.x
mul_sat r0.x, r0.x, r0.y
dp4 r0.y, v4, v4
rsq r0.y, r0.y
mul r0.yzw, r0.y, v4.xxyz
mul r1.xyz, r0.zwyw, v3.zxyw
mad r1.xyz, v3.yzxw, r0.wyzw, -r1
mul r1.xyz, r1, v4.w
pow r1.w, |v3.z|, c8.z
add r1.w, -r1.w, c8.x
mov r2.xy, v2
mul r3.xyz, c8.xxyw, v1.zwxw
mov r3.w, c2.x
mov r2.zw, r3
texldb r3, r3, s1
texldb r4, r2, s2
texldb r2, r2, s3
dp3 r2.z, r2, r2
rsq r2.z, r2.z
mad r4.xy, r2, -r2.z, r4
mul r2.xy, r2, r2.z
mad r2.xy, r1.w, r4, r2
add r2.xy, r2, c8.w
add r2.xy, r2, r2
mul r1.xyz, r1, r2.y
mad r0.yzw, r2.x, r0, r1.xxyz
dp2add r1.x, r2, -r2, c8.x
rsq r1.x, r1.x
rcp r1.x, r1.x
mad r0.yzw, r1.x, v3.xxyz, r0
nrm r1.xyz, r0.yzw
dp3 r0.y, r1, c1
pow r0.z, |r1.z|, c9.x
add r0.y, r0.y, c9.z
mul r0.w, r0.y, c10.y
mad_sat r0.y, r0.y, c10.y, c10.z
max r1.x, r0.w, c8.y
mul r0.x, r0.x, r1.x
mad r0.y, r0.y, c11.x, c11.y
mul r1.xyz, r0.y, c5
mad r0.xyw, c4.xyz, r0.x, r1.xyz
mad r0.xyw, r1.xyz, c10.w, r0
mul r1.xyz, c8.xxyw, v1.xyxw
mov r1.w, c2.x
texldb r1, r1, s0
lrp r2.xyz, r0.z, r1, r3
add r1.xyz, r2, v0
mul r1.xyz, r1, v0.w
mul r0.xyz, r0.xyw, r1
add r0.w, c8.x, -v2.w
mul r1.xyz, r0.w, c3
mad r0.xyz, r0, v2.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
mov oC0.w, c8.x
