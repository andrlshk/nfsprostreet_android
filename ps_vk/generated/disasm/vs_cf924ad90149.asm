; VS_cf924ad90149  sha1_dxvk=cf924ad90149ab2d72767bd70c7b60715e1fe552  bytes=668  instrs=16
; used_by: IDI_WORLDCONSTANT_FX.lowlod.p0, IDI_WORLDCONSTANT_FX.world.p0
; ctab_consts: 4  max_c=c7  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c7, 0, 1, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
add oT0.xy, v2, c6
dp4 r0.x, v0, c2
add r0.y, -r0.x, c4.x
mov oPos.z, r0.x
mul r0.x, r0.y, c4.y
max r0.x, r0.x, c7.x
min r0.x, r0.x, c7.y
add r0.x, -r0.x, c7.y
pow r1.x, r0.x, c4.w
mul r0.x, r1.x, c4.z
mov r0.y, c7.y
mad oT0.w, r0.x, -c5.x, r0.y
mov oT0.z, v1.w
