; PS_7e931f92ed9b  sha1_dxvk=7e931f92ed9b11af4241c348a8e8d80c164ddd93  bytes=528  instrs=11
; used_by: IDI_SCREENEFFECT_FX.ConvertYUVToRGB.p0
; ctab_consts: 0  max_c=c3  samplers=[(0, 'DIFFUSE_SAMPLER'), (1, 'MISCMAP1_SAMPLER'), (2, 'MISCMAP2_SAMPLER')]
; preshader: nin=0 nlit=0 nins=0 ops=[]
; fp16_audit: tier=full_fp16_candidate safe=11/11 (100.0%) pp_dst=0 reasons=[]

ps_2_0
def c0, -0.062745, -0.50196, -0.50196, 1
def c1, 1.16414, -0.0017889, 1.59579, 0
def c2, 1.16414, -0.391443, -0.813482, 0
def c3, 1.16414, 2.01783, -0.0012458, 0
dcl t0.xy
dcl_2d s0
dcl_2d s1
dcl_2d s2
texld r0, t0, s0
texld r1, t0, s1
texld r2, t0, s2
mov r0.y, r1.x
mov r0.z, r2.x
add r0.xyz, r0, c0
dp3 r1.x, r0, c1
dp3 r1.y, r0, c2
dp3 r1.z, r0, c3
mov r1.w, c0.w
mov oC0, r1
