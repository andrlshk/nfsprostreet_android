; VS_88c302a9701d  sha1_dxvk=88c302a9701d9b66dbbdd6754827c3ef566ec726  bytes=1808  instrs=27
; used_by: IDI_CROWD_FX.crowd.p0
; ctab_consts: 2  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c64, 60, 0.5, 0.159155, 0
def c65, 6.28319, -3.14159, 1, -1
def c66, 0, 1, 0, 0
def c67, -1.5501e-06, -2.17014e-05, 0.00260417, 0.000260417
def c68, -0.0208333, -0.125, 1, 0.5
dcl_position v0
dcl_color v1
dcl_texcoord v2
mad r0.x, v1.w, c64.x, c64.y
frc r0.y, r0.x
add r0.z, r0.x, -r0.y
slt r0.y, -r0.y, r0.y
slt r0.x, r0.x, -r0.x
mad r0.x, r0.x, r0.y, r0.z
mova a0.x, r0.x
mov r0.zw, c0[a0.x]
mad r0.x, r0.w, c64.z, c64.y
frc r0.x, r0.x
mad r0.x, r0.x, c65.x, c65.y
sincos r1.xy, r0.x, c67, c68
mul r0.xy, r1, c65.zwzw
mov r1.xy, r1.yxzw
mov r0.w, c0[a0.x].x
dp3 r2.x, v0.xyw, r0.xyw
mov r1.z, c0[a0.x].y
mad r0, r0.z, c66.xxxy, c66.xxyx
dp3 r2.y, v0.xyw, r1
dp4 r2.z, v0, r0
mov r2.w, v0.w
dp4 oPos.x, r2, c60
dp4 oPos.y, r2, c61
dp4 oPos.z, r2, c62
dp4 oPos.w, r2, c63
mov oT0.xy, v2
mov oD0, v1
