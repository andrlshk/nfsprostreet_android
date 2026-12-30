; PS_0b1c640ac80b  sha1_dxvk=0b1c640ac80b3d7cc97e615b9ef9eab8983d19b9  bytes=300  instrs=6
; used_by: IDI_SCREENEFFECT_FX.PrepSmokeBuffers.p0
; ctab_consts: 0  max_c=c1  samplers=[(0, 'DEPTHBUFFER_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=5/6 (83.3%) pp_dst=0 reasons=['writes_oDepth']

ps_2_0
def c0, 0, 0, 0, 0
def c1, 0.5, 0.5, 0.5, 1
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
mov oDepth, r0.x
mov r0, c0.x
mov oC0, r0
mov r0, c1
mov oC1, r0
