; VS_f64a610da777  sha1_dxvk=f64a610da77794f728a0c4aae2d053839aff55de  bytes=2792  instrs=38
; used_by: IDI_ALWAYSFACING_FX.grasscard.p0
; ctab_consts: 3  max_c=c12  samplers=[]
; preshader: nin=4 nlit=28 nins=25 ops=['dot', 'rsq', 'mul', 'neg', 'slt', 'slt', 'neg', 'add', 'sge', 'dot', 'dot', 'dot', 'mov', 'dot', 'rsq', 'mul', 'dot', 'dot', 'dot', 'dot', 'rsq', 'mul', 'add', 'dot', 'max']

vs_3_0
def c10, 1, 0, -0.0187293, 0.074261
def c11, -0.212114, 1.57073, -2, 3.14159
def c12, 6.28319, 0.159155, 0.5, -3.14159
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_normal v3
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2.x
mov r0.xy, c10
mul r0.yzw, r0.xxxy, c4.xxyx
mul r1.xyz, c10.xxyw, v3.xyxw
dp3 r0.y, r0.yzw, r1
mad r0.z, |r0.y|, c10.z, c10.w
mad r0.z, r0.z, |r0.y|, c11.x
mad r0.z, r0.z, |r0.y|, c11.y
add r0.w, -|r0.y|, c10.x
slt r0.y, r0.y, -r0.y
rsq r0.w, r0.w
rcp r0.w, r0.w
mul r0.z, r0.z, r0.w
mad r0.w, r0.z, c11.z, c11.w
mad r0.y, r0.w, r0.y, r0.z
add r0.z, -r0.y, c12.x
lrp r1.x, c6.x, r0.y, r0.z
mad r0.y, r1.x, c12.y, c12.z
frc r0.y, r0.y
mad r0.y, r0.y, c12.x, c12.w
sincos r1.xy, r0.y
mul r0.yzw, r1.xyyx, v0.xyxy
mad r1.x, r1.x, v0.x, -r0.y
add r1.y, r0.w, r0.z
mov r1.zw, v0
dp4 o0.x, r1, c0
dp4 o0.y, r1, c1
dp4 o0.w, r1, c3
dp4 r0.y, r1, c2
add r0.z, -r0.y, c8.x
mov o0.z, r0.y
mul_sat r0.y, r0.z, c8.y
add r0.y, -r0.y, c10.x
pow r1.x, r0.y, c8.w
mul r0.y, r1.x, c8.z
mad o2.x, r0.y, -c9.x, r0.x
mov o1.xy, v2
mov o1.z, c7.x
mov o1.w, v1.y
