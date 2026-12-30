; PS_1c37fbc64b5c  sha1_dxvk=1c37fbc64b5c8774b1a683a1a086e38c77330ff4  bytes=496  instrs=13
; used_by: IDI_TUNNEL_FX.lowlod.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'LIGHTMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=8/13 (61.5%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_2_0
def c1, 14, 0, 0, 0
dcl t0
dcl_2d s0
dcl_2d s1
mov r0.x, t0.z
mov r0.y, t0.w
texld r0, r0, s1
texldb r1, t0, s0
mul r0.xyz, r0, r1
mul r2.xyz, r0, c1.x
mov r0.w, c1.x
mad r0.xyz, r0, r0.w, c0.x
rcp r3.x, r0.x
rcp r3.y, r0.y
rcp r3.z, r0.z
mul r1.xyz, r2, r3
mov oC0, r1
