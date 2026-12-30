; PS_3ce8f3613d6f  sha1_dxvk=3ce8f3613d6f7553852c0d13248a42cb910ca067  bytes=548  instrs=14
; used_by: IDI_SKY_FX.RenderLiSPSMAlphaTex.p0, IDI_SKY_FX.RenderLiSPSMMatrixPalette.p0, IDI_SKY_FX.RenderLiSPSM.p0, IDI_SKY_FX.sky.p0
; ctab_consts: 2  max_c=c2  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=mixed_fp16_fp32 safe=9/14 (64.3%) pp_dst=1 reasons=['transcendental_or_rcp:rcp']

ps_2_0
def c2, 3, 1, 0, 0
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
mul r0.w, r0.w, r0.w
mul r0.w, r0.w, r0.w
mul r1.xyz, r0, r0.w
mad r0.xyz, r1, c2.x, r0
mul r1.xyz, r0, c0.y
mov_pp r0.w, c0.y
mad r0.xyz, r0, r0.w, c1.x
rcp r2.x, r0.x
rcp r2.y, r0.y
rcp r2.z, r0.z
mul r0.xyz, r1, r2
mov r0.w, c2.y
mov oC0, r0
