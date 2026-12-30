; PS_9e33364ca9de  sha1_dxvk=9e33364ca9dec273c6c9ebd31e911f1ee71aaed1  bytes=464  instrs=13
; used_by: IDI_PARTICLES_FX.flares.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=3/13 (23.1%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_2_0
def c1, 1.5, 0, 0, 0
dcl v0
dcl t0
dcl_2d s0
texldb r0, t0, s0
mad r1.xyz, r0, -v0, c1.x
mul r0, r0, v0
rcp r2.x, r1.x
rcp r2.y, r1.y
rcp r2.z, r1.z
mul r1.xyz, r0, r2
mad r2.xyz, r0, r2, c0.x
rcp r3.x, r2.x
rcp r3.y, r2.y
rcp r3.z, r2.z
mul r0.xyz, r1, r3
mov oC0, r0
