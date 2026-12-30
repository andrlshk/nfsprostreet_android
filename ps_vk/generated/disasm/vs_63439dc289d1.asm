; VS_63439dc289d1  sha1_dxvk=63439dc289d1ce1e44f2ad445c1dad37fe6db05a  bytes=460  instrs=10
; used_by: IDI_ALWAYSFACING_FX.RenderTSMAlphaTex.p0, IDI_CARNORMALMAP_FX.RenderTSMAlphaTex.p0, IDI_CARVINYL_FX.RenderTSMAlphaTex.p0, IDI_CAR_FX.RenderTSMAlphaTex.p0, IDI_FLAG_FX.RenderTSMAlphaTex.p0, IDI_GHOSTCAR_FX.RenderTSMAlphaTex.p0, IDI_GRASSCARD_FX.RenderTSMAlphaTex.p0, IDI_GRASSTERRAIN_FX.RenderTSMAlphaTex.p0 ...
; ctab_consts: 2  max_c=c8  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c8, 1, 0, 0, 0
dcl_position v0
dcl_texcoord v1
mad r0, v0.xyzx, c8.xxxy, c8.yyyx
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 oPos.z, r0, c2
dp4 oPos.w, r0, c3
dp4 oT1.x, r0, c4
dp4 oT1.y, r0, c5
dp4 oT1.z, r0, c6
dp4 oT1.w, r0, c7
mad oT0, v1.xyx, c8.xxy, c8.yyx
