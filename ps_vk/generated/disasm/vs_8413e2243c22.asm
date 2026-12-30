; VS_8413e2243c22  sha1_dxvk=8413e2243c22d74b46743f2a626daa17e02c68dd  bytes=1972  instrs=41
; used_by: IDI_WORLDDEPTH_FX.skinned.p0
; ctab_consts: 2  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
def c68, 4, 1, 0, 0
dcl_position v0
dcl_blendweight v1
dcl_blendindices v2
frc r4.y, v2.z
mov r0.z, r4.y
frc r0.xy, v2
add r0.xyz, -r0, v2
mul r0.xyz, r0, c68.x
mov a0.x, r0.y
mul r1, v1.y, c0[a0.x]
mov a0.x, r0.x
mad r1, c0[a0.x], v1.x, r1
mov a0.x, r0.z
mad r1, c0[a0.x], v1.z, r1
mad r2, v0.xyzx, c68.yyyz, c68.zzzy
dp4 r1.x, r2, r1
mov a0.x, r0.y
mul r3, v1.y, c1[a0.x]
mov a0.x, r0.x
mad r3, c1[a0.x], v1.x, r3
mov a0.x, r0.z
mad r3, c1[a0.x], v1.z, r3
dp4 r1.y, r2, r3
mov a0.x, r0.y
mul r3, v1.y, c2[a0.x]
mov a0.x, r0.x
mad r3, c2[a0.x], v1.x, r3
mov a0.x, r0.z
mad r3, c2[a0.x], v1.z, r3
dp4 r1.z, r2, r3
mov a0.x, r0.y
mul r3, v1.y, c3[a0.x]
mov a0.x, r0.x
mad r3, c3[a0.x], v1.x, r3
mov a0.x, r0.z
mad r0, c3[a0.x], v1.z, r3
dp4 r1.w, r2, r0
dp4 r0.x, r1, c64
dp4 r0.y, r1, c65
dp4 r0.z, r1, c66
dp4 r0.w, r1, c67
mov oPos, r0
mov oT0, r0
mov oT1.xy, c68.z
