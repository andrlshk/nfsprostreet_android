/* 9 .securom EOF tail functions (0x01F687DE..0x01F68846) + 8 missing AST helpers
 * referenced by sub_014b8ab8's tables (0x014b8a00..0x014b8ab8, 0x018f6cc4..0x018f6cf0). */
#include "rt.h"

static void sub_01f687de(CPU *c) {
    uint32_t _a = 0x0000019Cu, _b = MR32(c->esp + 4u), _r = _a + _b;
    FLAGS_ADD_M(_a, _b, _r, 32, 0x3fu);
    c->eax = _r;
    c->eip = MR32(c->esp);
    c->esp += 8u;
}

static void sub_01f687ea(CPU *c) {
    uint32_t _a = 0x0A280105u, _b = MR32(c->esp + 4u), _r = _a - _b;
    FLAGS_SUB_M(_a, _b, _r, 32, 0x3fu);
    c->eax = _r;
    c->eip = MR32(c->esp);
    c->esp += 8u;
}

static void sub_01f687f6(CPU *c) {
    uint32_t _r = 0x000006D8u ^ MR32(c->esp + 4u);
    FLAGS_LOG_M(_r, 32, 0x3fu);
    c->eax = _r;
    c->eip = MR32(c->esp);
    c->esp += 8u;
}

static void sub_01f6880e(CPU *c) {
    c->eax = MR32(0x01723C88u);
    c->eip = MR32(c->esp);
    c->esp += 8u;
}

static void sub_01f68816(CPU *c) {
    c->eax = 0x874AC002u;
    c->ecx = 5u;
    c->eip = MR32(c->esp);
    c->esp += 8u;
}

static void sub_01f68823(CPU *c) {
    c->eax = 0x0000019Cu;
    c->eip = MR32(c->esp);
    c->esp += 4u;
}

static void sub_01f68829(CPU *c) {
    uint32_t _cf = c->cf;
    FLAGS_ADD_M(0u, 1u, 1u, 32, 0x3fu);
    c->cf = _cf;
    c->eax = 1u;
    c->eip = MR32(c->esp);
    c->esp += 16u;
}

static void sub_01f6882f(CPU *c) {
    uint32_t _cf = c->cf;
    FLAGS_ADD_M(0u, 1u, 1u, 32, 0x3fu);
    c->cf = _cf;
    c->eax = 1u;
    c->eip = MR32(c->esp);
    c->esp += 8u;
}

static void sub_01f68835(CPU *c) {
    uint32_t _r = 0x000006D8u ^ MR32(c->esp + 4u);
    FLAGS_LOG_M(_r, 32, 0x3fu);
    c->eax = _r;
    c->eip = MR32(c->esp);
    c->esp += 8u;
}

/* 0x01bb5000: call +5; pop eax; add eax, 0x14bfdf8; sub eax, 0x14bfdfd; ret */
static void sub_01bb5000(CPU *c) {
    c->eax = 0x01bb5000u;
    c->eip = MR32(c->esp);
    c->esp += 4u;
}

/* 0x014c16e0: call [0x01723c60]; xor eax, [esp+4]; ret 4 */
static void sub_014c16e0(CPU *c) {
    uint32_t arg = MR32(c->esp + 4u);
    uint32_t ret = MR32(c->esp);
    uint32_t fn = MR32(0x01723c60u);
    if (fn == 0x01bb5000u) {
        c->eax = 0x01bb5000u;
    } else {
        PUSH32(0x014c16e6u);
        dispatch_indirect(c, fn);
    }
    uint32_t _r = c->eax ^ arg;
    FLAGS_LOG_M(_r, 32, 0x3fu);
    c->eax = _r;
    c->eip = ret;
    c->esp += 8u;
}

/* 0x014c1560: cpuid(1) & 0xffffffdf xor arg0, ret 4 */
static void sub_014c1560(CPU *c) {
    uint32_t arg = MR32(c->esp + 4u);
    uint32_t ret = MR32(c->esp);
    int32_t cnt = (int32_t)MR32(0x018f6cb0u);
    uint32_t val;
    if (cnt > 0) {
        val = MR32(0x01723cb4u);
        MR32(0x018f6cb0u) = (uint32_t)(cnt - (int32_t)MR32(0x018f6cb4u));
    } else {
        int32_t step = (int32_t)MR32(0x018f6cb4u) >> 1;
        MR32(0x018f6cb4u) = step ? (uint32_t)step : 1u;
        uint32_t se = c->eax, sb = c->ebx, sc = c->ecx, sd = c->edx;
        c->eax = 1u;
        extern void cpuid_shim(CPU *c);
        cpuid_shim(c);
        val = c->eax & 0xffffffdfu;
        c->eax = se; c->ebx = sb; c->ecx = sc; c->edx = sd;
        MR32(0x01723cb4u) = val;
        MR32(0x018f6cb0u) = 0x10000u;
    }
    uint32_t _r = val ^ arg;
    FLAGS_LOG_M(_r, 32, 0x3fu);
    c->eax = _r;
    c->eip = ret;
    c->esp += 8u;
}

/* 0x014c15e0: returns MR32(0x01723c88) without calling hardcoded XP 0x7c80a05b; ret 4 */
static void sub_014c15e0(CPU *c) {
    MR32(0x01723c90u) += 1u;
    c->eax = MR32(0x01723c88u);
    c->eip = MR32(c->esp);
    c->esp += 8u;
}

/* 0x014c1630: returns (arg0 + MR32(0x01723c98)) ^ MR32(0x01723cc0); ret 4 */
static void sub_014c1630(CPU *c) {
    uint32_t arg = MR32(c->esp + 4u);
    uint32_t ret = MR32(c->esp);
    MR32(0x01723c94u) += 1u;
    uint32_t _r = (arg + MR32(0x01723c98u)) ^ MR32(0x01723cc0u);
    FLAGS_LOG_M(_r, 32, 0x3fu);
    c->eax = _r;
    c->eip = ret;
    c->esp += 8u;
}

/* 0x014c1ff7: wrapper -> sub_014c7b2b(0x1974570, a0, a1, a2) */
static void sub_014c1ff7(CPU *c) {
    extern void sub_014c7b2b(CPU *restrict c);
    uint32_t ret = MR32(c->esp);
    uint32_t a0 = MR32(c->esp + 4u), a1 = MR32(c->esp + 8u), a2 = MR32(c->esp + 12u);
    PUSH32(a2); PUSH32(a1); PUSH32(a0); PUSH32(0x01974570u); PUSH32(0x014c200du);
    sub_014c7b2b(c);
    c->esp += 16u;
    c->eip = ret;
}

/* 0x014c2011: wrapper -> sub_014c84de(0x1974570, a0, a1) */
static void sub_014c2011(CPU *c) {
    extern void sub_014c84de(CPU *restrict c);
    uint32_t ret = MR32(c->esp);
    uint32_t a0 = MR32(c->esp + 4u), a1 = MR32(c->esp + 8u);
    PUSH32(a1); PUSH32(a0); PUSH32(0x01974570u); PUSH32(0x014c2023u);
    sub_014c84de(c);
    c->esp += 12u;
    c->eip = ret;
}

/* 0x014c2027: wrapper -> sub_014c88e6(0x1974570) */
static void sub_014c2027(CPU *c) {
    extern void sub_014c88e6(CPU *restrict c);
    uint32_t ret = MR32(c->esp);
    PUSH32(0x01974570u); PUSH32(0x014c2031u);
    sub_014c88e6(c);
    c->esp += 4u;
    c->eip = ret;
}

/* 0x019f8404 / 0x019f9b46 / 0x01a01e20: self-called trampolines that do
 *   add [esp], imm; jmp AST_helper
 * Because the caller checks `if (c->eip == self) PUSHRET_CONT(c, self)`,
 * modifying [esp] to self+imm caused the continuation to be skipped and
 * leaked the frame/callee-saved regs all the way out of sub_01ba1000_impl. */
static void sub_019f8404_fix(CPU *c) {
    extern void sub_010f8d70(CPU *restrict c);
    uint32_t next = MR32(c->esp) + 0xcu;
    MR32(c->esp) = next;
    sub_010f8d70(c);
    if (c->eip == next) dispatch_indirect(c, next);
}

static void sub_019f9b46_fix(CPU *c) {
    extern void sub_010f89b0(CPU *restrict c);
    uint32_t next = MR32(c->esp) + 0xeu;
    MR32(c->esp) = next;
    sub_010f89b0(c);
    if (c->eip == next) dispatch_indirect(c, next);
}

static void sub_01a01e20_fix(CPU *c) {
    extern void sub_010fa200(CPU *restrict c);
    uint32_t next = MR32(c->esp) + 0xcu;
    MR32(c->esp) = next;
    sub_010fa200(c);
    if (c->eip == next) dispatch_indirect(c, next);
}

const uint32_t g_tail_fn_count = 20u;
const uint32_t g_tail_fn_addr[] = {
    0x014c1560u, 0x014c15e0u, 0x014c1630u, 0x014c16e0u,
    0x014c1ff7u, 0x014c2011u, 0x014c2027u,
    0x019f8404u, 0x019f9b46u, 0x01a01e20u,
    0x01bb5000u,
    0x01f687deu, 0x01f687eau, 0x01f687f6u, 0x01f6880eu, 0x01f68816u,
    0x01f68823u, 0x01f68829u, 0x01f6882fu, 0x01f68835u,
};
const guest_fn_t g_tail_fn_ptr[] = {
    sub_014c1560, sub_014c15e0, sub_014c1630, sub_014c16e0,
    sub_014c1ff7, sub_014c2011, sub_014c2027,
    sub_019f8404_fix, sub_019f9b46_fix, sub_01a01e20_fix,
    sub_01bb5000,
    sub_01f687de, sub_01f687ea, sub_01f687f6, sub_01f6880e, sub_01f68816,
    sub_01f68823, sub_01f68829, sub_01f6882f, sub_01f68835,
};
