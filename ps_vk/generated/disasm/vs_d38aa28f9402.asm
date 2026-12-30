; VS_d38aa28f9402  sha1_dxvk=d38aa28f9402ef24d1880f3b3c03aabb69aab8f9  bytes=2436  instrs=31
; used_by: IDI_WATER_FX.water.p0
; ctab_consts: 6  max_c=c17  samplers=[]
; preshader: nin=4 nlit=32 nins=17 ops=['mul', 'dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul', 'add', 'mul', 'add', 'frc', 'mul', 'add', 'cos', 'sin', 'mov']

vs_3_0
def c17, 0.0177, 1, 0.5, 0
dcl_position v0
dcl_color v1
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2.xyz
dcl_texcoord2 o3.xyz
dcl_texcoord3 o4.xy
dcl_texcoord4 o5.xyz
dcl_texcoord5 o6
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
dp3 r0.x, v0, c8
dp3 r0.y, v0, c9
mov r1.xy, c17
mad o1.xy, r0, r1.x, c11
dp4 r0.x, v0, c2
add r0.y, -r0.x, c15.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c15.y
add r0.x, -r0.x, c17.y
pow r1.x, r0.x, c15.w
mul r0.x, r1.x, c15.z
mad o1.w, r0.x, -c16.x, r1.y
dp4 o6.x, v0, c4
dp4 o6.y, v0, c5
dp4 o6.z, v0, c6
dp4 o6.w, v0, c7
add r0.xyz, c14, -v0
dp3 r1.x, r0, c8
dp3 r1.y, r0, c9
dp3 r1.z, r0, c10
dp3 r0.x, r1, r1
rsq r0.x, r0.x
mad r0.xyz, r1, r0.x, c12
mov o2.xyz, r1
mul o5.xyz, r0, c17.z
mov o1.z, v1.w
mov o3.xyz, c12
mov o4.xy, c13
