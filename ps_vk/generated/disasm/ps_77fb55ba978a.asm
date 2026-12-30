; PS_77fb55ba978a  sha1_dxvk=77fb55ba978a5d7ab69784b7fd933dc563db0f25  bytes=356  instrs=7
; used_by: IDI_ALWAYSFACING_FX.RenderLiSPSMAlphaTex.p0, IDI_CARNORMALMAP_FX.RenderLiSPSMAlphaTex.p0, IDI_CARVINYL_FX.RenderLiSPSMAlphaTex.p0, IDI_CAR_FX.RenderLiSPSMAlphaTex.p0, IDI_FLAG_FX.RenderLiSPSMAlphaTex.p0, IDI_GHOSTCAR_FX.RenderLiSPSMAlphaTex.p0, IDI_GRASSCARD_FX.RenderLiSPSMAlphaTex.p0, IDI_TREELEAVES_FX.RenderLiSPSMAlphaTex.p0 ...
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=3/7 (42.9%) pp_dst=0 reasons=['texkill_compare', 'transcendental_or_rcp:rcp']

ps_2_0
def c1, 1, 0, 0, 0
dcl t0
dcl_2d s0
texld r0, t0, s0
add r0, r0.w, -c0.x
texkill r0
rcp r0.x, t0.w
mul r0.xyz, r0.x, t0.z
mov r0.w, c1.x
mov oC0, r0
