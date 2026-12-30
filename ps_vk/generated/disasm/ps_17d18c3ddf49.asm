; PS_17d18c3ddf49  sha1_dxvk=17d18c3ddf498c6cbf18f361f8001ea62e5c8122  bytes=504  instrs=11
; used_by: IDI_TREELEAVES_FX.treeleaves.p0
; ctab_consts: 2  max_c=c2  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=7/11 (63.6%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_3_0
def c2, 1, 0, 0, 0
dcl_texcoord v0.xyw
dcl_texcoord1 v1.xyz
dcl_2d s0
add r0.x, c2.x, -v0.w
mul r0.xyz, r0.x, c1
texld r1, v0, s0
mul r1.xyz, r1, v1
mov oC0.w, r1.w
mad r0.xyz, r1, v0.w, r0
add r1.xyz, r0, c0.x
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul oC0.xyz, r0, r2
