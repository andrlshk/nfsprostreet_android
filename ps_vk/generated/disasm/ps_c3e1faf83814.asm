; PS_c3e1faf83814  sha1_dxvk=c3e1faf83814f7b5d9212b164eecd3f70ebeda8c  bytes=384  instrs=8
; used_by: IDI_GRASSTERRAIN_FX.RenderTSMAlphaTex.p0, IDI_TERRAIN_FX.RenderTSMAlphaTex.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'TERRAINONE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=3/8 (37.5%) pp_dst=0 reasons=['texkill_compare', 'transcendental_or_rcp:rcp', 'writes_oDepth']

ps_2_0
def c1, 1, 0, 0, 0
dcl t0.xy
dcl t1
dcl_2d s0
texld r0, t0, s0
add r0, r0.w, -c0.x
texkill r0
rcp r0.x, t1.w
mul r0.x, r0.x, t1.z
mov oDepth, r0.x
mov r0, c1.x
mov oC0, r0
