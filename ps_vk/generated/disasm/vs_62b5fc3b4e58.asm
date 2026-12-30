; VS_62b5fc3b4e58  sha1_dxvk=62b5fc3b4e58b68b903f2e50c2bc013082ab2d65  bytes=912  instrs=10
; used_by: IDI_WORLDENVIROMAP_FX.worldenviromap.p0, IDI_WORLDENVIROMAP_FX.lowlod.p0
; ctab_consts: 3  max_c=c7  samplers=[]
; preshader: nin=1 nlit=0 nins=3 ops=['dot', 'rsq', 'mul']

vs_2_0
def c7, 0, 1, 0, 0
dcl_position v0
dcl_normal v1
dcl_texcoord v2
dp4 oPos.x, v0, c0
dp4 oPos.y, v0, c1
dp4 oPos.z, v0, c2
dp4 oPos.w, v0, c3
dp3 r0.x, v1, c6
max r0.x, r0.x, c7.x
min r0.x, r0.x, c7.y
mul oT1.xyz, r0.x, c5
mad oT0.xyz, v2.xyxw, c7.yyxw, c7.xxyw
mov oT0.w, c4.x
