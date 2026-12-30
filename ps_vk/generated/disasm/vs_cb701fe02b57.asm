; VS_cb701fe02b57  sha1_dxvk=cb701fe02b57fc7cb86a091dd8f4e3af8ed916b8  bytes=1520  instrs=45
; used_by: IDI_CARNORMALMAP_FX.NoMatrixPalette.p0, IDI_CARNORMALMAP_FX.NoMatrixPalette.p0, IDI_CARNORMALMAP_FX.NoMatrixPalette.p0, IDI_CARNORMALMAP_FX.NoMatrixPalette.p0
; ctab_consts: 10  max_c=c19  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c16, -0.1, -0.6, -0.25, 1.2
def c17, 10, 0, 1, 0.04
def c18, -0.9, 1, 0.0001, 1
def c19, 83.3, 1, 0, 0
dcl_position v0
dcl_normal v1
dcl_tangent v2
dcl_color v3
dcl_texcoord v4
dcl_position o0
dcl_color o1
dcl_color1 o2
dcl_texcoord o3
dcl_texcoord1 o4
dcl_texcoord2 o5
dcl_texcoord4 o6
dcl_texcoord5 o7
dcl_texcoord6 o8
mad r0, v0.xyzx, c17.xxxy, c17.yyyz
dp4 o0.x, r0, c0
dp4 o0.y, r0, c1
dp4 o0.z, r0, c2
dp4 o0.w, r0, c3
mov r1.x, c17.x
mad r1.xyz, v0, -r1.x, c8
dp3 r1.w, r1, r1
rsq r1.w, r1.w
dp3 r2.x, r1, v1
mov o6.xyz, r1
mul r1.x, r1.w, r2.x
rcp r1.y, r1.w
mad o3.w, r1.x, c16.x, c16.y
mad_sat r1.y, r1.y, c16.z, c16.w
mul r1.y, r1.y, c10.y
mul o6.w, r1.y, c17.w
slt r1.y, r1.x, c17.y
mov_sat r1.x, r1.x
mad o7.w, r1.y, c18.x, c18.y
add r1.x, r1.x, c18.z
log r1.x, r1.x
mul r1.xy, r1.x, c9.xzzw
exp r1.x, r1.x
exp r1.y, r1.y
min r1.x, r1.x, c11.x
mul r1.x, r1.x, c11.z
mov r2.xyz, c13
mad o1.xyz, r1.x, r2, c12
mad r1.x, r1.x, c10.w, c10.z
min r1.y, r1.y, c11.y
mul r1.y, r1.y, c11.w
mov r2.xyz, c15
mad o2.xyz, r1.y, r2, c14
mul o2.w, r1.x, c18.w
dp4 o5.x, r0, c4
dp4 o5.y, r0, c5
dp4 o5.z, r0, c6
dp4 o5.w, r0, c7
mov o1.w, v3.w
mov o3.xy, v4
mov o3.z, v3.x
mul o4, c19.xxxy, v0
mov o7.xyz, v1
mov o8, v2
