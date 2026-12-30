; PS_fc3f73b492aa  sha1_dxvk=fc3f73b492aa1093128bad2e7848995aa8058e09  bytes=388  instrs=9
; used_by: IDI_VISUALTREATMENT_FX.visualtreatment_simple.p0
; ctab_consts: 1  max_c=c1  samplers=[(0, 'DIFFUSE_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=fp32_only safe=4/9 (44.4%) pp_dst=0 reasons=['transcendental_or_rcp:rcp']

ps_2_0
def c1, 0.01, 1, 0, 0
dcl t0.xy
dcl_2d s0
texld r0, t0, s0
add r1.xyz, -r0, c0.x
max r2.xyz, c1.x, r1
rcp r1.x, r2.x
rcp r1.y, r2.y
rcp r1.z, r2.z
mul_sat r0.xyz, r0, r1
mov r0.w, c1.y
mov oC0, r0
