; PS_e7f872c446b9  sha1_dxvk=e7f872c446b9818ab245a2e0f26c3feb16c46a5f  bytes=452  instrs=11
; used_by: IDI_WORLDDECAL_FX.Scrape.p0
; ctab_consts: 0  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'OPACITY_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=11/11 (100.0%) pp_dst=0 reasons=[]

ps_2_0
def c0, 2, 1, 0, 0
dcl v0
dcl t0.xy
dcl t1.xy
dcl_2d s0
dcl_2d s1
texld r0, t0, s0
texld r1, t1, s1
add r1.x, -v0.w, c0.y
mul r1.xyz, r1.x, v0
mul r1.xyz, r0, r1
mad r2.xyz, r0, v0.w, r1
mul r0.x, r0.w, r1.w
mad r0.y, v0.w, v0.w, -v0.w
mad r0.y, r0.y, c0.x, c0.y
mul r2.w, r0.x, r0.y
mov oC0, r2
