; VS_f39e95e6d2f9  sha1_dxvk=f39e95e6d2f94c7410aaf82e391fef11226f7cd5  bytes=2416  instrs=35
; used_by: IDI_GLASSREFLECTSHADER_FX.glassreflect.p0
; ctab_consts: 4  max_c=c12  samplers=[]
; preshader: nin=1 nlit=16 nins=26 ops=['dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul', 'mul', 'dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul', 'mul', 'mul', 'mul', 'mul', 'neg', 'mul', 'mul', 'mul', 'mov', 'mov', 'add']

vs_2_0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
dp4 r0.x, v1, v1
rsq r0.x, r0.x
mul r0.xyz, r0.x, v1
add r1.xyz, -v0, c12
nrm r2.xyz, r1
dp3 r0.w, r0, r2
add r0.w, r0.w, r0.w
mad r0.xyz, r2, -r0.w, r0
mul r1.xyz, r0.y, c9.xzyw
mad r0.xyw, c8.xzzy, r0.x, r1.xyz
mad oT1.xyz, c10.xzyw, r0.z, r0.xyw
dp4 oT3.x, c4, v0
dp4 oT3.y, c5, v0
dp4 oT3.z, c6, v0
dp4 oT3.w, c7, v0
mov r0.x, v2.x
mov r0.y, c11.x
lit r0, r0.xxy
mov r0.x, r0.z
mov r1.x, v2.y
mov r1.y, c11.x
lit r1, r1.xxy
mov r0.y, r1.z
mov r1.x, v2.z
mov r1.y, c11.x
lit r1, r1.xxy
mov r0.z, r1.z
mul oD0.xyz, r0, c11.y
mov oD0.w, v2.w
mov oT0, v3.xyxy
mov oT2.xyz, v1
