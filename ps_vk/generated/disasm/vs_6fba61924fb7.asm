; VS_6fba61924fb7  sha1_dxvk=6fba61924fb7b4b1b3411db09a7ea15ccb4e205e  bytes=1692  instrs=51
; used_by: IDI_PARTICLES_FX.flares.p0
; ctab_consts: 2  max_c=c11  samplers=[]
; preshader: nin=1 nlit=0 nins=3 ops=['dot', 'rsq', 'mul']

vs_1_1
def c7, 0, 0.159155, 0.25, 0.5
def c8, 6.28319, -3.14159, -2.52399e-07, 2.47609e-05
def c9, -0.00138884, 0.0416666, 1, 0
def c10, 0.5, -0.5, -0.05, 0.05
def c11, 1, 0, -5, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_texcoord1 v3
mad r0.xy, v3.z, c7.y, c7.zwzw
frc r1.xy, r0
mad r0.xy, r1, c8.x, c8.y
mul r0.xy, r0, r0
mad r0.zw, r0.xyxy, c8.z, c8.w
mad r0.zw, r0.xyxy, r0, c9.x
mad r0.zw, r0.xyxy, r0, c9.y
mad r0.zw, r0.xyxy, r0, -c7.w
mad r0.xy, r0, r0.zwzw, c9.z
add r0.z, -r0.y, c9.z
mul r1.xyz, r0.z, c6
mad r2.x, r1.x, c6.x, r0.y
mul r0.xzw, r0.x, c6.xyyz
mad r2.y, r1.y, c6.x, -r0.w
mad r2.z, r1.z, c6.x, r0.z
dp3 r3.x, c5, r2
dp3 r2.x, c4, r2
mad r4.y, r1.y, c6.y, r0.y
mad r5.z, r1.z, c6.z, r0.y
mad r4.x, r1.x, c6.y, r0.w
mad r4.z, r1.z, c6.y, -r0.x
dp3 r3.y, c5, r4
dp3 r2.y, c4, r4
mad r5.x, r1.x, c6.z, -r0.z
mad r5.y, r1.y, c6.z, r0.x
dp3 r3.z, c5, r5
dp3 r2.z, c4, r5
add r0.xyz, r3, -c5
slt r0.w, c7.x, v3.z
mad r0.xyz, r0.w, r0, c5
mul r0.xyz, r0, v3.y
add r1.xyz, r2, -c4
mad r1.xyz, r0.w, r1, c4
mad r0.xyz, r1, v3.x, r0
add r0.xyz, r0, v0
mov r0.w, v0.w
dp4 r1.x, r0, c0
dp4 r1.y, r0, c1
dp4 r1.w, r0, c3
dp4 r1.z, r0, c2
rcp r0.x, r1.w
mov oPos, r1
mul r0.y, r1.z, r0.x
mul r0.xz, r1.xyyw, r0.x
mad oT1.xy, r0.xzzw, c10, c10.x
mad r0.x, r0.y, c10.z, c10.w
mov oT1.z, r0.y
max r0.x, r0.x, c7.x
min oT1.w, r0.x, c9.z
mov oD0, v1
mad oT0, v2.xyzx, c11.xxxy, c11.yyyz
