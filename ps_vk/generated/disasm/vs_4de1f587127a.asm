; VS_4de1f587127a  sha1_dxvk=4de1f587127ae41deee6aff114ecc60544369c3e  bytes=460  instrs=7
; used_by: IDI_STANDARD_FX.standard.p0, IDI_WORLDDECAL_FX.Scrape.p0, IDI_WORLDDECAL_FX.Skid.p0
; ctab_consts: 2  max_c=c5  samplers=[]
; preshader: nin=0 nlit=0 nins=0 ops=[]

vs_1_1
def c5, 2, 1, 0, 0
dcl_position v0
dcl_color v1
dcl_texcoord v2
dcl_texcoord1 v3
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
add oT0, v2, c4
mul oD0, v1, c5.xxxy
mov oT1, v3
