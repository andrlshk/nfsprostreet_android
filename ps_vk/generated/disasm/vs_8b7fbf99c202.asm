; VS_8b7fbf99c202  sha1_dxvk=8b7fbf99c202c7fb86e5391aafb0cce7c60a2d3e  bytes=1560  instrs=52
; used_by: IDI_PARTICLES_FX.streak_flares.p0, IDI_PARTICLES_FX.streak_flares.p0
; ctab_consts: 3  max_c=c11  samplers=[]
; preshader: nin=1 nlit=0 nins=2 ops=['neg', 'add']

vs_1_1
def c10, 0.1, 0, 10, 1
def c11, 0.5, -1000, 1000, -5
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_texcoord1 v3
slt r0.x, -v3.y, v3.y
slt r0.y, v3.y, -v3.y
add r0.x, r0.x, -r0.y
max r0.yz, -v3.xxyw, v3.xxyw
min r0.y, r0.z, r0.y
mul r1.xyz, r0.y, c10.x
mov r1.w, c10.y
add r1, r1, v0
dp4 r0.y, r1, c0
dp4 r0.z, r1, c1
dp4 r1.x, v0, c0
dp4 r1.y, v0, c1
add r0.yz, r0, -r1.xxyw
mul r0.yz, r0, r0
add r0.y, r0.z, r0.y
rsq r0.y, r0.y
rcp r0.y, r0.y
dp4 r1.w, v0, c3
rcp r0.z, r1.w
dp4 r1.z, v0, c2
mul r2.xyz, r1, r0.z
dp4 r3.w, v0, c7
rcp r0.z, r3.w
dp4 r3.x, v0, c4
dp4 r3.y, v0, c5
dp4 r3.z, v0, c6
mad r2.xyz, r3, r0.z, -r2
dp3 r0.z, r2, r2
rsq r0.z, r0.z
mul r2.xy, r2, r0.z
rcp r0.z, r0.z
mov r2.z, -r2.y
mul r0.yw, r0.y, r2.xzzx
add r1, r1, -r3
slt r2.xyz, c10.y, v3.wxyw
mad r1, r2.y, r1, r3
mad r1.xy, r0.x, r0.ywzw, r1
add r1, r1, c11.y
mad oPos, r2.x, r1, c11.z
mad r0.x, r2.y, c11.x, c11.x
mad r1, v1, r0.x, -v1
mad oD0, r2.x, r1, v1
mul r0.x, r0.z, c10.z
max r0.x, r0.x, c10.y
min r0.x, r0.x, c10.w
mad r0.x, r2.y, -r0.x, r0.x
mov r1.x, c9.x
mad r0.y, r2.z, r1.x, c8.w
add r0.z, -r2.y, c10.w
add r0.xyz, r0, -v2
mad oT0.xyz, r2.x, r0, v2
mov oT0.w, c11.w
