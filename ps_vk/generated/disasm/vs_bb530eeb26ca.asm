; VS_bb530eeb26ca  sha1_dxvk=bb530eeb26ca11bb4a57c7d99a98fb0c469ddf94  bytes=3164  instrs=77
; used_by: IDI_CARVINYL_FX.MatrixPalette.p0
; ctab_consts: 13  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c83, 15.1, 4, 1, 0
def c84, 10, 0, 1, 8.33
def c85, -0.1, -0.6, -0.25, 1.2
def c86, 0.04, -0.75, 1, 0
def c87, 0.2125, 0.7154, 0.0721, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
mad r0.xyz, v0.xyxw, c84.xxyw, c84.yyzw
mul r0.w, v2.z, c83.x
frc r1.x, r0.w
add r1.y, r0.w, -r1.x
slt r1.x, -r1.x, r1.x
slt r0.w, r0.w, -r0.w
mad r0.w, r0.w, r1.x, r1.y
mul r0.w, r0.w, c83.y
mova a0.x, r0.w
mov r1.zw, c83
mad r1.xyz, c3[a0.x].xyxw, r1.zzw, r1.wwzw
dp3 r0.w, r0, r1
mad r1, v0.xyzx, c84.xxxy, c84.yyyz
dp4 r0.x, r1, c0[a0.x]
dp4 r0.y, r1, c1[a0.x]
dp4 r0.z, r1, c2[a0.x]
dp4 oPos.x, r0, c64
dp4 oPos.y, r0, c65
dp4 oPos.z, r0, c66
dp4 oPos.w, r0, c67
mul oT1.xyz, r0, c84.w
add r0.xyz, -r0, c75
add r1.xy, v3, c74
mad oT0.y, r1.y, c3[a0.x].w, c3[a0.x].z
dp3 r0.w, r0, r0
rsq r0.w, r0.w
dp3 r2.x, v1, c0[a0.x]
dp3 r2.y, v1, c1[a0.x]
dp3 r2.z, v1, c2[a0.x]
dp3 r1.z, r0, r2
mov oT2.xyz, r0
mul r0.x, r0.w, r1.z
rcp r0.y, r0.w
mad oT0.w, r0.x, c85.x, c85.y
mad r0.y, r0.y, c85.z, c85.w
max r0.y, r0.y, c83.w
min r0.y, r0.y, c83.z
mul r0.y, r0.y, c77.y
mul oT2.w, r0.y, c86.x
slt r0.y, r0.x, c83.w
max r0.x, r0.x, c83.w
mad oT3.w, r0.y, c86.y, c86.z
dp3 r0.y, c69, r2
max r0.y, r0.y, c83.w
min r0.y, r0.y, c83.z
mul r0.yzw, r0.y, c72.xxyz
dp3 r1.z, c68, r2
max r1.z, r1.z, c83.w
min r1.z, r1.z, c83.z
mad r0.yzw, c71.xxyz, r1.z, r0
dp3 r1.z, c70, r2
mov oT3.xyz, r2
max r1.z, r1.z, c83.w
min r1.z, r1.z, c83.z
mad r0.yzw, c73.xxyz, r1.z, r0
min r0.x, r0.x, c83.z
log r0.x, r0.x
mul r1.zw, r0.x, c76.xyxz
exp r0.x, r1.z
exp r1.z, r1.w
min r0.x, r0.x, c78.x
mul r0.x, r0.x, c78.z
mov r2, c80
mad r2, r0.x, r2, c79
mul r0.x, r0.x, c77.w
mul oD0.xyz, r0.yzw, r2
dp3 r0.y, c87, r0.yzw
mov oD0.w, r2.w
min r0.z, r1.z, c78.y
mul r0.z, r0.z, c78.w
mov r2.xyz, c82
mad oD1.xyz, r0.z, r2, c81
mad oD1.w, r0.x, r0.y, c77.z
mov oT0.x, r1.x
mov oT6.x, r1.y
mov oT0.z, v2.x
mov oT1.w, c83.z
