; VS_db61a781e9e6  sha1_dxvk=db61a781e9e6513b3fc17e9aedf72fadb57b689d  bytes=1852  instrs=53
; used_by: IDI_CAR_FX.NoMatrixPalette.p0, IDI_CAR_FX.NoMatrixPalette.p0, IDI_CAR_FX.NoMatrixPalette.p0
; ctab_consts: 14  max_c=c28  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c24, -0.1, -0.6, -0.25, 1.2
def c25, -0.9, 1, 0.0001, 0
def c26, 0.2125, 0.7154, 0.0721, 0
def c27, 10, 0, 1, 0.04
def c28, 83.3, 0, 1, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_position o0
dcl_color o1
dcl_color1 o2
dcl_texcoord o3
dcl_texcoord1 o4
dcl_texcoord2 o5
dcl_texcoord4 o6
dcl_texcoord5 o7
mad r0, v0.xyzx, c27.xxxy, c27.yyyz
dp4 o0.x, r0, c0
dp4 o0.y, r0, c1
dp4 o0.z, r0, c2
dp4 o0.w, r0, c3
add r1.xy, c14, v3
mul o3.xy, r1, c15.x
mov r1.x, c27.x
mad r1.xyz, v0, -r1.x, c16
dp3 r1.w, r1, r1
rsq r1.w, r1.w
dp3 r2.x, r1, v1
mov o6.xyz, r1
mul r1.x, r1.w, r2.x
rcp r1.y, r1.w
mad o3.w, r1.x, c24.x, c24.y
mad_sat r1.y, r1.y, c24.z, c24.w
mul r1.y, r1.y, c18.y
mul o6.w, r1.y, c27.w
slt r1.y, r1.x, c27.y
mov_sat r1.x, r1.x
mad o7.w, r1.y, c25.x, c25.y
add r1.x, r1.x, c25.z
log r1.x, r1.x
mul r1.xy, r1.x, c17.xzzw
exp r1.x, r1.x
exp r1.y, r1.y
min r1.x, r1.x, c19.x
mul r1.x, r1.x, c19.z
mov r2, c21
mad r2, r1.x, r2, c20
mul r1.x, r1.x, c18.w
dp3_sat r1.z, c9, v1
mul r3.xyz, r1.z, c12
dp3_sat r1.z, c8, v1
mad r3.xyz, c11, r1.z, r3
dp3_sat r1.z, c10, v1
mad r3.xyz, c13, r1.z, r3
mul o1.xyz, r2, r3
mov o1.w, r2.w
dp3 r1.z, c26, r3
min r1.y, r1.y, c19.y
mul r1.y, r1.y, c19.w
mov r2.xyz, c23
mad o2.xyz, r1.y, r2, c22
mad o2.w, r1.x, r1.z, c18.z
dp4 o5.x, r0, c4
dp4 o5.y, r0, c5
dp4 o5.z, r0, c6
dp4 o5.w, r0, c7
mov o3.z, v2.x
mad o4, v0.xyzx, c28.xxxy, c28.yyyz
mov o7.xyz, v1
