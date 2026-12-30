; VS_2f5090ea676f  sha1_dxvk=2f5090ea676f95c45e8df211e9a74f76dd310a24  bytes=2628  instrs=39
; used_by: IDI_WORLDBONE_FX.world.p0
; ctab_consts: 5  max_c=c255  samplers=[]
; preshader: nin=1 nlit=8 nins=1 ops=['mul']

vs_2_0
def c72, 4, 1, 0, 0.2
def c73, 0.833333, 0, 0, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_blendweight v4
dcl_blendindices v5
frc r0.xyz, v5
add r0.xyz, -r0, v5
mul r0.xyz, r0, c72.x
mova a0.xyz, r0
mul r0, v4.y, c0[a0.y]
mad r0, c0[a0.x], v4.x, r0
mad r0, c0[a0.z], v4.z, r0
mad r1, v0.xyzx, c72.yyyz, c72.zzzy
dp4 r2.x, r1, r0
dp3 r0.x, v1, r0
mul r3, v4.y, c1[a0.y]
mad r3, c1[a0.x], v4.x, r3
mad r3, c1[a0.z], v4.z, r3
dp4 r2.y, r1, r3
dp3 r0.y, v1, r3
mul r3, v4.y, c2[a0.y]
mad r3, c2[a0.x], v4.x, r3
mad r3, c2[a0.z], v4.z, r3
dp4 r2.z, r1, r3
dp3 r0.z, v1, r3
mul r3, v4.y, c3[a0.y]
mad r3, c3[a0.x], v4.x, r3
mad r3, c3[a0.z], v4.z, r3
dp4 r2.w, r1, r3
dp3 r0.w, v1, r3
dp4 oPos.x, r2, c64
dp4 oPos.y, r2, c65
dp4 oPos.z, r2, c66
dp4 oPos.w, r2, c67
dp4 r0.x, r0, c68
max r0.x, r0.x, c72.z
min r0.x, r0.x, c72.y
add r0.x, r0.x, c72.w
mul r0.x, r0.x, c73.x
mov r1.xyz, c69
mad r0.xyz, r1, r0.x, c70
add r0.xyz, r0, c71
mul oT2.xyz, r0, v2
mov oT1.xy, v3
