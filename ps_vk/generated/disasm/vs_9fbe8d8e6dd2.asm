; VS_9fbe8d8e6dd2  sha1_dxvk=9fbe8d8e6dd23e2f506e81a83bcde4c80f71db8f  bytes=3268  instrs=81
; used_by: IDI_CAR_FX.MatrixPalette.p0
; ctab_consts: 14  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c87, 15.1, 4, 1, 0
def c88, 10, 0, 1, 8.33
def c89, -0.1, -0.6, -0.25, 1.2
def c90, 0.04, -0.9, 1, 0.0001
def c91, 0.2125, 0.7154, 0.0721, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
mad r0.xyz, v0.xyxw, c88.xxyw, c88.yyzw
mul r0.w, v2.z, c87.x
frc r1.x, r0.w
add r1.y, r0.w, -r1.x
slt r1.x, -r1.x, r1.x
slt r0.w, r0.w, -r0.w
mad r0.w, r0.w, r1.x, r1.y
mul r0.w, r0.w, c87.y
mova a0.x, r0.w
mov r1.zw, c87
mad r1.xyz, c3[a0.x].xyxw, r1.zzw, r1.wwzw
dp3 r0.w, r0, r1
mad r1, v0.xyzx, c88.xxxy, c88.yyyz
dp4 r0.x, r1, c0[a0.x]
dp4 r0.y, r1, c1[a0.x]
dp4 r0.z, r1, c2[a0.x]
dp4 oPos.x, r0, c64
dp4 oPos.y, r0, c65
dp4 oPos.z, r0, c66
dp4 oPos.w, r0, c67
mul oT1.xyz, r0, c88.w
add r1.xy, v3, c78
mad oT0.y, r1.y, c3[a0.x].w, c3[a0.x].z
mov oT0.x, r1.x
add r1.xyz, -r0, c79
dp3 r1.w, r1, r1
rsq r1.w, r1.w
dp3 r2.x, v1, c0[a0.x]
dp3 r2.y, v1, c1[a0.x]
dp3 r2.z, v1, c2[a0.x]
dp3 r2.w, r1, r2
mov oT4.xyz, r1
mul r1.x, r1.w, r2.w
rcp r1.y, r1.w
mad oT0.w, r1.x, c89.x, c89.y
mad r1.y, r1.y, c89.z, c89.w
max r1.y, r1.y, c87.w
min r1.y, r1.y, c87.z
mul r1.y, r1.y, c81.y
mul oT4.w, r1.y, c90.x
slt r1.y, r1.x, c87.w
max r1.x, r1.x, c87.w
mad oT5.w, r1.y, c90.y, c90.z
dp3 r1.y, c73, r2
max r1.y, r1.y, c87.w
min r1.y, r1.y, c87.z
mul r1.yzw, r1.y, c76.xxyz
dp3 r2.w, c72, r2
max r2.w, r2.w, c87.w
min r2.w, r2.w, c87.z
mad r1.yzw, c75.xxyz, r2.w, r1
dp3 r2.w, c74, r2
mov oT5.xyz, r2
max r2.x, r2.w, c87.w
min r2.x, r2.x, c87.z
mad r1.yzw, c77.xxyz, r2.x, r1
min r1.x, r1.x, c87.z
add r1.x, r1.x, c90.w
log r1.x, r1.x
mul r2.xy, r1.x, c80.xzzw
exp r1.x, r2.x
exp r2.x, r2.y
min r1.x, r1.x, c82.x
mul r1.x, r1.x, c82.z
mov r3, c84
mad r3, r1.x, r3, c83
mul r1.x, r1.x, c81.w
mul oD0.xyz, r1.yzw, r3
dp3 r1.y, c91, r1.yzw
mov oD0.w, r3.w
min r1.z, r2.x, c82.y
mul r1.z, r1.z, c82.w
mov r2.xyz, c86
mad oD1.xyz, r1.z, r2, c85
mad oD1.w, r1.x, r1.y, c81.z
dp4 oT2.x, r0, c68
dp4 oT2.y, r0, c69
dp4 oT2.z, r0, c70
dp4 oT2.w, r0, c71
mov oT0.z, v2.x
mov oT1.w, c87.z
