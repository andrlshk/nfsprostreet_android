; PS_93d60e929ec4  sha1_dxvk=93d60e929ec4d2e0b9202dec3b1acc2b7f631ad3  bytes=448  instrs=9
; used_by: IDI_ROADLIGHTMAP_FX.main.p0, IDI_ROADLIGHTMAP_FX.lowlod.p0, IDI_ROAD_FX.world.p0, IDI_ROAD_FX.lowlod.p0
; ctab_consts: 2  max_c=c1  samplers=[(0, 'ROADBASE_SAMPLER')]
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
