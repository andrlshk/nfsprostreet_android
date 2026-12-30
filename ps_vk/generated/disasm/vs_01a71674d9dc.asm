; VS_01a71674d9dc  sha1_dxvk=01a71674d9dc0fff7e0010a4425d2686b87aa07e  bytes=1036  instrs=30
; used_by: IDI_TUNNEL_FX.tunnel.p0
; ctab_consts: 6  max_c=c13  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c13, 0.00392157, 2.2, 0, 1
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
dp4 r0.x, c8, v5
add r0.x, r0.x, c10.x
dp4 r0.y, c9, v6
add r0.x, r0.x, r0.y
mul r0.x, r0.x, c13.x
log r0.x, r0.x
mul r0.x, r0.x, c13.y
exp oD0.x, r0.x
dp4 r0.x, v0, c2
add r0.y, -r0.x, c11.x
mov oPos.z, r0.x
mul r0.x, r0.y, c11.y
max r0.x, r0.x, c13.z
min r0.x, r0.x, c13.w
add r0.x, -r0.x, c13.w
pow r1.x, r0.x, c11.w
mul r0.x, r1.x, c11.z
mov r0.w, c13.w
mad oD0.z, r0.x, -c12.x, r0.w
dp4 oT3.x, v0, c4
dp4 oT3.y, v0, c5
dp4 oT3.z, v0, c6
dp4 oT3.w, v0, c7
mov oD0.y, v2.w
mov oT0.xy, v3
mov oT0.zw, v4.xyxy
mov oT1.xyz, v1
