; VS_e8c6def447cb  sha1_dxvk=e8c6def447cb144ca84c16097270fd574e88e8f6  bytes=1244  instrs=38
; used_by: IDI_ROADLIGHTMAP_FX.main.p0, IDI_ROAD_FX.world.p0
; ctab_consts: 8  max_c=c14  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c14, 0.00392157, 2.2, 0, 1
dcl_position v0
dcl_color v1
dcl_normal v2
dcl_texcoord v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
add oT3.xyz, -v0, c9
dp4 r0.x, c12, v6
add r0.x, r0.x, c13.x
mul r0.x, r0.x, c14.x
log r0.x, r0.x
mul r0.x, r0.x, c14.y
exp oD0.x, r0.x
dp4 r0.x, v0, c2
add r0.y, -r0.x, c10.x
mov oPos.z, r0.x
mul r0.x, r0.y, c10.y
max r0.x, r0.x, c14.z
min r0.x, r0.x, c14.w
add r0.x, -r0.x, c14.w
pow r1.x, r0.x, c10.w
mul r0.x, r1.x, c10.z
mov r0.w, c14.w
mad oD0.z, r0.x, -c11.x, r0.w
dp3 oT2.w, v2, c8
dp4 oT4.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov oT4.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c14.w
max r0.xy, r0, c14.z
mad oT1.z, r0.x, -r0.y, c14.w
mov oD0.y, v1.w
mov oT0.xy, v3
mov oT0.zw, v4.xyxy
mov oT1.xy, v5
mov oT2.xyz, v2
