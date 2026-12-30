; VS_98fd87924dcf  sha1_dxvk=98fd87924dcf74de13a8b7affa2cfb586049893d  bytes=708  instrs=16
; used_by: IDI_ALWAYSFACING_FX.lowlod.p0
; ctab_consts: 4  max_c=c7  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c7, 1, 0, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_normal v3
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2.x
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
nrm r0.xyz, v3
dp3 o1.z, r0, c4
dp4 r0.x, v0, c2
add r0.y, -r0.x, c5.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c5.y
add r0.x, -r0.x, c7.x
pow r1.x, r0.x, c5.w
mul r0.x, r1.x, c5.z
mov r1.x, c7.x
mad o2.x, r0.x, -c6.x, r1.x
mov o1.xy, v2
mov o1.w, v1.y
