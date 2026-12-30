; VS_21cb96aa10d6  sha1_dxvk=21cb96aa10d62b0fd89656c2eaeb15769e5ab823  bytes=828  instrs=22
; used_by: IDI_GHOSTCAR_FX.NoMatrixPalette.p0
; ctab_consts: 6  max_c=c11  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c11, 10, 0, 1, 0
dcl_position v0
dcl_normal v1
mad r0, v0.xyzx, c11.xxxy, c11.yyyz
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 oPos.z, r0, c2
dp4 oPos.w, r0, c3
add r0.xyz, -v0, c7
nrm r1.xyz, r0
dp3 r0.x, -r1, v1
add r0.x, r0.x, r0.x
mad r0.xyz, v1, -r0.x, -r1
dp3 r0.w, r1, v1
dp3 oT0.x, r0, c4
dp3 oT0.y, r0, c5
dp3 oT0.z, r0, c6
max r0.x, r0.w, c11.y
mov oT0.w, r0.w
min r0.x, r0.x, c11.z
min r0.x, r0.x, c10.y
mul r0.x, r0.x, c10.w
mov r1.xyz, c9
mad oD0.xyz, r0.x, r1, c8
mov oD0.w, c11.y
