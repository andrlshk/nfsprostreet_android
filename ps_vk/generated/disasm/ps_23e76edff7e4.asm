; PS_23e76edff7e4  sha1_dxvk=23e76edff7e4a8e890cf9fef87517bef1e36d5c8  bytes=428  instrs=11
; used_by: IDI_WORLDBONE_FX.world.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=4/11 (36.4%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c1, 0, -1, 0, 0
dcl t1.xy
dcl t2.xyz
dcl_2d s0
mov r0.xy, t1
mov r0.z, c1.x
mov r0.w, c1.y
texldb r0, r0, s0
mul r1.xyz, r0, t2
mad r2.xyz, r0, t2, c0.x
rcp r3.x, r2.x
rcp r3.y, r2.y
rcp r3.z, r2.z
mul r0.xyz, r1, r3
mov oC0, r0
