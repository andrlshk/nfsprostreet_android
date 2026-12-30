; VS_b7233f2cbd14  sha1_dxvk=b7233f2cbd1471d714cf130e1744d9f598a264d3  bytes=1268  instrs=36
; used_by: IDI_WORLDBAKEDLIGHTING_FX.world.p0, IDI_WORLDBAKEDLIGHTING_FX.world.p0, IDI_WORLDBAKEDLIGHTING_FX.world.p0, IDI_WORLDBAKEDLIGHTING_FX.world.p0
; ctab_consts: 8  max_c=c15  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c15, 0.00392157, 2.2, 1, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_texcoord1 v3
dcl_texcoord2 v4
dcl_texcoord3 v5
dcl_normal v6
dcl_position o0
dcl_color o1
dcl_texcoord o2
dcl_texcoord1 o3
dcl_texcoord2 o4.x
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
add o2.xy, c11, v2
dp4 r0.x, c8, v4
add r0.x, r0.x, c10.x
dp4 r0.y, c9, v5
add r0.x, r0.x, r0.y
mul r0.x, r0.x, c15.x
log r0.x, r0.x
mul r0.x, r0.x, c15.y
exp o1.x, r0.x
dp4 r0.x, v0, c2
add r0.y, -r0.x, c13.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c13.y
add r0.x, -r0.x, c15.z
pow r1.x, r0.x, c13.w
mul r0.x, r1.x, c13.z
mov r0.z, c15.z
mad o1.z, r0.x, -c14.x, r0.z
nrm r0.xyz, v6
dp3 o1.w, r0, c12
dp4 o3.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov o3.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c15.z
max r0.xy, r0, c15.w
mad o4.x, r0.x, -r0.y, c15.z
mov o1.y, v1.w
mov o2.zw, v3.xyxy
