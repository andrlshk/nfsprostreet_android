; VS_ff507989132b  sha1_dxvk=ff507989132b12e866d5bb89dc0c6e8843ab1c33  bytes=612  instrs=19
; used_by: IDI_WORLD_FX.lowlod.p0
; ctab_consts: 3  max_c=c5  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
dcl_position v0
dcl_color v1
dcl_texcoord v2
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
add oT0.xy, v2, c5
mov r0.x, v1.x
mov r0.y, c4.x
lit r0, r0.xxy
mov r0.x, r0.z
mov r1.x, v1.y
mov r1.y, c4.x
lit r1, r1.xxy
mov r0.y, r1.z
mov r1.x, v1.z
mov r1.y, c4.x
lit r1, r1.xxy
mov r0.z, r1.z
mul oD0.xyz, r0, c4.y
mov oD0.w, v1.w
