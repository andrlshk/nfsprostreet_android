; PS_5f04683707b9  sha1_dxvk=5f04683707b9d4a8e3320f2908ea4cd47e5e1673  bytes=404  instrs=9
; used_by: IDI_CROWD_FX.crowd.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=4/9 (44.4%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_2_0
def c1, 1, 0, 0, 0
dcl t0.xy
dcl v0.xyz
dcl_2d s0
texld r0, t0, s0
mul r1.xyz, r0, v0
mad r0.xyz, r0, v0, c0.x
rcp r2.x, r0.x
rcp r2.y, r0.y
rcp r2.z, r0.z
mul r0.xyz, r1, r2
mov r0.w, c1.x
mov oC0, r0
