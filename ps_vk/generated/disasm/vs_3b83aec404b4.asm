; VS_3b83aec404b4  sha1_dxvk=3b83aec404b4196e75e03a38f7739d2d7b1bbe23  bytes=1792  instrs=70
; used_by: IDI_FLAG_FX.flag.p0, IDI_FLAG_FX.flag.p0, IDI_FLAG_FX.flag.p0, IDI_FLAG_FX.flag.p0
; ctab_consts: 7  max_c=c17  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c14, 2, -1, 6.28319, -3.14159
def c15, 2.9, 0.5, 0, 0.159155
def c16, 0.2, 0.8, 0.025, 0
def c17, 1, 0, 0, 0
dcl_position v0
dcl_color v1
dcl_normal v2
dcl_texcoord v3
dcl_texcoord3 v4
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2
dcl_texcoord2 o3
dcl_texcoord3 o4
dcl_texcoord4 o5.x
add r0.x, -c14.y, -v3.y
rsq r0.x, r0.x
rcp r0.x, r0.x
rsq r0.y, v3.y
rcp r0.y, r0.y
min r0.x, r0.x, r0.y
mul r0.z, c16.x, v3.y
max r0.x, r0.x, r0.z
sge r0.z, v4.x, c16.y
add r0.w, -r0.z, -c14.y
mul r0.x, r0.x, r0.w
mad r0.x, r0.z, r0.y, r0.x
dp4 r0.y, v0, c9
frc r0.y, r0.y
mul r0.y, r0.y, c15.x
mad r0.y, c11.x, v4.x, r0.y
frc r0.z, r0.y
add r0.w, r0.y, -r0.z
slt r0.z, -r0.z, r0.z
slt r1.x, r0.y, -r0.y
mad r0.z, r1.x, r0.z, r0.w
add r0.y, r0.y, -r0.z
mul r0.z, r0.z, c15.y
mad r0.y, r0.y, c14.x, c14.y
frc r0.w, |r0.z|
sge r0.z, r0.z, -r0.z
lrp r1.x, r0.z, r0.w, -r0.w
add r0.z, r1.x, r1.x
slt r0.z, c15.z, r0.z
lrp r1.x, r0.z, r0.y, -r0.y
mad r0.y, r1.x, c15.w, c15.y
frc r0.y, r0.y
mad r0.y, r0.y, c14.z, c14.w
sincos r1.xy, r0.y
mul r0.y, c16.x, v4.y
mul r0.yz, r1.xxyw, r0.y
mul r1.xy, r1, v3.y
mul r0.xy, r0.x, r0.yzzw
mul r0.zw, r1.xyxy, v0.xyxy
mul r0.w, r0.w, c16.z
mad r0.z, r0.z, c16.z, -r0.w
add r1.x, r0.z, v0.x
mul r0.y, r0.y, r1.x
mad r0.x, r0.x, v0.y, r0.y
add r1.y, r0.x, v0.y
mov r1.zw, v0
dp4 o0.x, r1, c0
dp4 o0.y, r1, c1
dp4 o0.w, r1, c3
dp4 r0.x, c10, v2
slt r0.x, c15.z, r0.x
lrp r2, r0.x, v2, -v2
dp4 r0.x, r2, r2
rsq r0.x, r0.x
mul r0, r2, r0.x
dp4 o2.z, r0, c10
mov o1, r0
dp4 o3.w, r1, c7
dp4 r0.x, r1, c2
mov o4, r1
add r0.y, -r0.x, c12.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c12.y
add r0.x, -r0.x, -c14.y
pow r1.x, r0.x, c12.w
mul r0.x, r1.x, c12.z
mov r0.y, c14.y
mad o5.x, r0.x, -c13.x, -r0.y
mul o2.xyw, c17.xxzy, v3.xyzx
mov o3.xyz, v1
