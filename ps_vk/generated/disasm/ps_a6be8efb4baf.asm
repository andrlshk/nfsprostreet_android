; PS_a6be8efb4baf  sha1_dxvk=a6be8efb4bafa3213a2318996694ececab741be9  bytes=380  instrs=6
; used_by: IDI_VISUALTREATMENT_FX.composite_blur.p0
; ctab_consts: 1  max_c=c0  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'MOTIONBLUR_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=6/6 (100.0%) pp_dst=0 reasons=[]

ps_2_0
dcl t0.xy
dcl_2d s0
dcl_2d s1
texld r0, t0, s1
texld r1, t0, s0
mul r0.w, r0.w, c0.x
lrp r2.xyz, r0.w, r0, r1
mov r2.w, r1.w
mov oC0, r2
