; PS_94c73449b349  sha1_dxvk=94c73449b349e429bc8ebdf81aeabf5d813126dd  bytes=264  instrs=4
; used_by: IDI_GLASSREFLECTSHADER_FX.lowlod.p0
; ctab_consts: 0  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=4/4 (100.0%) pp_dst=4 reasons=[]

ps_2_0
def c0, 1, 0, 0, 0
dcl v0.xyz
dcl t0.xy
dcl_2d s0
texld_pp r0, t0, s0
mul_pp r0.xyz, r0, v0
mov_pp r0.w, c0.x
mov_pp oC0, r0
