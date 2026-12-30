; VS_d62e8aa08c52  sha1_dxvk=d62e8aa08c52a8b180799f23a0ecf128daa2be24  bytes=1388  instrs=59
; used_by: IDI_WORLDREFLECT_FX.dryroad.p0, IDI_WORLDREFLECT_FX.raining_on_road.p0
; ctab_consts: 4  max_c=c9  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c7, 1, 0, 1.3, 0.25
def c8, 0.5, -0.25, 3, 3.20367
def c9, 2.83258, 2, -1, 0.2
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_tangent v4
mad r0, v2.x, c7.xxy, c7.yyz
lit r0, r0
mov r0.x, r0.z
mad r1, v2.yyx, c7.xxy, c7.yyz
lit r1, r1
mov r0.y, r1.z
mad r1, v2.zzx, c7.xxy, c7.yyz
lit r1, r1
mov r0.z, r1.z
add oD0.xyz, r0, r0
mul r0.xy, v0, c7.w
sge r0.xy, r0, -r0
mad r0.xy, r0, c8.x, c8.y
rcp r0.z, r0.x
mul r0.z, r0.z, v0.x
frc r0.z, r0.z
mad r0.x, r0.x, r0.z, c8.z
mul r0.x, r0.x, c8.w
exp r0.x, r0.x
rcp r0.z, r0.y
mul r0.z, r0.z, v0.y
frc r0.z, r0.z
mad r0.y, r0.y, r0.z, c8.z
mul r0.y, r0.y, c9.x
exp r0.y, r0.y
mul r0.x, r0.x, r0.y
sge r0.y, r0.x, -r0.x
mad r0.y, r0.y, c9.y, c9.z
rcp r0.z, r0.y
mul r0.x, r0.x, r0.z
frc r0.x, r0.x
mul r0.x, r0.y, r0.x
mul r0.x, r0.x, r0.x
mul oD0.w, r0.x, c8.z
dp4 r0.x, v0, c0
dp4 r1.x, v0, c1
dp4 r1.y, v0, c2
mov r0.yz, -r1.xxyw
dp4 r1.z, v0, c3
add r0.yw, r0.xxzy, r1.z
mov oPos.x, r0.x
add r0.x, r0.z, c4.x
mul oT1.xy, r0.ywzw, c8.x
mul r0.x, r0.x, c4.y
max r0.x, r0.x, c7.y
min r0.x, r0.x, c7.x
add r0.x, -r0.x, c7.x
pow r1.w, r0.x, c4.w
mul r0.x, r1.w, c4.z
mov r2.x, c7.x
mad oFog, r0.x, -c5.x, r2.x
mov oPos.yzw, r1.xxyz
mov oT1.zw, r1.xyyz
mov oT0.xy, v3
mul oT0.zw, v0.xyxy, c9.w
mov oT2, v4
mov oT3, v0
mov oT4.xyz, v1
mov oT5.xyz, c6
