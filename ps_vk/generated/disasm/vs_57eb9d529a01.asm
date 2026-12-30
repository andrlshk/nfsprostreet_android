; VS_57eb9d529a01  sha1_dxvk=57eb9d529a01b53d670d3507673bb1d9820fc1a9  bytes=704  instrs=18
; used_by: IDI_ALWAYSFACING_FX.grasscard.p0, IDI_GRASSCARD_FX.lowlod.p0, IDI_GRASSCARD_FX.grasscard.p0
; ctab_consts: 4  max_c=c7  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c7, 0, 1, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_normal v3
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.w, v0, c3
nrm r0.xyz, v3
dp3 oT0.z, r0, c4
dp4 r0.x, v0, c2
add r0.y, -r0.x, c5.x
mov oPos.z, r0.x
mul r0.x, r0.y, c5.y
max r0.x, r0.x, c7.x
min r0.x, r0.x, c7.y
add r0.x, -r0.x, c7.y
pow r1.x, r0.x, c5.w
mul r0.x, r1.x, c5.z
mov r0.y, c7.y
mad oT1.x, r0.x, -c6.x, r0.y
mov oT0.xy, v2
mov oT0.w, v1.y
