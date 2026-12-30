; PS_0685922a6064  sha1_dxvk=0685922a6064c243429b0e01f818039558aca470  bytes=952  instrs=24
; used_by: IDI_SCREENEFFECT_FX.DownScale2x2ForMotionBlur.p0
; ctab_consts: 1  max_c=c4  samplers=[(1, 'DEPTHBUFFER_SAMPLER'), (0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=0/24 (0.0%) pp_dst=4 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c4, 0.25, 1, -0.0588235, 1.47059
dcl t0.xy
dcl_2d s0
dcl_2d s1
add_pp r0.xy, t0, c0
add_pp r1.xy, t0, c1
add_pp r2.xy, t0, c2
add_pp r3.xy, t0, c3
texld r4, r0, s1
texld r0, r0, s0
texld r5, r1, s1
texld r1, r1, s0
texld r6, r2, s1
texld r2, r2, s0
texld r7, r3, s1
texld r3, r3, s0
add r4.x, r4.x, r5.x
add r4.x, r6.x, r4.x
add r4.x, r7.x, r4.x
mad r4.x, r4.x, -c4.x, c4.y
rcp r4.x, r4.x
mad_sat r4.w, r4.x, c4.z, c4.w
add r0, r0, r1
add r0, r2, r0
add r0, r3, r0
mul r0, r0, c4.x
mad r4.xyz, r0.w, r0, r0
mov oC0, r4
