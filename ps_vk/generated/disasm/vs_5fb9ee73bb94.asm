; VS_5fb9ee73bb94  sha1_dxvk=5fb9ee73bb941589bd1fc4d8e6e42027a9cc872c  bytes=384  instrs=5
; used_by: IDI_SKY_FX.RenderLiSPSMAlphaTex.p0, IDI_SKY_FX.RenderLiSPSMMatrixPalette.p0, IDI_SKY_FX.RenderLiSPSM.p0, IDI_SKY_FX.sky.p0, IDI_WORLDBAKEDLIGHTING_FX.world.p0, IDI_WORLDBAKEDLIGHTING_FX.lowlod.p0
; ctab_consts: 2  max_c=c4  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_2_0
dcl_position v0
dcl_texcoord v1
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
add oT0.xy, v1, c4
