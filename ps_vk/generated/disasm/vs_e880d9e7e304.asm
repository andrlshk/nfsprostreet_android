; VS_e880d9e7e304  sha1_dxvk=e880d9e7e3042cd565f1faa261cff61436536c6a  bytes=2516  instrs=51
; used_by: IDI_WORLDBONE_FX.world.p0
; ctab_consts: 5  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c71, 4, 1, 0, 0
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
dcl_blendweight v4
dcl_blendindices v5
dcl_tangent v6
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2
dcl_texcoord2 o3
dcl_texcoord3 o4.xyz
dcl_texcoord4 o5
dcl_texcoord5 o6
frc r0.xyz, v5
add r0.xyz, -r0, v5
mul r0.xyz, r0, c71.x
mova a0.xyz, r0
mul r0, c3[a0.y], v4.y
mad r0, c3[a0.x], v4.x, r0
mad r0, c3[a0.z], v4.z, r0
dp3 o2.w, v1, r0
mul r1, c0[a0.y], v4.y
mad r1, c0[a0.x], v4.x, r1
mad r1, c0[a0.z], v4.z, r1
dp3 o3.x, v6, r1
mul r2, c1[a0.y], v4.y
mad r2, c1[a0.x], v4.x, r2
mad r2, c1[a0.z], v4.z, r2
dp3 o3.y, v6, r2
mul r3, c2[a0.y], v4.y
mad r3, c2[a0.x], v4.x, r3
mad r3, c2[a0.z], v4.z, r3
dp3 o3.z, v6, r3
dp3 o3.w, v6, r0
mad r4, v0.xyzx, c71.yyyz, c71.zzzy
dp4 r0.w, r4, r0
dp4 r0.x, r4, r1
dp3 r1.x, v1, r1
dp4 r0.y, r4, r2
dp3 r1.y, v1, r2
dp4 r0.z, r4, r3
dp3 r1.z, v1, r3
dp4 o0.x, r0, c64
dp4 o0.y, r0, c65
dp4 o0.w, r0, c67
dp4 r1.w, r0, c66
mov o1, r0
add r0.x, -r1.w, c69.x
mov o0.z, r1.w
mul_sat r0.x, r0.x, c69.y
add r0.x, -r0.x, c71.y
pow r1.w, r0.x, c69.w
mul r0.x, r1.w, c69.z
mov r0.y, c71.y
mad o4.z, r0.x, -c70.x, r0.y
add r0.xyz, c68, -v0
nrm r2.xyz, r0
dp3 r0.x, -r2, r1
add r0.x, r0.x, r0.x
mad o5.xyz, r1, -r0.x, -r2
mov o2.xyz, r1
mov o4.xy, v3
mov o5.w, c71.z
mov o6, v2
