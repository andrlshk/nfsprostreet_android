; PS_527e6ef21d75  sha1_dxvk=527e6ef21d75f714ff8f693caf893ddb1b03508f  bytes=476  instrs=10
; used_by: IDI_GRASSTERRAIN_FX.grassterrain.p0
; ctab_consts: 2  max_c=c1  samplers=[(0, 'TERRAINONE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=5/10 (50.0%) pp_dst=1 reasons=['transcendental_or_rcp:rcp']

ps_2_0
dcl v0.x
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
mul r0, r0, v0.x
mul r1, r0, c0.y
mov_pp r0.w, c0.y
mad r0.xyz, r0, r0.w, c1.x
rcp r2.x, r0.x
rcp r2.y, r0.y
rcp r2.z, r0.z
mul r1.xyz, r1, r2
mov oC0, r1
