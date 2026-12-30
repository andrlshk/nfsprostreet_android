; VS_4977fdfeb6f1  sha1_dxvk=4977fdfeb6f1b0e62756be1c38bc665d13b8b83b  bytes=2384  instrs=33
; used_by: IDI_WATER_FX.water.p0
; ctab_consts: 6  max_c=c17  samplers=[]
; preshader: nin=4 nlit=32 nins=17 ops=['mul', 'dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul', 'add', 'mul', 'add', 'frc', 'mul', 'add', 'cos', 'sin', 'mov']

vs_2_0
def c17, 0.0177, 0, 1, 0.5
dcl_position v0
dcl_color v1
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
dp3 r0.x, v0, c8
dp3 r0.y, v0, c9
mov r1.xz, c17
mad oT0.xy, r0, r1.x, c11
dp4 r0.x, v0, c2
add r0.y, -r0.x, c15.x
mov oPos.z, r0.x
mul r0.x, r0.y, c15.y
max r0.x, r0.x, c17.y
min r0.x, r0.x, c17.z
add r0.x, -r0.x, c17.z
pow r1.x, r0.x, c15.w
mul r0.x, r1.x, c15.z
mad oT0.w, r0.x, -c16.x, r1.z
dp4 oT5.x, v0, c4
dp4 oT5.y, v0, c5
dp4 oT5.z, v0, c6
dp4 oT5.w, v0, c7
add r0.xyz, -v0, c14
dp3 r1.x, r0, c8
dp3 r1.y, r0, c9
dp3 r1.z, r0, c10
dp3 r0.x, r1, r1
rsq r0.x, r0.x
mad r0.xyz, r1, r0.x, c12
mov oT1.xyz, r1
mul oT4.xyz, r0, c17.w
mov oT0.z, v1.w
mov oT2.xyz, c12
mov oT3.xy, c13
