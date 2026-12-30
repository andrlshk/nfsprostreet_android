; VS_20093e686c52  sha1_dxvk=20093e686c523a9ef3391034bb4977ac75faf91f  bytes=1420  instrs=55
; used_by: IDI_WORLDREFLECT_FX.lowlod.p0, IDI_WORLDREFLECT_FX.raining_on_road.p0, IDI_WORLDREFLECT_FX.dryroad.p0
; ctab_consts: 4  max_c=c9  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c7, 1.3, 0.25, 0.5, -0.25
def c8, 3, 3.20367, 2.83258, 1
def c9, 2, -1, 0.2, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_tangent v4
dcl_position o0
dcl_color o1
dcl_texcoord o2
dcl_texcoord1 o3
dcl_texcoord2 o4
dcl_texcoord3 o5
dcl_texcoord4 o6.xyz
dcl_fog o7.x
dcl_texcoord5 o8.xyz
log r0.x, v2.x
log r0.y, v2.y
log r0.z, v2.z
mul r0.xyz, r0, c7.x
exp r1.x, r0.x
exp r1.y, r0.y
exp r1.z, r0.z
add o1.xyz, r1, r1
mul r0.xy, c7.y, v0
sge r0.xy, r0, -r0
mad r0.xy, r0, c7.z, c7.w
rcp r0.z, r0.x
mul r0.z, r0.z, v0.x
frc r0.z, r0.z
mad r0.x, r0.x, r0.z, c8.x
mul r0.x, r0.x, c8.y
exp r0.x, r0.x
rcp r0.z, r0.y
mul r0.z, r0.z, v0.y
frc r0.z, r0.z
mad r0.y, r0.y, r0.z, c8.x
mul r0.y, r0.y, c8.z
exp r0.y, r0.y
mul r0.x, r0.x, r0.y
sge r0.y, r0.x, -r0.x
mad r0.y, r0.y, c9.x, c9.y
rcp r0.z, r0.y
mul r0.x, r0.x, r0.z
frc r0.x, r0.x
mul r0.x, r0.y, r0.x
mul r0.x, r0.x, r0.x
mul o1.w, r0.x, c8.x
dp4 r0.x, v0, c0
dp4 r1.x, v0, c1
dp4 r1.y, v0, c2
mov r0.yz, -r1.xxyw
dp4 r1.z, v0, c3
add r0.yw, r0.xxzy, r1.z
mov o0.x, r0.x
add r0.x, r0.z, c4.x
mul o3.xy, r0.ywzw, c7.z
mul_sat r0.x, r0.x, c4.y
add r0.x, -r0.x, c8.w
pow r1.w, r0.x, c4.w
mul r0.x, r1.w, c4.z
mov r0.w, c8.w
mad o7.x, r0.x, -c5.x, r0.w
mov o0.yzw, r1.xxyz
mov o3.zw, r1.xyyz
mov o2.xy, v3
mul o2.zw, c9.z, v0.xyxy
mov o4, v4
mov o5, v0
mov o6.xyz, v1
mov o8.xyz, c6
