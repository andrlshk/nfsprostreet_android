; PS_ede7e34e87cf  sha1_dxvk=ede7e34e87cf624d85454407f8720b00d0fc6d5c  bytes=476  instrs=10
; used_by: IDI_GRASSTERRAIN_FX.lowlod.p0
; ctab_consts: 2  max_c=c1  samplers=[(0, 'TERRAINONE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=6/10 (60.0%) pp_dst=1 reasons=['transcendental_or_rcp:rcp']

ps_3_0
dcl_color v0.x
dcl_texcoord v1.xy
dcl_2d s0
texld r0, v1, s0
mul r0, r0, v0.x
mul r1, r0, c0.y
mov_pp r2.y, c0.y
mad r0.xyz, r0, r2.y, c1.x
rcp r2.x, r0.x
rcp r2.y, r0.y
rcp r2.z, r0.z
mul oC0.xyz, r1, r2
mov oC0.w, r1.w
