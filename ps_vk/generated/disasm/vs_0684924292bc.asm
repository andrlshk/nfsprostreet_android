; VS_0684924292bc  sha1_dxvk=0684924292bc4abb200c21ecedbd757c3fc9a838  bytes=1500  instrs=52
; used_by: IDI_CARNORMALMAP_FX.NoMatrixPalette.p0
; ctab_consts: 9  max_c=c18  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c16, -0.1, -0.6, -0.25, 1.2
def c17, -0.9, 1, 0.0001, 200
def c18, 10, 0, 1, 0.04
dcl_position v0
dcl_normal v1
dcl_color v2
dcl_texcoord v3
mad r0, v0.xyzx, c18.xxxy, c18.yyyz
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 oPos.z, r0, c2
dp4 oPos.w, r0, c3
mov r0.x, c18.x
mad r0.xyz, v0, -r0.x, c10
dp3 r0.w, r0, r0
rsq r0.w, r0.w
dp3 r1.x, r0, v1
mov oT2.xyz, r0
mul r0.x, r0.w, r1.x
rcp r0.y, r0.w
mad oT0.w, r0.x, c16.x, c16.y
mad r0.y, r0.y, c16.z, c16.w
max r0.y, r0.y, c18.y
min r0.y, r0.y, c18.z
mul r0.y, r0.y, c12.y
mul oT2.w, r0.y, c18.w
slt r0.y, r0.x, c18.y
max r0.x, r0.x, c18.y
mad oT3.w, r0.y, c17.x, c17.y
dp3 r0.y, c5, v1
max r0.y, r0.y, c18.y
min r0.y, r0.y, c18.z
mul r0.yzw, r0.y, c8.xxyz
dp3 r1.x, c4, v1
max r1.x, r1.x, c18.y
min r1.x, r1.x, c18.z
mad r0.yzw, c7.xxyz, r1.x, r0
dp3 r1.x, c6, v1
max r1.x, r1.x, c18.y
min r1.x, r1.x, c18.z
mad oD0.xyz, c9, r1.x, r0.yzw
min r0.x, r0.x, c18.z
add r0.x, r0.x, c17.z
log r0.x, r0.x
mul r0.xy, r0.x, c11.xzzw
exp r0.y, r0.y
exp r0.x, r0.x
min r0.y, r0.y, c13.y
mul r0.y, r0.y, c13.w
mov r1.xyz, c15
mad oD1.xyz, r0.y, r1, c14
min r0.x, r0.x, c13.x
mul r0.x, r0.x, c13.z
mad oD1.w, r0.x, c12.w, c12.z
mov oD0.w, v2.w
mov oT0.xy, v3
mov oT0.z, v2.x
mul oT1, v0, c17.wwwy
mov oT3.xyz, v1
