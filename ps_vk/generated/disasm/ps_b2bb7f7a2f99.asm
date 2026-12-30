; PS_b2bb7f7a2f99  sha1_dxvk=b2bb7f7a2f99513081e4f648ddbcb465fb82bd16  bytes=776  instrs=20
; used_by: IDI_PARTICLES_FX.no_fuzzz.p0
; ctab_consts: 3  max_c=c3  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'NORMALMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=10/20 (50.0%) pp_dst=0 reasons=['transcendental_or_rcp:pow', 'transcendental_or_rcp:rcp']

ps_2_0
def c3, 2, -1, 10, 0.4
dcl v0
dcl v1.xyz
dcl t0.xy
dcl t2.xyz
dcl t4.xyz
dcl_2d s0
dcl_2d s1
texld r0, t0, s1
texld r1, t0, s0
mad r0.xyz, r0, c3.x, c3.y
mul r0.xyz, r0, c1.x
nrm r2.xyz, t4
dp3_sat r0.w, r0, r2
pow r2.x, r0.w, c3.z
mov r0.w, c3.w
mad r2.xyz, r2.x, r0.w, c2
nrm r3.xyz, t2
dp3_sat r2.w, r0, r3
mad r0.xyz, r2.w, v1, r2
mul r1, r1, v0
mul r2.xyz, r0, r1
mad r0.xyz, r1, r0, c0.x
rcp r3.x, r0.x
rcp r3.y, r0.y
rcp r3.z, r0.z
mul r1.xyz, r2, r3
mov oC0, r1
