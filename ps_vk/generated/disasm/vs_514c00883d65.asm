; VS_514c00883d65  sha1_dxvk=514c00883d65012cc18d130b3c79e71b506a5dff  bytes=1332  instrs=42
; used_by: IDI_WORLDNORMALMAP_FX.worldnormalmap.p0
; ctab_consts: 8  max_c=c17  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c17, 0.00392157, 2.2, 0, 1
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dcl_tangent v7
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
add r0.xyz, -v0, c13
mul r1.xyz, r0.y, c9
mad r0.xyw, c8.xyz, r0.x, r1.xyz
mad oT2.xyz, c10, r0.z, r0.xyw
dp4 r0.x, c11, v5
add r0.x, r0.x, c14.x
dp4 r0.y, c12, v6
add r0.x, r0.x, r0.y
mul r0.x, r0.x, c17.x
log r0.x, r0.x
mul r0.x, r0.x, c17.y
exp oD0.x, r0.x
dp4 r0.x, v0, c2
add r0.y, -r0.x, c15.x
mov oPos.z, r0.x
mul r0.x, r0.y, c15.y
max r0.x, r0.x, c17.z
min r0.x, r0.x, c17.w
add r0.x, -r0.x, c17.w
pow r1.x, r0.x, c15.w
mul r0.x, r1.x, c15.z
mov r0.w, c17.w
mad oD0.z, r0.x, -c16.x, r0.w
dp4 oT4.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov oT4.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c17.w
max r0.xy, r0, c17.z
mad oT2.w, r0.x, -r0.y, c17.w
mov oD0.y, v2.w
mov oT0.xy, v3
mov oT0.zw, v4.xyxy
mov oT1.xyz, v1
mov oT3, v7
