; VS_c16436577769  sha1_dxvk=c164365777691ef033d976051e540981e3fc8ee0  bytes=648  instrs=11
; used_by: IDI_GRASSTERRAIN_FX.lowlod.p0
; ctab_consts: 3  max_c=c7  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c7, 0.00392157, 0, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_texcoord1 v3
dcl_texcoord2 v4
dcl_position o0
dcl_color o1.xy
dcl_texcoord o2.xy
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.z, v0, c2
dp4 o0.w, v0, c3
dp4 r0.x, c4, v3
add r0.x, r0.x, c6.x
dp4 r0.y, c5, v4
add r0.x, r0.x, r0.y
mul o1.x, r0.x, c7.x
mov o1.y, v1.w
mov o2.xy, v2
