; VS_76e714085ba3  sha1_dxvk=76e714085ba3606def2c29eaaa87db84dde68043  bytes=956  instrs=29
; used_by: IDI_WORLD_FX.world.p0, IDI_WORLD_FX.world.p0
; ctab_consts: 6  max_c=c12  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c12, 0, 1, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_normal v3
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
add oT0.xy, v2, c10
nrm r0.xyz, v3
dp3 oT0.z, r0, c11
dp4 r0.x, v0, c2
add r0.y, -r0.x, c8.x
mov oPos.z, r0.x
mul r0.x, r0.y, c8.y
max r0.x, r0.x, c12.x
min r0.x, r0.x, c12.y
add r0.x, -r0.x, c12.y
pow r1.x, r0.x, c8.w
mul r0.x, r1.x, c8.z
mov r0.y, c12.y
mad oD0.y, r0.x, -c9.x, r0.y
dp4 oT1.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov oT1.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c12.y
max r0.xy, r0, c12.x
mad oT0.w, r0.x, -r0.y, c12.y
mov oD0.x, v1.w
