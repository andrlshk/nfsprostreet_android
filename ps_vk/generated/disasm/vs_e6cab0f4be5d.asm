; VS_e6cab0f4be5d  sha1_dxvk=e6cab0f4be5db870d59640425885a25f7524a2bc  bytes=2056  instrs=32
; used_by: IDI_TREELEAVES_FX.treeleaves.p0
; ctab_consts: 6  max_c=c15  samplers=[]
; preshader: nin=3 nlit=28 nins=8 ops=['dot', 'dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul']

vs_2_0
def c13, 0.1, 1.125, 0, 1
def c14, 0.8, 0.3, 1.51457, 0.2
def c15, 0.833333, 0, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
dp4 r0.x, v0, c2
add r0.y, -r0.x, c9.x
mov oPos.z, r0.x
mul r0.x, r0.y, c9.y
max r0.x, r0.x, c13.z
min r0.x, r0.x, c13.w
add r0.x, -r0.x, c13.w
pow r1.x, r0.x, c9.w
mul r0.x, r1.x, c9.z
mov r0.w, c13.w
mad oT0.w, r0.x, -c10.x, r0.w
nrm r0.xyz, v0
mul r1.xyz, r0.y, c5
mad r0.xyw, c4.xyz, r0.x, r1.xyz
mad r0.xyz, c6, r0.z, r0.xyw
dp3 r0.x, r0, c7
max r0.x, r0.x, c13.z
min r0.x, r0.x, c13.w
mad r0.x, r0.x, c14.x, c14.y
pow r1.x, r0.x, c14.z
add r0.x, r1.x, c14.w
mul r0.x, r0.x, c15.x
mov r1.xyz, c11
mad r0.xyz, r1, r0.x, c12
add r0.w, v1.y, c13.x
pow r1.x, r0.w, c13.y
mad oT1.xyz, r0, r1.x, c8
mov oT0.z, r1.x
mov oT0.xy, v2
