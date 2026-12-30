; VS_3bccc4738ecc  sha1_dxvk=3bccc4738ecc3f75c37b63735dfcbc3865fccc32  bytes=2916  instrs=70
; used_by: IDI_CARNORMALMAP_FX.MatrixPalette.p0
; ctab_consts: 10  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c80, 15.1, 4, 1, 0
def c81, 10, 0, 1, 20
def c82, -0.1, -0.6, -0.25, 1.2
def c83, 0.04, -0.9, 1, 0.0001
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
mad r0.xyz, v0.xyxw, c81.xxyw, c81.yyzw
mul r0.w, v2.z, c80.x
frc r1.x, r0.w
add r1.y, r0.w, -r1.x
slt r1.x, -r1.x, r1.x
slt r0.w, r0.w, -r0.w
mad r0.w, r0.w, r1.x, r1.y
mul r0.w, r0.w, c80.y
mova a0.x, r0.w
mov r1.zw, c80
mad r1.xyz, c3[a0.x].xyxw, r1.zzw, r1.wwzw
dp3 r0.w, r0, r1
mad r1, v0.xyzx, c81.xxxy, c81.yyyz
dp4 r0.x, r1, c0[a0.x]
dp4 r0.y, r1, c1[a0.x]
dp4 r0.z, r1, c2[a0.x]
dp4 oPos.x, r0, c64
dp4 oPos.y, r0, c65
dp4 oPos.z, r0, c66
dp4 oPos.w, r0, c67
mul oT1.xyz, r0, c81.w
add r0.xyz, -r0, c74
dp3 r0.w, r0, r0
rsq r0.w, r0.w
dp3 r1.x, v1, c0[a0.x]
dp3 r1.y, v1, c1[a0.x]
dp3 r1.z, v1, c2[a0.x]
dp3 r1.w, r0, r1
mov oT2.xyz, r0
mul r0.x, r0.w, r1.w
rcp r0.y, r0.w
mad oT0.w, r0.x, c82.x, c82.y
mad r0.y, r0.y, c82.z, c82.w
max r0.y, r0.y, c80.w
min r0.y, r0.y, c80.z
mul r0.y, r0.y, c76.y
mul oT2.w, r0.y, c83.x
slt r0.y, r0.x, c80.w
max r0.x, r0.x, c80.w
mad oT3.w, r0.y, c83.y, c83.z
dp3 r0.y, c69, r1
max r0.y, r0.y, c80.w
min r0.y, r0.y, c80.z
mul r0.yzw, r0.y, c72.xxyz
dp3 r1.w, c68, r1
max r1.w, r1.w, c80.w
min r1.w, r1.w, c80.z
mad r0.yzw, c71.xxyz, r1.w, r0
dp3 r1.w, c70, r1
mov oT3.xyz, r1
max r1.x, r1.w, c80.w
min r1.x, r1.x, c80.z
mad oD0.xyz, c73, r1.x, r0.yzw
min r0.x, r0.x, c80.z
add r0.x, r0.x, c83.w
log r0.x, r0.x
mul r0.xy, r0.x, c75.xzzw
exp r0.y, r0.y
exp r0.x, r0.x
min r0.y, r0.y, c77.y
mul r0.y, r0.y, c77.w
mov r1.xyz, c79
mad oD1.xyz, r0.y, r1, c78
min r0.x, r0.x, c77.x
mul r0.x, r0.x, c77.z
mad oD1.w, r0.x, c76.w, c76.z
mov oD0.w, v2.w
mov oT0.xy, v3
mov oT0.z, v2.x
mov oT1.w, v0.w
