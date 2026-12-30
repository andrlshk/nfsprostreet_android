; VS_311d6fd5806e  sha1_dxvk=311d6fd5806e5904050d8620be20dabc19eb74ec  bytes=2996  instrs=66
; used_by: IDI_CARNORMALMAP_FX.MatrixPalette.p0, IDI_CARNORMALMAP_FX.MatrixPalette.p0, IDI_CARNORMALMAP_FX.MatrixPalette.p0, IDI_CARNORMALMAP_FX.MatrixPalette.p0
; ctab_consts: 11  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_3_0
def c80, 15.1, 4, 1, 0
def c81, 10, 0, 1, 8.33
def c82, -0.1, -0.6, -0.25, 1.2
def c83, 0.04, -0.9, 1, 0.0001
def c84, 1, 0, 0, 0
dcl_position v0
dcl_normal v1
dcl_tangent v2
dcl_color v3
dcl_texcoord v4
dcl_position o0
dcl_color o1
dcl_color1 o2
dcl_texcoord o3
dcl_texcoord1 o4
dcl_texcoord2 o5
dcl_texcoord4 o6
dcl_texcoord5 o7
dcl_texcoord6 o8
mul r0.x, c80.x, v3.z
frc r0.y, r0.x
add r0.z, r0.x, -r0.y
slt r0.y, -r0.y, r0.y
slt r0.x, r0.x, -r0.x
mad r0.x, r0.x, r0.y, r0.z
mul r0.x, r0.x, c80.y
mova a0.x, r0.x
dp3 o8.x, v2, c0[a0.x]
dp3 o8.y, v2, c1[a0.x]
dp3 o8.z, v2, c2[a0.x]
mad r0.xyz, v0.xyxw, c81.xxyw, c81.yyzw
mov r1.zw, c80
mad r1.xyz, c3[a0.x].xyxw, r1.zzw, r1.wwzw
dp3 r0.w, r0, r1
mad r1, v0.xyzx, c81.xxxy, c81.yyyz
dp4 r0.x, r1, c0[a0.x]
dp4 r0.y, r1, c1[a0.x]
dp4 r0.z, r1, c2[a0.x]
dp4 o0.x, r0, c64
dp4 o0.y, r0, c65
dp4 o0.z, r0, c66
dp4 o0.w, r0, c67
mul o4.xyz, r0, c81.w
dp3 r1.x, v1, c0[a0.x]
dp3 r1.y, v1, c1[a0.x]
dp3 r1.z, v1, c2[a0.x]
add r2.xyz, -r0, c72
dp3 r1.w, r2, r1
mov o7.xyz, r1
dp3 r1.x, r2, r2
mov o6.xyz, r2
rsq r1.x, r1.x
mul r1.y, r1.w, r1.x
rcp r1.x, r1.x
mad o3.w, r1.y, c82.x, c82.y
mad_sat r1.x, r1.x, c82.z, c82.w
mul r1.x, r1.x, c74.y
mul o6.w, r1.x, c83.x
slt r1.x, r1.y, c80.w
mov_sat r1.y, r1.y
mad o7.w, r1.x, c83.y, c83.z
add r1.x, r1.y, c83.w
log r1.x, r1.x
mul r1.xy, r1.x, c73.xzzw
exp r1.x, r1.x
exp r1.y, r1.y
min r1.x, r1.x, c75.x
mul r1.x, r1.x, c75.z
mov r2.xyz, c77
mad o1.xyz, r1.x, r2, c76
mad r1.x, r1.x, c74.w, c74.z
min r1.y, r1.y, c75.y
mul r1.y, r1.y, c75.w
mov r2.xyz, c79
mad o2.xyz, r1.y, r2, c78
mul o2.w, r1.x, c84.x
dp4 o5.x, r0, c68
dp4 o5.y, r0, c69
dp4 o5.z, r0, c70
dp4 o5.w, r0, c71
mov o1.w, v3.w
mov o3.xy, v4
mov o3.z, v3.x
mov o4.w, v0.w
mov o8.w, v2.w
