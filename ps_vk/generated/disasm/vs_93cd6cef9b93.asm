; VS_93cd6cef9b93  sha1_dxvk=93cd6cef9b9320eed9b72e970e761cd66e307be9  bytes=384  instrs=5
; used_by: IDI_ROADLIGHTMAP_FX.lowlod.p0, IDI_ROAD_FX.lowlod.p0
; ctab_consts: 2  max_c=c4  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
dcl_position v0
dcl_texcoord v1
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
add oT0.xy, v1, c4
