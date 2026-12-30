; PS_dd8d8de84bd8  sha1_dxvk=dd8d8de84bd8778950eb5fffdee26df922409242  bytes=308  instrs=4
; used_by: IDI_SCREENEFFECT_FX.CombineReflectionColourAndHeadlightAlpha.p0
; ctab_consts: 0  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'MISCMAP1_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=4/4 (100.0%) pp_dst=4 reasons=[]

ps_2_0
def c0, 0.2125, 0.7154, 0.0721, 0
dcl t0.xy
dcl_2d s0
dcl_2d s1
texld_pp r0, t0, s1
texld_pp r1, t0, s0
dp3_pp r1.w, r0, c0
mov_pp oC0, r1
