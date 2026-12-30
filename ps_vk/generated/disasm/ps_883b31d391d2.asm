; PS_883b31d391d2  sha1_dxvk=883b31d391d20aa4ebd78ba9a78ccd318ef18110  bytes=2072  instrs=56
; used_by: IDI_CARVINYL_FX.MatrixPalette.p0, IDI_CARVINYL_FX.NoMatrixPalette.p0
; ctab_consts: 8  max_c=c11  samplers=[(1, 'AMBIENT_SAMPLER'), (0, 'DIFFUSE_SAMPLER'), (2, 'ENVIROMAP_SAMPLER')]
; preshader: nin=1 nlit=8 nins=2 ops=['neg', 'add']
; fp16_audit: tier=fp32_only safe=25/56 (44.6%) pp_dst=42 reasons=['hdr_env_un_tonemap', 'texcoord_math', 'transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_2_0
def c11, 0, 1, 4, 0.01
dcl v0
dcl v1
dcl t0
dcl t2.xyz
dcl t3
dcl t6.x
dcl_2d s0
dcl_2d s1
dcl_cube s2
mov_pp r0.xyz, v0
lrp_pp r1.xyz, c8.x, r0, v1.w
mov_pp r0.xzw, t0
mov_pp r0.y, t6.x
nrm_pp r2.xyz, t3
nrm_pp r3.xyz, t2
dp3_pp r1.w, -r3, r2
add_pp r1.w, r1.w, r1.w
mad_pp r2.xyz, r2, -r1.w, -r3
dp3_pp r3.x, r2, c0
dp3_pp r3.y, r2, c1
dp3_pp r3.z, r2, c2
texldb_pp r0, r0, s1
texldb_pp r4, t0, s0
texld_pp r3, r3, s2
mul_pp r1.xyz, r1, r0
min_pp r2.w, c10.x, r0.w
mul_pp_sat r3.w, r4.w, c11.z
mul_pp r1.w, r0.w, r3.w
mad_pp r0, v0, r4, -v0
mad_pp r0, c8.w, r0, v0
lrp_pp r5, r2.w, r1, r0
mul_pp r0.xyz, r5, t0.z
max r0.w, r4.w, c11.x
min_pp r2.w, c8.w, r4.w
min r3.w, c8.y, r0.w
min r1.x, c8.z, r0.w
add_pp r0.w, -r3.w, c11.y
add_pp r2.w, -r2.w, c11.y
mul_pp r0.w, r0.w, r2.w
dp3_pp_sat r3.w, r2, c4
pow_pp r1.y, r3.w, c9.y
mul_pp r0.w, r0.w, r1.y
mov r2.xyz, c7
mad r1.yzw, r2.wzyx, r1.y, c6.wzyx
mul_pp r1.yzw, r1, c5.wzyx
mul_pp r1.yzw, r0.w, r1
mad_pp r0.xyz, r1.wzyx, t0.z, r0
add_pp r0.w, -r1.x, c11.y
mul_pp r0.w, r2.w, r0.w
add r1.xyz, -r3, c3.x
max r2.xyz, c11.w, r1
rcp r1.x, r2.x
rcp r1.y, r2.y
rcp r1.z, r2.z
mul_pp r1.xyz, r3, r1
mul_pp r1.xyz, r1, v1
mul_pp r1.xyz, r0.w, r1
mul_pp r1.xyz, r1, t3.w
mad_pp r0.xyz, r1, t0.z, r0
add r1.xyz, r0, c3.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul_pp r5.xyz, r0, r2
mov_pp oC0, r5
