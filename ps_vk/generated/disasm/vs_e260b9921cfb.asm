; VS_e260b9921cfb  sha1_dxvk=e260b9921cfb988398353507ef694eff6213c3a6  bytes=4236  instrs=134
; used_by: IDI_UCAP_FX.main.p0
; ctab_consts: 12  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c120, 0, 4, 1, 0
dcl_position v0
dcl_texcoord v1
dcl_blendweight v2
dcl_blendindices v3
dcl_texcoord1 v4
dcl_texcoord2 v5
dcl_texcoord3 v6
dcl_texcoord4 v7
dcl_texcoord5 v8
dcl_texcoord6 v9
dcl_texcoord7 v10
dcl_texcoord8 v11
dcl_position o0
dcl_texcoord o1.xy
dcl_texcoord1 o2
dcl_texcoord2 o3
dcl_texcoord3 o4.xyz
dp4 r0.x, c64, v4
dp4 r0.y, c65, v5
add r0.x, r0.x, r0.y
dp4 r0.y, c66, v6
add r0.x, r0.x, r0.y
dp4 r0.y, c67, v7
add r0.x, r0.x, r0.y
dp4 r0.y, c68, v8
add r0.x, r0.x, r0.y
dp4 r0.y, c69, v9
add r0.x, r0.x, r0.y
dp4 r0.y, c70, v10
add r0.x, r0.x, r0.y
dp4 r0.y, c71, v11
add r0.x, r0.x, r0.y
dp4 r1.x, c72, v4
dp4 r1.y, c73, v5
add r1.x, r1.x, r1.y
dp4 r1.y, c74, v6
add r1.x, r1.x, r1.y
dp4 r1.y, c75, v7
add r1.x, r1.x, r1.y
dp4 r1.y, c76, v8
add r1.x, r1.x, r1.y
dp4 r1.y, c77, v9
add r1.x, r1.x, r1.y
dp4 r1.y, c78, v10
add r1.x, r1.x, r1.y
dp4 r1.y, c79, v11
add r0.y, r1.x, r1.y
dp4 r1.x, c80, v4
dp4 r1.y, c81, v5
add r1.x, r1.x, r1.y
dp4 r1.y, c82, v6
add r1.x, r1.x, r1.y
dp4 r1.y, c83, v7
add r1.x, r1.x, r1.y
dp4 r1.y, c84, v8
add r1.x, r1.x, r1.y
dp4 r1.y, c85, v9
add r1.x, r1.x, r1.y
dp4 r1.y, c86, v10
add r1.x, r1.x, r1.y
dp4 r1.y, c87, v11
add r0.z, r1.x, r1.y
frc r1.xyz, v3
add r1.xyz, -r1, v3
mul r1.xyz, r1, c120.y
mova a0.xyz, r1
mul r1, c3[a0.y], v2.y
mad r1, c3[a0.x], v2.x, r1
mad r1, c3[a0.z], v2.z, r1
mov r0.w, c120.z
dp4 r1.w, r0, r1
mul r2, c0[a0.y], v2.y
mad r2, c0[a0.x], v2.x, r2
mad r2, c0[a0.z], v2.z, r2
dp4 r1.x, r0, r2
mul r3, c1[a0.y], v2.y
mad r3, c1[a0.x], v2.x, r3
mad r3, c1[a0.z], v2.z, r3
dp4 r1.y, r0, r3
mul r4, c2[a0.y], v2.y
mad r4, c2[a0.x], v2.x, r4
mad r4, c2[a0.z], v2.z, r4
dp4 r1.z, r0, r4
dp4 o0.x, r1, c112
dp4 o0.y, r1, c113
dp4 o0.z, r1, c114
dp4 o0.w, r1, c115
dp4 r0.x, c88, v4
dp4 r0.y, c89, v5
add r0.x, r0.x, r0.y
dp4 r0.y, c90, v6
add r0.x, r0.x, r0.y
dp4 r0.y, c91, v7
add r0.x, r0.x, r0.y
dp4 r0.y, c92, v8
add r0.x, r0.x, r0.y
dp4 r0.y, c93, v9
add r0.x, r0.x, r0.y
dp4 r0.y, c94, v10
add r0.x, r0.x, r0.y
dp4 r0.y, c95, v11
add r0.x, r0.x, r0.y
dp4 r1.x, c96, v4
dp4 r1.y, c97, v5
add r1.x, r1.x, r1.y
dp4 r1.y, c98, v6
add r1.x, r1.x, r1.y
dp4 r1.y, c99, v7
add r1.x, r1.x, r1.y
dp4 r1.y, c100, v8
add r1.x, r1.x, r1.y
dp4 r1.y, c101, v9
add r1.x, r1.x, r1.y
dp4 r1.y, c102, v10
add r1.x, r1.x, r1.y
dp4 r1.y, c103, v11
add r0.y, r1.x, r1.y
dp4 r1.x, c104, v4
dp4 r1.y, c105, v5
add r1.x, r1.x, r1.y
dp4 r1.y, c106, v6
add r1.x, r1.x, r1.y
dp4 r1.y, c107, v7
add r1.x, r1.x, r1.y
dp4 r1.y, c108, v8
add r1.x, r1.x, r1.y
dp4 r1.y, c109, v9
add r1.x, r1.x, r1.y
dp4 r1.y, c110, v10
add r1.x, r1.x, r1.y
dp4 r1.y, c111, v11
add r0.z, r1.x, r1.y
mov r0.w, c120.x
nrm r1, r0
dp4 r0.x, r1, r2
dp4 r0.y, r1, r3
dp4 r0.z, r1, r4
add r1.xyz, c116, -v0
nrm r2.xyz, r1
dp3 r0.w, r2, r0
add r1.x, r0.w, r0.w
mov_sat r0.w, r0.w
mad r1.xyz, r0, -r1.x, r2
mov o4.xyz, r0
mov o2.xyz, -r1
min r0.x, r0.w, c119.x
mul r0.x, r0.x, c119.z
mov r1, c118
mad o3, r0.x, r1, c117
mov o1.xy, v1
mov o2.w, c120.x
