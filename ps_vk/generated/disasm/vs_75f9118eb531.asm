; VS_75f9118eb531  sha1_dxvk=75f9118eb531ea8ed68574baa8fea01bff29b428  bytes=1728  instrs=22
; used_by: IDI_CARNORMALMAP_FX.DepthMatrixPalette.p0, IDI_CARNORMALMAP_FX.RenderLiSPSMMatrixPalette.p0, IDI_CARVINYL_FX.DepthMatrixPalette.p0, IDI_CARVINYL_FX.RenderLiSPSMMatrixPalette.p0, IDI_CAR_FX.DepthMatrixPalette.p0, IDI_CAR_FX.RenderLiSPSMMatrixPalette.p0, IDI_GHOSTCAR_FX.DepthMatrixPalette.p0, IDI_GHOSTCAR_FX.RenderLiSPSMMatrixPalette.p0
; ctab_consts: 2  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c68, 15.1, 4, 1, 0
def c69, 10, 0, 1, 0
dcl_position v0
dcl_color v1
mul r0.x, v1.z, c68.x
frc r0.y, r0.x
add r0.z, r0.x, -r0.y
slt r0.y, -r0.y, r0.y
slt r0.x, r0.x, -r0.x
mad r0.x, r0.x, r0.y, r0.z
mul r0.x, r0.x, c68.y
mova a0.x, r0.x
mov r0.zw, c68
mad r0.xyz, c3[a0.x].xyxw, r0.zzw, r0.wwzw
mad r1.xyz, v0.xyxw, c69.xxyw, c69.yyzw
dp3 r0.w, r1, r0
mad r1, v0.xyzx, c69.xxxy, c69.yyyz
dp4 r0.x, r1, c0[a0.x]
dp4 r0.y, r1, c1[a0.x]
dp4 r0.z, r1, c2[a0.x]
dp4 oPos.x, r0, c64
dp4 oPos.y, r0, c65
dp4 r1.x, r0, c66
dp4 r1.y, r0, c67
mov oPos.zw, r1.xyxy
mov oT0.xy, r1
