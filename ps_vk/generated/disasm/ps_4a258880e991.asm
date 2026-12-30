; PS_4a258880e991  sha1_dxvk=4a258880e99142212a8c557c62104ceb65386875  bytes=548  instrs=11
; used_by: IDI_WORLDENVIROMAP_FX.worldenviromap.p0, IDI_WORLDENVIROMAP_FX.lowlod.p0
; ctab_consts: 3  max_c=c2  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=2/11 (18.2%) pp_dst=1 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
dcl t0
dcl t1.xyz
dcl_2d s0
texldb r0, t0, s0
add r1.xyz, t1, c2
mul r1.xyz, r0, r1
mul r2.xyz, r1, c0.y
mov_pp r1.w, c0.y
mad r1.xyz, r1, r1.w, c1.x
rcp r3.x, r1.x
rcp r3.y, r1.y
rcp r3.z, r1.z
mul r0.xyz, r2, r3
mov oC0, r0
