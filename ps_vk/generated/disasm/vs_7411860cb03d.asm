; VS_7411860cb03d  sha1_dxvk=7411860cb03d20dff4884e8ed45889731c5e7f88  bytes=572  instrs=19
; used_by: IDI_GLASSREFLECTSHADER_FX.lowlod.p0
; ctab_consts: 2  max_c=c4  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
dcl_position v0
dcl_color v1
dcl_texcoord v2
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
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
mov oT0.xy, v2
