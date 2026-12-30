; PS_224059513d5d  sha1_dxvk=224059513d5d165e5c2f283e02a34afb4439024c  bytes=632  instrs=16
; used_by: IDI_GRASSCARD_FX.grasscard.p0
; ctab_consts: 3  max_c=c3  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=12/16 (75.0%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_3_0
def c3, 1, 0, 0.6, 0.3
dcl_texcoord v0.xyz
dcl_texcoord1 v1
dcl_texcoord2 v2.xyz
dcl_2d s0
mad r0.x, v0.z, c3.z, c3.w
mov r1.xyz, v1
mad r0.xyz, r0.x, v2, r1
mul r1.xyz, c3.xxyw, v0.xyxw
mov r1.w, c1.x
texldb r1, r1, s0
mul r0.xyz, r0, r1
mov oC0.w, r1.w
add r0.w, c3.x, -v1.w
mul r1.xyz, r0.w, c2
mad r0.xyz, r0, v1.w, r1
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
