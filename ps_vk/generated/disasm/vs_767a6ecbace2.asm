; VS_767a6ecbace2  sha1_dxvk=767a6ecbace29027815df3e2fb8910e6bfec6805  bytes=2492  instrs=90
; used_by: IDI_PARTICLES_FX.no_fuzzz.p0
; ctab_consts: 7  max_c=c18  samplers=[]
; preshader: nin=1 nlit=0 nins=3 ops=['dot', 'rsq', 'mul']

vs_1_1
def c15, 0, 0.159155, 0.25, 0.5
def c16, 6.28319, -3.14159, -2.52399e-07, 2.47609e-05
def c17, -0.00138884, 0.0416666, 1, 0.65
def c18, 0.5, -0.5, -0.05, 0.05
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_texcoord1 v3
mad r0.xy, v3.z, c15.y, c15.zwzw
frc r1.xy, r0
mad r0.xy, r1, c16.x, c16.y
mul r0.xy, r0, r0
mad r0.zw, r0.xyxy, c16.z, c16.w
mad r0.zw, r0.xyxy, r0, c17.x
mad r0.zw, r0.xyxy, r0, c17.y
mad r0.zw, r0.xyxy, r0, -c15.w
mad r0.xy, r0, r0.zwzw, c17.z
add r0.z, -r0.y, c17.z
mul r1.xyz, r0.z, c14
mad r2.x, r1.x, c14.x, r0.y
mul r0.xzw, r0.x, c14.xyyz
mad r2.y, r1.y, c14.x, -r0.w
mad r2.z, r1.z, c14.x, r0.z
dp3 r3.x, c7, r2
dp3 r2.x, c8, r2
mad r4.y, r1.y, c14.y, r0.y
mad r5.z, r1.z, c14.z, r0.y
mad r4.x, r1.x, c14.y, r0.w
mad r4.z, r1.z, c14.y, -r0.x
dp3 r3.y, c7, r4
dp3 r2.y, c8, r4
mad r5.x, r1.x, c14.z, -r0.z
mad r5.y, r1.y, c14.z, r0.x
dp3 r3.z, c7, r5
dp3 r2.z, c8, r5
add r0.xyz, r3, -c7
slt r0.w, c15.x, v3.z
mad r0.xyz, r0.w, r0, c7
dp4 r1.x, v0, c4
dp4 r1.y, v0, c5
dp4 r1.z, v0, c6
add r3.xyz, -r1, c11
add r1.xyz, -r1, c13
dp3 r1.w, r3, r3
rsq r1.w, r1.w
mul r3.xyz, r3, r1.w
dp3 r4.x, r3, r0
add r2.xyz, r2, -c8
mad r2.xyz, r0.w, r2, c8
dp3 r4.y, r3, r2
dp3 r4.z, r3, -c9
dp3 r0.w, r1, r1
rsq r0.w, r0.w
mul r1.xyz, r1, r0.w
dp3 r3.x, r1, r0
dp3 r3.y, r1, r2
mul r2.xyz, r2, v3.y
dp3 r3.z, r1, -c9
add r1.xyz, r4, r3
mov oT2.xyz, r3
mul oT4.xyz, r1, c15.w
add r1, v1, v1
max r1, r1, c15.x
min oD0, r1, c17.z
add oT0.xy, v2, c10
mad r0.xyz, r0, v3.x, r2
add r0.xyz, r0, v0
mov r0.w, v0.w
dp4 r1.w, r0, c3
rcp r2.x, r1.w
dp4 r1.x, r0, c0
dp4 r1.y, r0, c1
dp4 r1.z, r0, c2
dp4 r0.w, v0, c3
rcp r2.y, r0.w
dp4 r0.x, v0, c0
dp4 r0.y, v0, c1
mul r2.yz, r2.y, r0.xxyw
mad r2.xy, r1, r2.x, -r2.yzzw
mul r2.xy, r2, r2
add r2.x, r2.y, r2.x
rsq r2.x, r2.x
rcp r2.y, r2.x
min r2.y, r2.y, c17.w
mul r2.x, r2.x, r2.y
dp4 r0.z, v0, c2
add r1, r1, -r0
mad r0, r2.x, r1, r0
rcp r1.x, r0.w
mul r1.yz, r0.xxyw, r1.x
mul r1.x, r0.z, r1.x
mov oPos, r0
mad oT1.xy, r1.yzzw, c18, c18.x
mad r0.x, r1.x, c18.z, c18.w
mov oT1.z, r1.x
max r0.x, r0.x, c15.x
min oT1.w, r0.x, c17.z
mov oD1.xyz, c12
