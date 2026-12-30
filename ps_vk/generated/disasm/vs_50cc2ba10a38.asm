; VS_50cc2ba10a38  sha1_dxvk=50cc2ba10a38393ccb05539f93eb48a3e71fd5c7  bytes=356  instrs=7
; used_by: IDI_ALWAYSFACING_FX.depth.p0, IDI_ALWAYSFACING_FX.RenderLiSPSMMatrixPalette.p0, IDI_ALWAYSFACING_FX.RenderLiSPSM.p0, IDI_FLAG_FX.depth.p0, IDI_FLAG_FX.RenderLiSPSMMatrixPalette.p0, IDI_FLAG_FX.RenderLiSPSM.p0, IDI_GRASSCARD_FX.depth.p0, IDI_GRASSCARD_FX.RenderLiSPSMMatrixPalette.p0 ...
; ctab_consts: 1  max_c=c4  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c4, 1, 0, 0, 0
dcl_position v0
mad r0, v0.xyzx, c4.xxxy, c4.yyyx
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 r1.x, r0, c2
dp4 r1.y, r0, c3
mov oPos.zw, r1.xyxy
mov oT0.xy, r1
