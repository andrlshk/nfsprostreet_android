; VS_351b10d2fa16  sha1_dxvk=351b10d2fa168eb5e033c69ff45dcf963c9d2cc6  bytes=5264  instrs=59
; used_by: IDI_SMOKE_FX.smoke.p0
; ctab_consts: 4  max_c=c255  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c246, 60, 0.5, 4, 0.2
def c247, 0.833333, 1, 0, 0
dcl_position v0
dcl_texcoord v1
dcl_normal v2
mad r0.x, v2.w, c246.x, c246.y
frc r0.y, r0.x
add r0.z, r0.x, -r0.y
slt r0.y, -r0.y, r0.y
slt r0.x, r0.x, -r0.x
mad r0.x, r0.x, r0.y, r0.z
mul r0.x, r0.x, c246.z
mova a0.x, r0.x
mov r0.w, c3[a0.x].x
mov r0.x, c0[a0.x].x
mov r0.y, c1[a0.x].x
mov r0.z, c2[a0.x].x
dp4 r1.x, v0, r0
dp3 r0.x, v2, r0
mov r2.w, c3[a0.x].y
mov r2.x, c0[a0.x].y
mov r2.y, c1[a0.x].y
mov r2.z, c2[a0.x].y
dp4 r1.y, v0, r2
dp3 r0.y, v2, r2
mov r2.w, c3[a0.x].z
mov r2.x, c0[a0.x].z
mov r2.y, c1[a0.x].z
mov r2.z, c2[a0.x].z
dp4 r1.z, v0, r2
dp3 r0.z, v2, r2
mov r1.w, v0.w
dp4 oPos.x, r1, c240
dp4 oPos.y, r1, c241
nrm r2.xyz, r0
add r0, -r1, c245
dp4 r0.w, r0, r0
rsq r0.w, r0.w
mul r0.xyz, r0, r0.w
dp3 r0.x, r2, r0
add r0.x, r0.x, c246.w
mad r0.y, r0.x, c247.x, c247.y
mul r0.x, r0.x, c247.x
max r0.y, r0.y, c247.z
min r0.y, r0.y, c247.y
mad r0.y, r0.y, c246.y, c246.y
max r0.x, r0.x, c247.z
mul r0.xzw, r0.x, c244.xyyz
mad r0.xyz, r0.y, c246.y, r0.xzw
mov r2.x, c0[a0.x].w
mov r2.y, c1[a0.x].w
mov r2.z, c2[a0.x].w
mov oD0.w, c3[a0.x].w
mul r0.xyz, r0, r2
max r0.xyz, r0, c247.z
min oD0.xyz, r0, c247.y
dp4 r0.y, r1, c243
dp4 r0.x, r1, c242
rcp r0.z, r0.y
mov oPos.zw, r0.xyxy
mul r0.x, r0.x, r0.z
max r0.x, r0.x, c247.z
min oT0.z, r0.x, c247.y
mov oT0.xy, v1
