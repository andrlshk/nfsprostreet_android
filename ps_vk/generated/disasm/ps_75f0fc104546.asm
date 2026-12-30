; PS_75f0fc104546  sha1_dxvk=75f0fc1045467bed641098ec3289da91a52b7364  bytes=196  instrs=5
; used_by: IDI_ALWAYSFACING_FX.RenderTSMMatrixPalette.p0, IDI_ALWAYSFACING_FX.RenderTSM.p0, IDI_CARNORMALMAP_FX.RenderTSMMatrixPalette.p0, IDI_CARNORMALMAP_FX.RenderTSM.p0, IDI_CARVINYL_FX.RenderTSMMatrixPalette.p0, IDI_CARVINYL_FX.RenderTSM.p0, IDI_CAR_FX.RenderTSMMatrixPalette.p0, IDI_CAR_FX.RenderTSM.p0 ...
; ctab_consts: 0  max_c=c0  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=1/5 (20.0%) pp_dst=0 reasons=['transcendental_or_rcp:rcp', 'writes_oDepth']

ps_2_0
def c0, 1, 0, 0, 0
dcl t1
rcp r0.w, t1.w
mul r0.x, r0.w, t1.z
mov oDepth, r0.x
mov r0, c0.x
mov oC0, r0
