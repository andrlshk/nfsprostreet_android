; VS_19998c4802b3  sha1_dxvk=19998c4802b3f6add1629ab426ed107294be9d10  bytes=1464  instrs=45
; used_by: IDI_GRASSTERRAIN_FX.grassterrain.p0
; ctab_consts: 8  max_c=c17  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c16, 1, 0, 100, 0.5
def c17, 0.00392157, 30, 0.7875, 0.02
dcl_position v0
dcl_normal v1
dcl_texcoord v2
dcl_texcoord1 v3
dcl_texcoord2 v4
dcl_texcoord3 v5
dcl_tangent v6
dcl_position o0
dcl_texcoord o1
dcl_texcoord1 o2
dcl_texcoord2 o3
dcl_texcoord3 o4
dcl_texcoord4 o5
dcl_texcoord5 o6
dp4 o0.x, v0, c0
dp4 o0.y, v0, c1
dp4 o0.w, v0, c3
dp4 o5.z, v0, c6
dp4 r0.z, v0, c7
rcp r0.w, r0.z
dp4 r0.x, v0, c4
dp4 r0.y, v0, c5
mul r1.xy, r0.w, r0
mov o5.xyw, r0.xyz
mul r0.xy, r1, r1
mad r0.xy, r0, -r0, c16.x
max r0.xy, r0, c16.y
mad o6.w, r0.x, -r0.y, c16.x
dp4 r0.x, c14, v5
add r0.x, r0.x, c15.x
mul o6.x, r0.x, c17.x
add r0.xyz, c11, -v0
nrm r1.xyz, r0
mul r0.xyz, r1, c16.z
dp3 r1.x, r0, c8
dp3 r1.y, r0, c9
dp3 r1.z, r0, c10
nrm r0.xyz, r1
dp3 r0.x, r0, v1
mad r0.x, |r0.x|, -c16.w, c16.x
pow r1.x, r0.x, c17.y
mul o6.y, r1.x, c17.z
dp4 r0.x, v0, c2
add r0.y, -r0.x, c12.x
mov o0.z, r0.x
mul_sat r0.x, r0.y, c12.y
add r0.x, -r0.x, c16.x
pow r1.x, r0.x, c12.w
mul r0.x, r1.x, c12.z
mov r1.x, c16.x
mad o6.z, r0.x, -c13.x, r1.x
dp4 r0.x, v0, c8
dp4 r0.y, v0, c9
mul o2.zw, r0.xyxy, c17.w
mov o1.xy, v2
mov o1.zw, v3.xyxy
mov o2.xy, v4
mov o3, v1
mov o4, v6
