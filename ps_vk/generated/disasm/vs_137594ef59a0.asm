; VS_137594ef59a0  sha1_dxvk=137594ef59a013ae012885802a7908ba36a6d499  bytes=2004  instrs=28
; used_by: IDI_TREELEAVES_FX.treeleaves.p0
; ctab_consts: 6  max_c=c14  samplers=[]
; preshader: nin=3 nlit=28 nins=8 ops=['dot', 'dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul']

vs_3_0
def c13, 0.1, 1.125, 1, 1.51457
def c14, 0.8, 0.3, 0.2, 0.833333
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2.xyz
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
dp4 r0.x, v0, c2
add r0.y, -r0.x, c9.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c9.y
add r0.x, -r0.x, c13.z
pow r1.x, r0.x, c9.w
mul r0.x, r1.x, c9.z
mov r0.z, c13.z
mad o1.w, r0.x, -c10.x, r0.z
nrm r0.xyz, v0
mul r1.xyz, r0.y, c5
mad r0.xyw, c4.xyz, r0.x, r1.xyz
mad r0.xyz, c6, r0.z, r0.xyw
dp3_sat r0.x, r0, c7
mad r0.x, r0.x, c14.x, c14.y
pow r1.x, r0.x, c13.w
add r0.x, r1.x, c14.z
mul r0.x, r0.x, c14.w
mov r1.xyz, c11
mad r0.xyz, r1, r0.x, c12
add r0.w, c13.x, v1.y
pow r1.x, r0.w, c13.y
mad o2.xyz, r0, r1.x, c8
mov o1.z, r1.x
mov o1.xy, v2
