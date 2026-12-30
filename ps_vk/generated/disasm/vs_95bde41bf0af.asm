; VS_95bde41bf0af  sha1_dxvk=95bde41bf0afcfa60ae75f62b209c0cc74ced2fb  bytes=612  instrs=11
; used_by: IDI_GRASSTERRAIN_FX.grassterrain.p0
; ctab_consts: 3  max_c=c7  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
def c7, 0.00392157, 0, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_texcoord1 v3
dcl_texcoord2 v4
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
dp4 r0.x, c4, v3
add r0.x, r0.x, c6.x
dp4 r0.y, c5, v4
add r0.x, r0.x, r0.y
mul oD0.x, r0.x, c7.x
mov oD0.y, v1.w
mov oT0.xy, v2
