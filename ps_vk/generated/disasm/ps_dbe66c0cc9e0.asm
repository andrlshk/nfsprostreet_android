; PS_dbe66c0cc9e0  sha1_dxvk=dbe66c0cc9e00592c8a973597194d72acb0ef4f9  bytes=2196  instrs=57
; used_by: IDI_CARNORMALMAP_FX.MatrixPalette.p0, IDI_CARNORMALMAP_FX.NoMatrixPalette.p0
; ctab_consts: 11  max_c=c14  samplers=[(2, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (1, 'ENVIROMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=2 ops=['neg', 'add']
; fp16_audit: tier=fp32_only safe=12/57 (21.1%) pp_dst=44 reasons=['hdr_env_un_tonemap', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_2_0
def c14, 1, 0.0001, 0.01, 0
dcl v0.xyz
dcl v1
dcl t0.xyz
dcl t2.xyz
dcl t3
dcl_2d s0
dcl_cube s1
dcl_2d s2
nrm_pp r0.xyz, t3
nrm_pp r1.xyz, t2
dp3_pp_sat r0.w, r1, r0
add_pp r0.w, r0.w, c14.y
pow r1.w, r0.w, c9.x
min r0.w, c10.x, r1.w
mul_pp r0.w, r0.w, c10.z
mov r2.xyz, c12
mad r2.xyz, r0.w, r2, c11
mov_pp r3.xyz, v0
mad_pp r3.xyz, r3, r2, -v1.w
mul_pp r2.xyz, r2, v0
mad_pp r3.xyz, c8.x, r3, v1.w
mul_pp r3.xyz, r3, v0
dp3_pp r0.w, -r1, r0
add_pp r0.w, r0.w, r0.w
mad_pp r0.xyz, r0, -r0.w, -r1
dp3_pp r1.x, r0, c0
dp3_pp r1.y, r0, c1
dp3_pp r1.z, r0, c2
texld_pp r4, t0, s0
texld_pp r5, t0, s2
texld_pp r1, r1, s1
mad_pp r6.xyz, r4, r2, -r2
mad_pp r2.xyz, c8.x, r6, r2
mad_pp r3.xyz, r3, r5, -r2
min_pp r0.w, c13.x, r5.w
mad_pp r2.xyz, r0.w, r3, r2
mul_pp r2.xyz, r2, t0.z
dp3_pp_sat r1.w, r0, c4
pow_pp r2.w, r1.w, c9.y
mov_pp r0.xyz, c7
mad_pp r0.xyz, r0, r2.w, c6
mul_pp r0.xyz, r0, c5
min_pp r0.w, c8.y, r4.w
add_pp r0.w, -r0.w, c14.x
mul_pp r0.w, r2.w, r0.w
mul_pp r0.xyz, r0, r0.w
mad_pp r0.xyz, r0, t0.z, r2
add r2.xyz, -r1, c3.x
max r3.xyz, c14.z, r2
rcp r2.x, r3.x
rcp r2.y, r3.y
rcp r2.z, r3.z
mul_pp r1.xyz, r1, r2
mul_pp r1.xyz, r1, v1
min_pp r0.w, c8.z, r4.w
add_pp r0.w, -r0.w, c14.x
mul_pp r1.xyz, r1, r0.w
mul_pp r1.xyz, r1, t3.w
mad_pp r0.xyz, r1, t0.z, r0
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul_pp r4.xyz, r0, r2
mov_pp oC0, r4
