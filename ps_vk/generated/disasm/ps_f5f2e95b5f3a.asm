; PS_f5f2e95b5f3a  sha1_dxvk=f5f2e95b5f3a27d27be1f457c1beeee413929cd3  bytes=320  instrs=5
; used_by: IDI_STANDARD_FX.standard.p0, IDI_WORLDDECAL_FX.Skid.p0
; ctab_consts: 0  max_c=c-1  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'OPACITY_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=5/5 (100.0%) pp_dst=0 reasons=[]

ps_2_0
dcl v0
dcl t0.xy
dcl t1.xy
dcl_2d s0
dcl_2d s1
texld r0, t1, s1
texld r1, t0, s0
mul r1.w, r0.w, r1.w
mul r0, r1, v0
mov oC0, r0
