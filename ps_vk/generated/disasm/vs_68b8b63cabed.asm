; VS_68b8b63cabed  sha1_dxvk=68b8b63cabed9bfa527079158db2feb1db24f6a1  bytes=380  instrs=8
; used_by: IDI_ALWAYSFACING_FX.RenderLiSPSMAlphaTex.p0, IDI_CARNORMALMAP_FX.RenderLiSPSMAlphaTex.p0, IDI_CARVINYL_FX.RenderLiSPSMAlphaTex.p0, IDI_CAR_FX.RenderLiSPSMAlphaTex.p0, IDI_FLAG_FX.RenderLiSPSMAlphaTex.p0, IDI_GHOSTCAR_FX.RenderLiSPSMAlphaTex.p0, IDI_GRASSCARD_FX.RenderLiSPSMAlphaTex.p0, IDI_GRASSTERRAIN_FX.RenderLiSPSMAlphaTex.p0 ...
; ctab_consts: 1  max_c=c4  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c4, 1, 0, 0, 0
dcl_position v0
dcl_texcoord v1
mad r0, v0.xyzx, c4.xxxy, c4.yyyx
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 r1.x, r0, c2
dp4 r1.y, r0, c3
mov oPos.zw, r1.xyxy
mov oT0.zw, r1.xyxy
mov oT0.xy, v1
