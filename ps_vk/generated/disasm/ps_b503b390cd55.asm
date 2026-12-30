; PS_b503b390cd55  sha1_dxvk=b503b390cd551982b3a4eef17a80a7eb1ab3c5cc  bytes=240  instrs=3
; used_by: IDI_UCAP_FX.main_1_1.p0
; ctab_consts: 0  max_c=c0  samplers=[(0, 'HEIGHTMAP_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=3/3 (100.0%) pp_dst=3 reasons=[]

ps_2_0
def c0, 1, 0, 0, 0
dcl t0.xy
dcl_2d s0
texld_pp r0, t0, s0
mov_pp r0.w, c0.x
mov_pp oC0, r0
