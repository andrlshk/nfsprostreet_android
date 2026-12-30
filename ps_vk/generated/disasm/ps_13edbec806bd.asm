; PS_13edbec806bd  sha1_dxvk=13edbec806bdd9d91ddc8da588283865bc3e1383  bytes=380  instrs=8
; used_by: IDI_ALWAYSFACING_FX.RenderTSMAlphaTex.p0, IDI_CARNORMALMAP_FX.RenderTSMAlphaTex.p0, IDI_CARVINYL_FX.RenderTSMAlphaTex.p0, IDI_CAR_FX.RenderTSMAlphaTex.p0, IDI_FLAG_FX.RenderTSMAlphaTex.p0, IDI_GHOSTCAR_FX.RenderTSMAlphaTex.p0, IDI_GRASSCARD_FX.RenderTSMAlphaTex.p0, IDI_TREELEAVES_FX.RenderTSMAlphaTex.p0 ...
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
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
