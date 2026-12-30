; PS_5923652b3203  sha1_dxvk=5923652b32034ab31511c32f280ba3a4528db56a  bytes=1544  instrs=57
; used_by: IDI_SCREENEFFECT_FX.DownScaleForBloom.p0
; ctab_consts: 2  max_c=c15  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=1/57 (1.8%) pp_dst=14 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c14, 0.01, -1, 0, 1
def c15, 0.5, 0, 0, 0
dcl t0.xy
dcl_2d s0
add r0.xy, t0, c1
add r1.xy, t0, c0
add r2.xy, t0, c2
add r3.xy, t0, c3
add r4.xy, t0, c4
add r5.xy, t0, c5
add r6.xy, t0, c6
add r7.xy, t0, c7
add r8.xy, t0, c8
texld_pp r0, r0, s0
texld_pp r1, r1, s0
texld_pp r2, r2, s0
texld_pp r3, r3, s0
texld_pp r4, r4, s0
texld_pp r5, r5, s0
texld_pp r6, r6, s0
texld_pp r7, r7, s0
texld_pp r8, r8, s0
mul_pp r0.xyz, r0, c1.w
mad r0.xyz, c0.w, r1, r0
mad r0.xyz, c2.w, r2, r0
mad r0.xyz, c3.w, r3, r0
mad r0.xyz, c4.w, r4, r0
mad r0.xyz, c5.w, r5, r0
mad r0.xyz, c6.w, r6, r0
mad r0.xyz, c7.w, r7, r0
mad r0.xyz, c8.w, r8, r0
add r1.xy, t0, c9
add r2.xy, t0, c10
add r3.xy, t0, c11
add r4.xy, t0, c12
texld_pp r1, r1, s0
texld_pp r2, r2, s0
texld_pp r3, r3, s0
texld_pp r4, r4, s0
mad r0.xyz, c9.w, r1, r0
mad r0.xyz, c10.w, r2, r0
mad r0.xyz, c11.w, r3, r0
mad r0.xyz, c12.w, r4, r0
add r1.xyz, -r0, c13.x
max r2.xyz, c14.x, r1
rcp r1.x, r2.x
rcp r1.y, r2.y
rcp r1.z, r2.z
mul r0.xyz, r0, r1
max r1.x, r0.x, r0.y
max r2.x, r1.x, r0.z
add r0.w, r2.x, c14.y
max r1.x, r0.w, c14.z
add r0.w, r1.x, c14.w
add r1.x, r1.x, r1.x
rcp r0.w, r0.w
mul r0.w, r1.x, r0.w
mul r1.xyz, r0, r0.w
mad r0.xyz, r0, c15.x, r1
mov r0.w, c14.z
mov oC0, r0
