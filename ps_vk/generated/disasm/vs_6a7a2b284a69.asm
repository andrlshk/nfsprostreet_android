; VS_6a7a2b284a69  sha1_dxvk=6a7a2b284a69a48bc1f5e45eb339058e34bcfa77  bytes=2632  instrs=37
; used_by: IDI_WORLDBONE_FX.lowlod.p0
; ctab_consts: 5  max_c=c255  samplers=[]
; preshader: nin=1 nlit=8 nins=1 ops=['mul']

vs_3_0
def c72, 4, 1, 0, 0.2
def c73, 0.833333, 0, 0, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_blendweight v4
dcl_blendindices v5
dcl_position o0
dcl_texcoord1 o1.xy
dcl_texcoord2 o2.xyz
frc r0.xyz, v5
add r0.xyz, -r0, v5
mul r0.xyz, r0, c72.x
mova a0.xyz, r0
mul r0, c0[a0.y], v4.y
mad r0, c0[a0.x], v4.x, r0
mad r0, c0[a0.z], v4.z, r0
mad r1, v0.xyzx, c72.yyyz, c72.zzzy
dp4 r2.x, r1, r0
dp3 r0.x, v1, r0
mul r3, c1[a0.y], v4.y
mad r3, c1[a0.x], v4.x, r3
mad r3, c1[a0.z], v4.z, r3
dp4 r2.y, r1, r3
dp3 r0.y, v1, r3
mul r3, c2[a0.y], v4.y
mad r3, c2[a0.x], v4.x, r3
mad r3, c2[a0.z], v4.z, r3
dp4 r2.z, r1, r3
dp3 r0.z, v1, r3
mul r3, c3[a0.y], v4.y
mad r3, c3[a0.x], v4.x, r3
mad r3, c3[a0.z], v4.z, r3
dp4 r2.w, r1, r3
dp3 r0.w, v1, r3
dp4 o0.x, r2, c64
dp4 o0.y, r2, c65
dp4 o0.z, r2, c66
dp4 o0.w, r2, c67
dp4_sat r0.x, r0, c68
add r0.x, r0.x, c72.w
mul r0.x, r0.x, c73.x
mov r1.xyz, c69
mad r0.xyz, r1, r0.x, c70
add r0.xyz, r0, c71
mul o2.xyz, r0, v2
mov o1.xy, v3
