; VS_0c5c07cede51  sha1_dxvk=0c5c07cede517ea2a56256f96f53cae802909e64  bytes=1264  instrs=40
; used_by: IDI_TERRAIN_FX.terrain.p0
; ctab_consts: 7  max_c=c14  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c13, 0, 1, 0.00392157, 2.2
def c14, -0.5, 0, 0, 0
dcl_position v0
dcl_color v1
dcl_normal v2
dcl_texcoord v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dcl_tangent v7
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
dp4 r0.x, v2, c8
max r0.x, r0.x, c13.x
min oT1.z, r0.x, c13.y
dp4 r0.x, v0, c2
add r0.y, -r0.x, c9.x
mov oPos.z, r0.x
mul r0.x, r0.y, c9.y
max r0.x, r0.x, c13.x
min r0.x, r0.x, c13.y
add r0.x, -r0.x, c13.y
pow r1.x, r0.x, c9.w
mul r0.x, r1.x, c9.z
mov r0.y, c13.y
mad oT1.w, r0.x, -c10.x, r0.y
dp4 r0.x, c11, v6
add r0.x, r0.x, c12.x
mul r0.x, r0.x, c13.z
log r0.x, r0.x
mul r0.x, r0.x, c13.w
exp oD0.w, r0.x
add oD0.xyz, v1, c14.x
dp4 oT4.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov oT4.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c13.y
max r0.xy, r0, c13.x
mad oT2.w, r0.x, -r0.y, c13.y
mov oT0.xy, v3
mov oT0.zw, v4.xyxy
mov oT1.xy, v5
mov oT2.xyz, v2
mov oT3, v7
