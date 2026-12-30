; VS_638c86945cce  sha1_dxvk=638c86945cced435f697e8d41748d58926ca4222  bytes=336  instrs=7
; used_by: IDI_WORLDDEPTH_FX.world.p0
; ctab_consts: 1  max_c=c3  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
dcl_position v0
dcl_texcoord v1
dp4 r0.x, v0, c0
dp4 r0.y, v0, c1
dp4 r0.z, v0, c2
dp4 r0.w, v0, c3
mov oPos, r0
mov oT0, r0
mov oT1.xy, v1
