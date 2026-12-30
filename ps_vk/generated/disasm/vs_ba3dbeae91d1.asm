; VS_ba3dbeae91d1  sha1_dxvk=ba3dbeae91d1de8e971ea7332330a705e999d700  bytes=1784  instrs=53
; used_by: IDI_CARVINYL_FX.NoMatrixPalette.p0, IDI_CARVINYL_FX.NoMatrixPalette.p0, IDI_CARVINYL_FX.NoMatrixPalette.p0, IDI_CARVINYL_FX.NoMatrixPalette.p0
; ctab_consts: 13  max_c=c26  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c23, -0.1, -0.6, -0.25, 1.2
def c24, -0.75, 1, 83.3, 0
def c25, 0.2125, 0.7154, 0.0721, 0
def c26, 10, 0, 1, 0.04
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
dcl_texcoord6 o8.x
mad r0, v0.xyzx, c26.xxxy, c26.yyyz
dp4 o0.x, r0, c0
dp4 o0.y, r0, c1
dp4 o0.z, r0, c2
dp4 o0.w, r0, c3
mov r1.x, c26.x
mad r1.xyz, v0, -r1.x, c15
dp3 r1.w, r1, r1
rsq r1.w, r1.w
dp3 r2.x, r1, v1
mov o6.xyz, r1
mul r1.x, r1.w, r2.x
rcp r1.y, r1.w
mad o3.w, r1.x, c23.x, c23.y
mad_sat r1.y, r1.y, c23.z, c23.w
mul r1.y, r1.y, c17.y
mul o6.w, r1.y, c26.w
slt r1.y, r1.x, c26.y
mov_sat r1.x, r1.x
mad o7.w, r1.y, c24.x, c24.y
log r1.x, r1.x
mul r1.xy, r1.x, c16.xzzw
exp r1.x, r1.x
exp r1.y, r1.y
min r1.x, r1.x, c18.x
mul r1.x, r1.x, c18.z
mov r2, c20
mad r2, r1.x, r2, c19
mul r1.x, r1.x, c17.w
dp3_sat r1.z, c9, v1
mul r3.xyz, r1.z, c12
dp3_sat r1.z, c8, v1
mad r3.xyz, c11, r1.z, r3
dp3_sat r1.z, c10, v1
mad r3.xyz, c13, r1.z, r3
mul o1.xyz, r2, r3
mov o1.w, r2.w
dp3 r1.z, c25, r3
min r1.y, r1.y, c18.y
mul r1.y, r1.y, c18.w
mov r2.xyz, c22
mad o2.xyz, r1.y, r2, c21
mad o2.w, r1.x, r1.z, c17.z
dp4 o5.x, r0, c4
dp4 o5.y, r0, c5
dp4 o5.z, r0, c6
dp4 o5.w, r0, c7
mov o3.z, v2.x
add r0.xy, c14, v3
mov o3.xy, r0
mov o8.x, r0.y
mad o4, v0.xyzx, c24.zzzw, c24.wwwy
mov o7.xyz, v1
