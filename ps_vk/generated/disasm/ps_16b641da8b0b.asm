; PS_16b641da8b0b  sha1_dxvk=16b641da8b0b96645fcfe9715299bfc984e5b7a3  bytes=632  instrs=13
; used_by: IDI_ALWAYSFACING_FX.grasscard.p0, IDI_GRASSCARD_FX.lowlod.p0, IDI_GRASSCARD_FX.grasscard.p0
; ctab_consts: 4  max_c=c4  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=2/13 (15.4%) pp_dst=0 reasons=['texcoord_math', 'transcendental_or_rcp:rcp']

ps_2_0
def c4, 1, 0, 0, 0
dcl t0
dcl t1.x
dcl_2d s0
texld r0, t0, s0
add r1.w, -t1.x, c4.x
mul r1.xyz, r1.w, c1
mov r2.xyz, c2
mad r2.xyz, r2, t0.w, c3
mul r2.xyz, r0, r2
mad r1.xyz, r2, t1.x, r1
add r2.xyz, r1, c0.x
rcp r3.x, r2.x
rcp r3.y, r2.y
rcp r3.z, r2.z
mul r0.xyz, r1, r3
mov oC0, r0
