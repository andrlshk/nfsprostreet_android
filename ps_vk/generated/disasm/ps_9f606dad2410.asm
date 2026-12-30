; PS_9f606dad2410  sha1_dxvk=9f606dad241092da8d09c4474ebfce79c83a4eb3  bytes=412  instrs=9
; used_by: IDI_WORLDBONE_FX.lowlod.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=5/9 (55.6%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_3_0
def c1, 1, 0, -1, 0
dcl_texcoord1 v0.xy
dcl_texcoord2 v1.xyz
dcl_2d s0
mad r0, v0.xyx, c1.xxy, c1.yyyz
texldb r0, r0, s0
mul r1.xyz, r0, v1
mad r0.xyz, r0, v1, c0.x
mov oC0.w, r0.w
rcp r2.x, r0.x
rcp r2.y, r0.y
rcp r2.z, r0.z
mul oC0.xyz, r1, r2
