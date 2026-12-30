; VS_bc8ef9bd2be9  sha1_dxvk=bc8ef9bd2be98fe0a8f80a1c3f5cc56b6178f748  bytes=772  instrs=18
; used_by: IDI_FLAG_FX.lowlod.p0
; ctab_consts: 5  max_c=c11  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c11, 1, 0, 0, 0
dcl_position v0
dcl_normal v1
dcl_texcoord v2
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
dp4 o1.z, v1, c8
dp4 o2.x, v0, c4
dp4 o2.y, v0, c5
dp4 o2.z, v0, c6
dp4 o2.w, v0, c7
dp4 r0.x, v0, c2
add r0.y, -r0.x, c9.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c9.y
add r0.x, -r0.x, c11.x
pow r1.x, r0.x, c9.w
mul r0.x, r1.x, c9.z
mov r1.x, c11.x
mad o1.w, r0.x, -c10.x, r1.x
mov o1.xy, v2
