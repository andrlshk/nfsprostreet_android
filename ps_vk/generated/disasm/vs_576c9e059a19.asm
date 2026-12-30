; VS_576c9e059a19  sha1_dxvk=576c9e059a19a1598eb8e979713deb9fa7164c09  bytes=972  instrs=27
; used_by: IDI_WORLD_FX.world.p0, IDI_WORLD_FX.world.p0, IDI_WORLD_FX.world.p0
; ctab_consts: 6  max_c=c12  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c12, 1, 0, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_normal v3
dcl_position o0
dcl_color o1.xy
dcl_texcoord o2
dcl_texcoord1 o3
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
add o2.xy, c10, v2
nrm r0.xyz, v3
dp3 o2.z, r0, c11
dp4 r0.x, v0, c2
add r0.y, -r0.x, c8.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c8.y
add r0.x, -r0.x, c12.x
pow r1.x, r0.x, c8.w
mul r0.x, r1.x, c8.z
mov r1.x, c12.x
mad o1.y, r0.x, -c9.x, r1.x
dp4 o3.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov o3.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c12.x
max r0.xy, r0, c12.y
mad o2.w, r0.x, -r0.y, c12.x
mov o1.x, v1.w
