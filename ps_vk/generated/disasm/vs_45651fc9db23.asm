; VS_45651fc9db23  sha1_dxvk=45651fc9db239ae7eb6705a5a23c11c4ea7bbeed  bytes=1296  instrs=36
; used_by: IDI_ROADLIGHTMAP_FX.main.p0, IDI_ROADLIGHTMAP_FX.main.p0, IDI_ROADLIGHTMAP_FX.main.p0, IDI_ROADLIGHTMAP_FX.main.p0, IDI_ROAD_FX.world.p0, IDI_ROAD_FX.world.p0, IDI_ROAD_FX.world.p0, IDI_ROAD_FX.world.p0
; ctab_consts: 8  max_c=c14  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c14, 0.00392157, 2.2, 1, 0
dcl_position v0
dcl_color v1
dcl_normal v2
dcl_texcoord v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dcl_position o0
dcl_color o1.xyz
dcl_texcoord o2
dcl_texcoord1 o3.xyz
dcl_texcoord2 o4
dcl_texcoord3 o5.xyz
dcl_texcoord4 o6
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
add o5.xyz, c9, -v0
dp4 r0.x, c12, v6
add r0.x, r0.x, c13.x
mul r0.x, r0.x, c14.x
log r0.x, r0.x
mul r0.x, r0.x, c14.y
exp o1.x, r0.x
dp4 r0.x, v0, c2
add r0.y, -r0.x, c10.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c10.y
add r0.x, -r0.x, c14.z
pow r1.x, r0.x, c10.w
mul r0.x, r1.x, c10.z
mov r0.z, c14.z
mad o1.z, r0.x, -c11.x, r0.z
dp3 o4.w, v2, c8
dp4 o6.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov o6.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c14.z
max r0.xy, r0, c14.w
mad o3.z, r0.x, -r0.y, c14.z
mov o1.y, v1.w
mov o2.xy, v3
mov o2.zw, v4.xyxy
mov o3.xy, v5
mov o4.xyz, v2
