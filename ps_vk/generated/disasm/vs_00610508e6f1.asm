; VS_00610508e6f1  sha1_dxvk=00610508e6f150430869fafa56fced643a3abc98  bytes=1064  instrs=28
; used_by: IDI_TUNNEL_FX.tunnel.p0, IDI_TUNNEL_FX.tunnel.p0, IDI_TUNNEL_FX.tunnel.p0
; ctab_consts: 6  max_c=c13  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c13, 0.00392157, 2.2, 1, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dcl_position o0
dcl_color o1.xyz
dcl_texcoord o2
dcl_texcoord1 o3.xyz
dcl_texcoord3 o4
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
dp4 r0.x, c8, v5
add r0.x, r0.x, c10.x
dp4 r0.y, c9, v6
add r0.x, r0.x, r0.y
mul r0.x, r0.x, c13.x
log r0.x, r0.x
mul r0.x, r0.x, c13.y
exp o1.x, r0.x
dp4 r0.x, v0, c2
add r0.y, -r0.x, c11.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c11.y
add r0.x, -r0.x, c13.z
pow r1.x, r0.x, c11.w
mul r0.x, r1.x, c11.z
mov r0.z, c13.z
mad o1.z, r0.x, -c12.x, r0.z
dp4 o4.x, v0, c4
dp4 o4.y, v0, c5
dp4 o4.z, v0, c6
dp4 o4.w, v0, c7
mov o1.y, v2.w
mov o2.xy, v3
mov o2.zw, v4.xyxy
mov o3.xyz, v1
