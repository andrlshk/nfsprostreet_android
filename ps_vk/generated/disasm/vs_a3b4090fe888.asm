; VS_a3b4090fe888  sha1_dxvk=a3b4090fe888efe540970fd568e59ca5142451f1  bytes=2200  instrs=37
; used_by: IDI_GHOSTCAR_FX.MatrixPalette.p0
; ctab_consts: 7  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c75, 15.1, 4, 1, 0
def c76, 10, 0, 1, 0
dcl_position v0
dcl_normal v1
dcl_color v2
mul r0.x, v2.z, c75.x
frc r0.y, r0.x
add r0.z, r0.x, -r0.y
slt r0.y, -r0.y, r0.y
slt r0.x, r0.x, -r0.x
mad r0.x, r0.x, r0.y, r0.z
mul r0.x, r0.x, c75.y
mova a0.x, r0.x
mov r0.zw, c75
mad r0.xyz, c3[a0.x].xyxw, r0.zzw, r0.wwzw
mad r1.xyz, v0.xyxw, c76.xxyw, c76.yyzw
dp3 r0.w, r1, r0
mad r1, v0.xyzx, c76.xxxy, c76.yyyz
dp4 r0.x, r1, c0[a0.x]
dp4 r0.y, r1, c1[a0.x]
dp4 r0.z, r1, c2[a0.x]
dp4 oPos.x, r0, c64
dp4 oPos.y, r0, c65
dp4 oPos.z, r0, c66
dp4 oPos.w, r0, c67
add r0.xyz, -v0, c71
nrm r1.xyz, r0
dp3 r0.x, -r1, v1
add r0.x, r0.x, r0.x
mad r0.xyz, v1, -r0.x, -r1
dp3 r0.w, r1, v1
dp3 oT0.x, r0, c68
dp3 oT0.y, r0, c69
dp3 oT0.z, r0, c70
max r0.x, r0.w, c75.w
mov oT0.w, r0.w
min r0.x, r0.x, c75.z
min r0.x, r0.x, c74.y
mul r0.x, r0.x, c74.w
mov r1.xyz, c73
mad oD0.xyz, r0.x, r1, c72
mov oD0.w, c75.w
