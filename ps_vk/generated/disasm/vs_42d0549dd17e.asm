; VS_42d0549dd17e  sha1_dxvk=42d0549dd17e08a15fdc1d1ce470c0551b16eb83  bytes=3468  instrs=103
; used_by: IDI_UCAP_FX.main_1_1.p0
; ctab_consts: 10  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
def c94, 0, 4, 1, 10
dcl_position v0
dcl_texcoord v1
dcl_blendweight v2
dcl_blendindices v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dcl_texcoord4 v7
dp4 r0.x, c68, v4
dp4 r0.y, c69, v5
add r0.x, r0.x, r0.y
dp4 r0.y, c70, v6
add r0.x, r0.x, r0.y
dp4 r0.y, c71, v7
add r0.x, r0.x, r0.y
dp4 r1.x, c72, v4
dp4 r1.y, c73, v5
add r1.x, r1.x, r1.y
dp4 r1.y, c74, v6
add r1.x, r1.x, r1.y
dp4 r1.y, c75, v7
add r0.y, r1.x, r1.y
dp4 r1.x, c76, v4
dp4 r1.y, c77, v5
add r1.x, r1.x, r1.y
dp4 r1.y, c78, v6
add r1.x, r1.x, r1.y
dp4 r1.y, c79, v7
add r0.z, r1.x, r1.y
frc r6.y, v3.z
mov r1.z, r6.y
frc r1.xy, v3
add r1.xyz, -r1, v3
mul r1.xyz, r1, c94.y
mov a0.x, r1.y
mul r2, v2.y, c3[a0.x]
mov a0.x, r1.x
mad r2, c3[a0.x], v2.x, r2
mov a0.x, r1.z
mad r2, c3[a0.x], v2.z, r2
mov r0.w, c94.z
dp4 r2.w, r0, r2
mov a0.x, r1.y
mul r3, v2.y, c0[a0.x]
mov a0.x, r1.x
mad r3, c0[a0.x], v2.x, r3
mov a0.x, r1.z
mad r3, c0[a0.x], v2.z, r3
dp4 r2.x, r0, r3
mov a0.x, r1.y
mul r4, v2.y, c1[a0.x]
mov a0.x, r1.x
mad r4, c1[a0.x], v2.x, r4
mov a0.x, r1.z
mad r4, c1[a0.x], v2.z, r4
dp4 r2.y, r0, r4
mov a0.x, r1.y
mul r5, v2.y, c2[a0.x]
mov a0.x, r1.x
mad r5, c2[a0.x], v2.x, r5
mov a0.x, r1.z
mad r1, c2[a0.x], v2.z, r5
dp4 r2.z, r0, r1
dp4 oPos.x, r2, c64
dp4 oPos.y, r2, c65
dp4 oPos.z, r2, c66
dp4 oPos.w, r2, c67
dp4 r0.x, c80, v4
dp4 r0.y, c81, v5
add r0.x, r0.x, r0.y
dp4 r0.y, c82, v6
add r0.x, r0.x, r0.y
dp4 r0.y, c83, v7
add r0.x, r0.x, r0.y
dp4 r2.x, c84, v4
dp4 r2.y, c85, v5
add r2.x, r2.x, r2.y
dp4 r2.y, c86, v6
add r2.x, r2.x, r2.y
dp4 r2.y, c87, v7
add r0.y, r2.x, r2.y
dp4 r2.x, c88, v4
dp4 r2.y, c89, v5
add r2.x, r2.x, r2.y
dp4 r2.y, c90, v6
add r2.x, r2.x, r2.y
dp4 r2.y, c91, v7
add r0.z, r2.x, r2.y
dp3 r2.x, r0, r0
rsq r2.x, r2.x
mov r0.w, c94.x
mul r0, r0, r2.x
dp4 r2.x, r0, r3
dp4 r2.y, r0, r4
dp4 r2.z, r0, r1
add r0.xyz, -v0, c92
dp3 r0.w, r0, r0
rsq r0.w, r0.w
mul r0.xyz, r0, r0.w
dp3 r0.w, r0, r2
add r1.x, r0.w, r0.w
max r0.w, r0.w, c94.x
mad r0.xyz, r2, -r1.x, r0
mov oT3.xyz, r2
mov oT1.xyz, -r0
min r0.x, r0.w, c94.z
min r0.x, r0.x, c93.x
mul r0.x, r0.x, c93.z
mul oT2, r0.x, c94.w
mov oT0.xy, v1
mov oT1.w, c94.x
