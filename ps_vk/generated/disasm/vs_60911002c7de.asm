; VS_60911002c7de  sha1_dxvk=60911002c7defa10a9b06a58f0e23b86cdae5e3d  bytes=1904  instrs=62
; used_by: IDI_CAR_FX.NoMatrixPalette.p0
; ctab_consts: 14  max_c=c28  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c24, -0.1, -0.6, -0.25, 1.2
def c25, -0.9, 1, 0.0001, 0
def c26, 0.2125, 0.7154, 0.0721, 0
def c27, 10, 0, 1, 0.04
def c28, 83.3, 0, 1, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
mad r0, v0.xyzx, c27.xxxy, c27.yyyz
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 oPos.z, r0, c2
dp4 oPos.w, r0, c3
add r1.xy, v3, c14
mul oT0.xy, r1, c15.x
mov r1.x, c27.x
mad r1.xyz, v0, -r1.x, c16
dp3 r1.w, r1, r1
rsq r1.w, r1.w
dp3 r2.x, r1, v1
mov oT4.xyz, r1
mul r1.x, r1.w, r2.x
rcp r1.y, r1.w
mad oT0.w, r1.x, c24.x, c24.y
mad r1.y, r1.y, c24.z, c24.w
max r1.y, r1.y, c27.y
min r1.y, r1.y, c27.z
mul r1.y, r1.y, c18.y
mul oT4.w, r1.y, c27.w
slt r1.y, r1.x, c27.y
max r1.x, r1.x, c27.y
mad oT5.w, r1.y, c25.x, c25.y
dp3 r1.y, c9, v1
max r1.y, r1.y, c27.y
min r1.y, r1.y, c27.z
mul r1.yzw, r1.y, c12.xxyz
dp3 r2.x, c8, v1
max r2.x, r2.x, c27.y
min r2.x, r2.x, c27.z
mad r1.yzw, c11.xxyz, r2.x, r1
dp3 r2.x, c10, v1
max r2.x, r2.x, c27.y
min r2.x, r2.x, c27.z
mad r1.yzw, c13.xxyz, r2.x, r1
min r1.x, r1.x, c27.z
add r1.x, r1.x, c25.z
log r1.x, r1.x
mul r2.xy, r1.x, c17.xzzw
exp r1.x, r2.x
exp r2.x, r2.y
min r1.x, r1.x, c19.x
mul r1.x, r1.x, c19.z
mov r3, c21
mad r3, r1.x, r3, c20
mul r1.x, r1.x, c18.w
mul oD0.xyz, r1.yzw, r3
dp3 r1.y, c26, r1.yzw
mov oD0.w, r3.w
min r1.z, r2.x, c19.y
mul r1.z, r1.z, c19.w
mov r2.xyz, c23
mad oD1.xyz, r1.z, r2, c22
mad oD1.w, r1.x, r1.y, c18.z
dp4 oT2.x, r0, c4
dp4 oT2.y, r0, c5
dp4 oT2.z, r0, c6
dp4 oT2.w, r0, c7
mov oT0.z, v2.x
mad oT1, v0.xyzx, c28.xxxy, c28.yyyz
mov oT5.xyz, v1
