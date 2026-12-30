; VS_85b7cb2499a0  sha1_dxvk=85b7cb2499a036d275452cb014072cd892640d48  bytes=1940  instrs=33
; used_by: IDI_GRASSCARD_FX.grasscard.p0, IDI_GRASSCARD_FX.grasscard.p0
; ctab_consts: 6  max_c=c14  samplers=[]
; preshader: nin=3 nlit=24 nins=5 ops=['dot', 'mul', 'max', 'min', 'mul']

vs_3_0
def c13, 1, 0, 0, 0
def c14, 1.2, 1.5, 1.32193, 3.25
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_normal v3
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2
dcl_texcoord2 o3
dcl_texcoord3 o4
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
nrm r0.xyz, v3
dp3 r0.x, r0, c8
mul_sat o1.z, r0.x, c14.x
mul r0.x, c14.y, v1.y
pow r1.x, r0.x, c14.z
mul r0.xyz, r1.x, c11
mul o2.xyz, r0, c14.w
mul o3.xyz, r1.x, c12
mov o1.w, r1.x
dp4 o4.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov o4.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c13.x
max r0.xy, r0, c13.y
mad o3.w, r0.x, -r0.y, c13.x
dp4 r0.x, v0, c2
add r0.y, -r0.x, c9.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c9.y
add r0.x, -r0.x, c13.x
pow r1.x, r0.x, c9.w
mul r0.x, r1.x, c9.z
mov r1.x, c13.x
mad o2.w, r0.x, -c10.x, r1.x
mov o1.xy, v2
