; VS_3983f48e977a  sha1_dxvk=3983f48e977a154243c816284ac84d728dadedec  bytes=1852  instrs=27
; used_by: IDI_WORLDBONE_FX.RenderLiSPSMAlphaTex.p0, IDI_WORLDBONE_FX.RenderLiSPSMMatrixPalette.p0, IDI_WORLDBONE_FX.RenderLiSPSM.p0
; ctab_consts: 2  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c68, 4, 1, 0, 0
dcl_position v0
dcl_blendweight v1
dcl_blendindices v2
frc r0.xyz, v2
add r0.xyz, -r0, v2
mul r0.xyz, r0, c68.x
mova a0.xyz, r0
mul r0, v1.y, c0[a0.y]
mad r0, c0[a0.x], v1.x, r0
mad r0, c0[a0.z], v1.z, r0
mad r1, v0.xyzx, c68.yyyz, c68.zzzy
dp4 r0.x, r1, r0
mul r2, v1.y, c1[a0.y]
mad r2, c1[a0.x], v1.x, r2
mad r2, c1[a0.z], v1.z, r2
dp4 r0.y, r1, r2
mul r2, v1.y, c2[a0.y]
mad r2, c2[a0.x], v1.x, r2
mad r2, c2[a0.z], v1.z, r2
dp4 r0.z, r1, r2
mul r2, v1.y, c3[a0.y]
mad r2, c3[a0.x], v1.x, r2
mad r2, c3[a0.z], v1.z, r2
dp4 r0.w, r1, r2
dp4 oPos.z, r0, c66
dp4 oPos.w, r0, c67
dp4 r1.x, r0, c64
dp4 r1.y, r0, c65
mov oPos.xy, r1
mov oT0.xy, r1
