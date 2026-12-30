; VS_4d3172aaa9f8  sha1_dxvk=4d3172aaa9f81667cf9ebca193cfc09337246382  bytes=356  instrs=7
; used_by: IDI_CARNORMALMAP_FX.depth.p0, IDI_CARNORMALMAP_FX.RenderLiSPSM.p0, IDI_CARVINYL_FX.depth.p0, IDI_CARVINYL_FX.RenderLiSPSM.p0, IDI_CAR_FX.depth.p0, IDI_CAR_FX.RenderLiSPSM.p0, IDI_GHOSTCAR_FX.depth.p0, IDI_GHOSTCAR_FX.RenderLiSPSM.p0
; ctab_consts: 1  max_c=c4  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c4, 10, 0, 1, 0
dcl_position v0
mad r0, v0.xyzx, c4.xxxy, c4.yyyz
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 r1.x, r0, c2
dp4 r1.y, r0, c3
mov oPos.zw, r1.xyxy
mov oT0.xy, r1
