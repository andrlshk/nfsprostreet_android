; VS_f5f532073b7c  sha1_dxvk=f5f532073b7c71a83278946f691a46467328a540  bytes=1384  instrs=40
; used_by: IDI_WORLDENVIROMAP_FX.worldenviromap.p0, IDI_WORLDENVIROMAP_FX.worldenviromap.p0, IDI_WORLDENVIROMAP_FX.worldenviromap.p0, IDI_WORLDENVIROMAP_FX.worldenviromap.p0, IDI_WORLDNORMALMAP_FX.worldnormalmap.p0, IDI_WORLDNORMALMAP_FX.worldnormalmap.p0, IDI_WORLDNORMALMAP_FX.worldnormalmap.p0
; ctab_consts: 8  max_c=c17  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c17, 0.00392157, 2.2, 1, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dcl_tangent v7
dcl_position o0
dcl_color o1.xyz
dcl_texcoord o2
dcl_texcoord1 o3.xyz
dcl_texcoord2 o4
dcl_texcoord3 o5
dcl_texcoord4 o6
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
add r0.xyz, c13, -v0
mul r1.xyz, r0.y, c9
mad r0.xyw, c8.xyz, r0.x, r1.xyz
mad o4.xyz, c10, r0.z, r0.xyw
dp4 r0.x, c11, v5
add r0.x, r0.x, c14.x
dp4 r0.y, c12, v6
add r0.x, r0.x, r0.y
mul r0.x, r0.x, c17.x
log r0.x, r0.x
mul r0.x, r0.x, c17.y
exp o1.x, r0.x
dp4 r0.x, v0, c2
add r0.y, -r0.x, c15.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c15.y
add r0.x, -r0.x, c17.z
pow r1.x, r0.x, c15.w
mul r0.x, r1.x, c15.z
mov r0.z, c17.z
mad o1.z, r0.x, -c16.x, r0.z
dp4 o6.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov o6.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c17.z
max r0.xy, r0, c17.w
mad o4.w, r0.x, -r0.y, c17.z
mov o1.y, v2.w
mov o2.xy, v3
mov o2.zw, v4.xyxy
mov o3.xyz, v1
mov o5, v7
