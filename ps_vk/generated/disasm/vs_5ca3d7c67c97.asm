; VS_5ca3d7c67c97  sha1_dxvk=5ca3d7c67c97dfde02d2a807a4a2184c0c0f798f  bytes=768  instrs=20
; used_by: IDI_FLAG_FX.flag.p0
; ctab_consts: 5  max_c=c11  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c11, 0, 1, 0, 0
dcl_position v0
dcl_normal v1
dcl_texcoord v2
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
dp4 oT0.z, v1, c8
dp4 oT1.x, v0, c4
dp4 oT1.y, v0, c5
dp4 oT1.z, v0, c6
dp4 oT1.w, v0, c7
dp4 r0.x, v0, c2
add r0.y, -r0.x, c9.x
mov oPos.z, r0.x
mul r0.x, r0.y, c9.y
max r0.x, r0.x, c11.x
min r0.x, r0.x, c11.y
add r0.x, -r0.x, c11.y
pow r1.x, r0.x, c9.w
mul r0.x, r1.x, c9.z
mov r0.y, c11.y
mad oT0.w, r0.x, -c10.x, r0.y
mov oT0.xy, v2
