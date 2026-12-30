; VS_1dc52053388f  sha1_dxvk=1dc52053388fbdaa51064a04bfe0a24e249ed2bf  bytes=1724  instrs=21
; used_by: IDI_CARNORMALMAP_FX.RenderTSMMatrixPalette.p0, IDI_CARVINYL_FX.RenderTSMMatrixPalette.p0, IDI_CAR_FX.RenderTSMMatrixPalette.p0, IDI_GHOSTCAR_FX.RenderTSMMatrixPalette.p0
; ctab_consts: 3  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c72, 15.1, 4, 1, 0
dcl_position v0
dcl_color v1
mul r0.x, v1.z, c72.x
frc r0.y, r0.x
add r0.z, r0.x, -r0.y
slt r0.y, -r0.y, r0.y
slt r0.x, r0.x, -r0.x
mad r0.x, r0.x, r0.y, r0.z
mul r0.x, r0.x, c72.y
mova a0.x, r0.x
mad r0, v0.xyzx, c72.zzzw, c72.wwwz
dp4 r1.x, r0, c0[a0.x]
dp4 r1.y, r0, c1[a0.x]
dp4 r1.z, r0, c2[a0.x]
dp4 r1.w, r0, c3[a0.x]
dp4 oPos.x, r1, c64
dp4 oPos.y, r1, c65
dp4 oPos.z, r1, c66
dp4 oPos.w, r1, c67
dp4 oT1.x, r1, c68
dp4 oT1.y, r1, c69
dp4 oT1.z, r1, c70
dp4 oT1.w, r1, c71
