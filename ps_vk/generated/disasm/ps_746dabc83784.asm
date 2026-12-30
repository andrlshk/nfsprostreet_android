; PS_746dabc83784  sha1_dxvk=746dabc83784b0ac1d88249dab93a4a6e39f80df  bytes=716  instrs=13
; used_by: IDI_SCREENEFFECT_FX.DownScale2x2.p0
; ctab_consts: 1  max_c=c4  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=0/13 (0.0%) pp_dst=0 reasons=['texcoord_math']

ps_2_0
def c4, 0.25, 0, 0, 0
dcl t0.xy
dcl_2d s0
add r0.xy, t0, c0
add r1.xy, t0, c1
add r2.xy, t0, c2
add r3.xy, t0, c3
texld r0, r0, s0
texld r1, r1, s0
texld r2, r2, s0
texld r3, r3, s0
add r0, r0, r1
add r0, r2, r0
add r0, r3, r0
mul r0, r0, c4.x
mov oC0, r0
