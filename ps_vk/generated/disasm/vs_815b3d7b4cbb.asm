; VS_815b3d7b4cbb  sha1_dxvk=815b3d7b4cbbda11a4865dfcd2b52a7c576a806a  bytes=2432  instrs=30
; used_by: IDI_GLASSREFLECTSHADER_FX.glassreflect.p0
; ctab_consts: 4  max_c=c12  samplers=[]
; preshader: nin=1 nlit=16 nins=26 ops=['dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul', 'mul', 'dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'mul', 'mul', 'mul', 'mul', 'mul', 'neg', 'mul', 'mul', 'mul', 'mov', 'mov', 'add']

vs_3_0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_position o0
dcl_color o1
dcl_texcoord o2
dcl_texcoord1 o3.xyz
dcl_texcoord2 o4.xyz
dcl_texcoord3 o5
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.z, v0, c2
dp4 o0.w, v0, c3
dp4 r0.x, v1, v1
rsq r0.x, r0.x
mul r0.xyz, r0.x, v1
add r1.xyz, c12, -v0
nrm r2.xyz, r1
dp3 r0.w, r0, r2
add r0.w, r0.w, r0.w
mad r0.xyz, r2, -r0.w, r0
mul r1.xyz, r0.y, c9.xzyw
mad r0.xyw, c8.xzzy, r0.x, r1.xyz
mad o3.xyz, c10.xzyw, r0.z, r0.xyw
dp4 o5.x, c4, v0
dp4 o5.y, c5, v0
dp4 o5.z, c6, v0
dp4 o5.w, c7, v0
log r0.x, v2.x
log r0.y, v2.y
log r0.z, v2.z
mul r0.xyz, r0, c11.x
exp r1.x, r0.x
exp r1.y, r0.y
exp r1.z, r0.z
mul o1.xyz, r1, c11.y
mov o1.w, v2.w
mov o2, v3.xyxy
mov o4.xyz, v1
