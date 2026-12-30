; PS_38790c3921ea  sha1_dxvk=38790c3921eafdc6e351e35308208ce8749fd997  bytes=148  instrs=3
; used_by: IDI_ALWAYSFACING_FX.depth.p0, IDI_ALWAYSFACING_FX.RenderLiSPSMMatrixPalette.p0, IDI_ALWAYSFACING_FX.RenderLiSPSM.p0, IDI_CARNORMALMAP_FX.DepthMatrixPalette.p0, IDI_CARNORMALMAP_FX.depth.p0, IDI_CARNORMALMAP_FX.RenderLiSPSMMatrixPalette.p0, IDI_CARNORMALMAP_FX.RenderLiSPSM.p0, IDI_CARVINYL_FX.DepthMatrixPalette.p0 ...
; ctab_consts: 0  max_c=c-1  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=0/3 (0.0%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_2_0
dcl t0.xy
rcp r0.w, t0.y
mul r0, r0.w, t0.x
mov oC0, r0
