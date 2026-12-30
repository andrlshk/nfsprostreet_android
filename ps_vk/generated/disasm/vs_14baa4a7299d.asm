; VS_14baa4a7299d  sha1_dxvk=14baa4a7299d01cbf4695a4d5e3b4836bccbcbf6  bytes=336  instrs=6
; used_by: IDI_TUNNEL_FX.lowlod.p0
; ctab_consts: 1  max_c=c3  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
dcl_position v0
dcl_texcoord v1
dcl_texcoord1 v2
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
mov oT0.xy, v1
mov oT0.zw, v2.xyxy
