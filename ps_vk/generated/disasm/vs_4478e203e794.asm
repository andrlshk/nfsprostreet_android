; VS_4478e203e794  sha1_dxvk=4478e203e7942b2e6a1d8fe791cae0d344be6d2d  bytes=1284  instrs=36
; used_by: IDI_TERRAIN_FX.lowlod.p0, IDI_TERRAIN_FX.terrain.p0, IDI_TERRAIN_FX.terrain.p0, IDI_TERRAIN_FX.terrain.p0
; ctab_consts: 7  max_c=c14  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c13, 0, 0, 0, 0
def c14, 1, 0.00392157, 2.2, -0.5
dcl_position v0
dcl_color v1
dcl_normal v2
dcl_texcoord v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dcl_tangent v7
dcl_position o0
dcl_color o1
dcl_texcoord o2
dcl_texcoord1 o3
dcl_texcoord2 o4
dcl_texcoord3 o5
dcl_texcoord4 o6
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
dp4_sat o3.z, v2, c8
dp4 r0.x, v0, c2
add r0.y, -r0.x, c9.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c9.y
add r0.x, -r0.x, c14.x
pow r1.x, r0.x, c9.w
mul r0.x, r1.x, c9.z
mov r1.x, c14.x
mad o3.w, r0.x, -c10.x, r1.x
dp4 r0.x, c11, v6
add r0.x, r0.x, c12.x
mul r0.x, r0.x, c14.y
log r0.x, r0.x
mul r0.x, r0.x, c14.z
exp o1.w, r0.x
add o1.xyz, c14.w, v1
dp4 o6.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov o6.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c14.x
max r0.xy, r0, c13.x
mad o4.w, r0.x, -r0.y, c14.x
mov o2.xy, v3
mov o2.zw, v4.xyxy
mov o3.xy, v5
mov o4.xyz, v2
mov o5, v7
