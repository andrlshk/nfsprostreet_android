; PS_e2346fddfdd5  sha1_dxvk=e2346fddfdd5ecd57df1b3cfada238d1eda41801  bytes=1540  instrs=17
; used_by: IDI_VISUALTREATMENT_FX.motionblur.p0
; ctab_consts: 0  max_c=c7  samplers=[(0, 'MOTIONBLUR_SAMPLER')]
; preshader: nin=1 nlit=36 nins=8 ops=['mul', 'mul', 'mul', 'mul', 'mul', 'mul', 'mul', 'mul']
; fp16_audit: tier=full_fp16_candidate safe=17/17 (100.0%) pp_dst=0 reasons=[]

ps_2_0
dcl t0.xy
dcl t1.xy
dcl t2.xy
dcl t3.xy
dcl t4.xy
dcl t5.xy
dcl t6.xy
dcl t7.xy
dcl_2d s0
texld r0, t1, s0
texld r1, t0, s0
texld r2, t2, s0
texld r3, t3, s0
texld r4, t4, s0
texld r5, t5, s0
texld r6, t6, s0
texld r7, t7, s0
mul r0, r0, c1.x
mad r0, r1, c0.x, r0
mad r0, r2, c2.x, r0
mad r0, r3, c3.x, r0
mad r0, r4, c4.x, r0
mad r0, r5, c5.x, r0
mad r0, r6, c6.x, r0
mad r0, r7, c7.x, r0
mov oC0, r0
