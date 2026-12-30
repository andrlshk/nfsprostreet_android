; VS_a097fe26de06  sha1_dxvk=a097fe26de06545aa90bf93d4d09023a1c4e7568  bytes=312  instrs=6
; used_by: IDI_SHADOWMAPMESH_FX.RenderLiSPSM.p0
; ctab_consts: 1  max_c=c3  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
dcl_position v0
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 r0.x, v0, c2
dp4 r0.y, v0, c3
mov oPos.zw, r0.xyxy
mov oT0.xy, r0
