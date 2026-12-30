; VS_b763e044d114  sha1_dxvk=b763e044d1143295df54ae16cfc75db6ea0f399e  bytes=1724  instrs=58
; used_by: IDI_CARVINYL_FX.NoMatrixPalette.p0
; ctab_consts: 12  max_c=c22  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c19, 10, 0, 1, 0.04
def c20, -0.1, -0.6, -0.25, 1.2
def c21, -0.75, 1, 83.3, 0
def c22, 0.2125, 0.7154, 0.0721, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
mad r0, v0.xyzx, c19.xxxy, c19.yyyz
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 oPos.z, r0, c2
dp4 oPos.w, r0, c3
mov r0.x, c19.x
mad r0.xyz, v0, -r0.x, c11
dp3 r0.w, r0, r0
rsq r0.w, r0.w
dp3 r1.x, r0, v1
mov oT2.xyz, r0
mul r0.x, r0.w, r1.x
rcp r0.y, r0.w
mad oT0.w, r0.x, c20.x, c20.y
mad r0.y, r0.y, c20.z, c20.w
max r0.y, r0.y, c19.y
min r0.y, r0.y, c19.z
mul r0.y, r0.y, c13.y
mul oT2.w, r0.y, c19.w
slt r0.y, r0.x, c19.y
max r0.x, r0.x, c19.y
mad oT3.w, r0.y, c21.x, c21.y
dp3 r0.y, c5, v1
max r0.y, r0.y, c19.y
min r0.y, r0.y, c19.z
mul r0.yzw, r0.y, c8.xxyz
dp3 r1.x, c4, v1
max r1.x, r1.x, c19.y
min r1.x, r1.x, c19.z
mad r0.yzw, c7.xxyz, r1.x, r0
dp3 r1.x, c6, v1
max r1.x, r1.x, c19.y
min r1.x, r1.x, c19.z
mad r0.yzw, c9.xxyz, r1.x, r0
min r0.x, r0.x, c19.z
log r0.x, r0.x
mul r1.xy, r0.x, c12.xzzw
exp r0.x, r1.x
exp r1.x, r1.y
min r0.x, r0.x, c14.x
mul r0.x, r0.x, c14.z
mov r2, c16
mad r2, r0.x, r2, c15
mul r0.x, r0.x, c13.w
mul oD0.xyz, r0.yzw, r2
dp3 r0.y, c22, r0.yzw
mov oD0.w, r2.w
min r0.z, r1.x, c14.y
mul r0.z, r0.z, c14.w
mov r1.xyz, c18
mad oD1.xyz, r0.z, r1, c17
mad oD1.w, r0.x, r0.y, c13.z
mov oT0.z, v2.x
add r0.xy, v3, c10
mov oT0.xy, r0
mov oT6.x, r0.y
mad oT1, v0.xyzx, c21.zzzw, c21.wwwy
mov oT3.xyz, v1
