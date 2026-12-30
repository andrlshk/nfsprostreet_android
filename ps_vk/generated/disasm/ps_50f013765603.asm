; PS_50f013765603  sha1_dxvk=50f013765603872da7e472ecd4a43966a19528e3  bytes=444  instrs=9
; used_by: IDI_WORLDBAKEDLIGHTING_FX.world.p0, IDI_WORLDBAKEDLIGHTING_FX.lowlod.p0, IDI_WORLD_FX.lowlod.p0, IDI_WORLD_FX.world.p0
; ctab_consts: 2  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=4/9 (44.4%) pp_dst=1 reasons=['transcendental_or_rcp:rcp']

ps_2_0
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
mul r1.xyz, r0, c0.y
mov_pp r1.w, c0.y
mad r2.xyz, r0, r1.w, c1.x
rcp r3.x, r2.x
rcp r3.y, r2.y
rcp r3.z, r2.z
mul r0.xyz, r1, r3
mov oC0, r0
