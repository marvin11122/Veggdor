#include "veg_ir.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef struct { uint8_t defined; veg_ir_type type; uint64_t value; } ir_value;

static int set_error(char *out, size_t n, const char *fmt, ...)
{
    if (out && n) {
        va_list ap;
        va_start(ap, fmt);
        (void)vsnprintf(out, n, fmt, ap);
        va_end(ap);
    }
    return -1;
}

void veg_ir_init(veg_ir_module *m)
{
    if (m) memset(m, 0, sizeof *m);
}

int veg_ir_add_block(veg_ir_module *m, uint32_t *id)
{
    if (!m || !id || m->nblocks >= VEG_IR_MAX_BLOCKS) return -1;
    *id = m->nblocks++;
    m->blocks[*id].first = m->ninsts;
    return 0;
}

static int emit(veg_ir_module *m, uint32_t block, veg_ir_inst in)
{
    if (!m || block >= m->nblocks || m->ninsts >= VEG_IR_MAX_INSTS)
        return -1;
    veg_ir_block *b = &m->blocks[block];
    if (b->count == 0) b->first = m->ninsts;
    else if (b->first + b->count != m->ninsts) return -1;
    if (b->count && (m->insts[m->ninsts - 1].opcode == VEG_IR_JUMP ||
        m->insts[m->ninsts - 1].opcode == VEG_IR_BRANCH ||
        m->insts[m->ninsts - 1].opcode == VEG_IR_RETURN)) return -1;
    m->insts[m->ninsts++] = in;
    b->count++;
    return 0;
}

int veg_ir_emit_const(veg_ir_module *m, uint32_t block, uint32_t dst,
                      veg_ir_type type, uint64_t value)
{
    if (type != VEG_IR_T_U64 && type != VEG_IR_T_BOOL) return -1;
    if (dst >= VEG_IR_MAX_VALUES) return -1;
    veg_ir_inst in = {0};
    in.opcode = VEG_IR_CONST; in.type = (uint16_t)type;
    in.dst = dst; in.imm = type == VEG_IR_T_BOOL ? !!value : value;
    if (emit(m, block, in)) return -1;
    if (dst >= m->nvalues) m->nvalues = dst + 1;
    return 0;
}

int veg_ir_emit_binary(veg_ir_module *m, uint32_t block, veg_ir_opcode op,
                       uint32_t dst, uint32_t a, uint32_t b)
{
    if (dst >= VEG_IR_MAX_VALUES || a >= VEG_IR_MAX_VALUES ||
        b >= VEG_IR_MAX_VALUES ||
        (op != VEG_IR_ADD && op != VEG_IR_SUB && op != VEG_IR_MUL &&
         op != VEG_IR_EQ && op != VEG_IR_LT)) return -1;
    veg_ir_inst in = {0};
    in.opcode = (uint16_t)op;
    in.type = (uint16_t)((op == VEG_IR_EQ || op == VEG_IR_LT) ?
                         VEG_IR_T_BOOL : VEG_IR_T_U64);
    in.dst = dst; in.a = a; in.b = b;
    if (emit(m, block, in)) return -1;
    if (dst >= m->nvalues) m->nvalues = dst + 1;
    return 0;
}

int veg_ir_emit_jump(veg_ir_module *m, uint32_t block, uint32_t target)
{
    veg_ir_inst in = {0}; in.opcode = VEG_IR_JUMP; in.target = target;
    return emit(m, block, in);
}

int veg_ir_emit_branch(veg_ir_module *m, uint32_t block, uint32_t cond,
                       uint32_t yes, uint32_t no)
{
    if (cond >= VEG_IR_MAX_VALUES) return -1;
    veg_ir_inst in = {0}; in.opcode = VEG_IR_BRANCH;
    in.a = cond; in.target = yes; in.target_false = no;
    return emit(m, block, in);
}

int veg_ir_emit_return(veg_ir_module *m, uint32_t block, uint32_t value)
{
    if (value >= VEG_IR_MAX_VALUES) return -1;
    veg_ir_inst in = {0}; in.opcode = VEG_IR_RETURN; in.a = value;
    return emit(m, block, in);
}

int veg_ir_verify(const veg_ir_module *m, char *err, size_t errn)
{
    ir_value values[VEG_IR_MAX_VALUES] = {{0}};
    uint32_t expected = 0;
    if (!m || !m->nblocks || m->nblocks > VEG_IR_MAX_BLOCKS ||
        m->ninsts > VEG_IR_MAX_INSTS || m->nvalues > VEG_IR_MAX_VALUES)
        return set_error(err, errn, "invalid module dimensions");
    for (uint32_t bi = 0; bi < m->nblocks; bi++) {
        const veg_ir_block *b = &m->blocks[bi];
        if (b->first != expected || b->count == 0 ||
            b->first > m->ninsts || b->count > m->ninsts - b->first)
            return set_error(err, errn, "block %u has invalid instruction range", bi);
        expected += b->count;
        const veg_ir_inst *term = &m->insts[b->first + b->count - 1];
        if (term->opcode != VEG_IR_JUMP && term->opcode != VEG_IR_BRANCH &&
            term->opcode != VEG_IR_RETURN)
            return set_error(err, errn, "block %u has no terminator", bi);
        for (uint32_t j = 0; j < b->count; j++) {
            const veg_ir_inst *in = &m->insts[b->first + j];
            int is_term = j + 1 == b->count;
            if (is_term != (in->opcode == VEG_IR_JUMP ||
                in->opcode == VEG_IR_BRANCH || in->opcode == VEG_IR_RETURN))
                return set_error(err, errn, "block %u has misplaced terminator", bi);
            if (in->opcode == VEG_IR_CONST) {
                if (in->dst >= m->nvalues || values[in->dst].defined ||
                    (in->type != VEG_IR_T_U64 && in->type != VEG_IR_T_BOOL))
                    return set_error(err, errn, "invalid/duplicate definition v%u", in->dst);
                values[in->dst].defined = 1;
                values[in->dst].type = (veg_ir_type)in->type;
            } else if (in->opcode == VEG_IR_ADD || in->opcode == VEG_IR_SUB ||
                       in->opcode == VEG_IR_MUL || in->opcode == VEG_IR_EQ ||
                       in->opcode == VEG_IR_LT) {
                if (in->dst >= m->nvalues || values[in->dst].defined ||
                    in->a >= m->nvalues || in->b >= m->nvalues ||
                    !values[in->a].defined || !values[in->b].defined)
                    return set_error(err, errn, "undefined or duplicate value in block %u", bi);
                if (values[in->a].type != VEG_IR_T_U64 ||
                    values[in->b].type != VEG_IR_T_U64)
                    return set_error(err, errn, "binary operands must be u64");
                veg_ir_type want = (in->opcode == VEG_IR_EQ || in->opcode == VEG_IR_LT) ?
                                   VEG_IR_T_BOOL : VEG_IR_T_U64;
                if (in->type != want) return set_error(err, errn, "wrong result type");
                values[in->dst].defined = 1; values[in->dst].type = want;
            } else if (in->opcode == VEG_IR_BRANCH) {
                if (in->a >= m->nvalues || !values[in->a].defined ||
                    values[in->a].type != VEG_IR_T_BOOL ||
                    in->target >= m->nblocks || in->target_false >= m->nblocks)
                    return set_error(err, errn, "invalid branch in block %u", bi);
            } else if (in->opcode == VEG_IR_JUMP) {
                if (in->target >= m->nblocks)
                    return set_error(err, errn, "invalid jump in block %u", bi);
            } else if (in->opcode == VEG_IR_RETURN) {
                if (in->a >= m->nvalues || !values[in->a].defined)
                    return set_error(err, errn, "return uses undefined value");
            } else return set_error(err, errn, "unknown opcode %u", in->opcode);
        }
    }
    if (expected != m->ninsts)
        return set_error(err, errn, "orphan instructions after final block");
    if (err && errn) err[0] = '\0';
    return 0;
}

int veg_ir_run(const veg_ir_module *m, uint64_t *result)
{
    ir_value v[VEG_IR_MAX_VALUES] = {{0}};
    char error[128];
    if (!result || veg_ir_verify(m, error, sizeof error)) return -1;
    uint32_t block = 0;
    for (uint64_t steps = 0; steps < 1000000; steps++) {
        const veg_ir_block *b = &m->blocks[block];
        int transferred = 0;
        for (uint32_t j = 0; j < b->count; j++) {
            const veg_ir_inst *in = &m->insts[b->first + j];
            switch (in->opcode) {
            case VEG_IR_CONST: v[in->dst].value = in->imm; break;
            case VEG_IR_ADD: v[in->dst].value = v[in->a].value + v[in->b].value; break;
            case VEG_IR_SUB: v[in->dst].value = v[in->a].value - v[in->b].value; break;
            case VEG_IR_MUL: v[in->dst].value = v[in->a].value * v[in->b].value; break;
            case VEG_IR_EQ: v[in->dst].value = v[in->a].value == v[in->b].value; break;
            case VEG_IR_LT: v[in->dst].value = v[in->a].value < v[in->b].value; break;
            case VEG_IR_JUMP: block = in->target; transferred = 1; break;
            case VEG_IR_BRANCH: block = v[in->a].value ? in->target : in->target_false;
                transferred = 1; break;
            case VEG_IR_RETURN: *result = v[in->a].value; return 0;
            default: return -1;
            }
            if (transferred) break;
        }
        if (!transferred) return -1;
    }
    return -1; /* deterministic execution fuel limit */
}

int veg_ir_dump(const veg_ir_module *m, FILE *out)
{
    if (!m || !out) return -1;
    for (uint32_t bi = 0; bi < m->nblocks; bi++) {
        const veg_ir_block *b = &m->blocks[bi];
        if (fprintf(out, "b%u:\n", bi) < 0) return -1;
        for (uint32_t j = 0; j < b->count; j++) {
            const veg_ir_inst *in = &m->insts[b->first + j];
            int r = 0;
            switch (in->opcode) {
            case VEG_IR_CONST: r = fprintf(out, "  v%u = const.%s %llu\n", in->dst,
                in->type == VEG_IR_T_BOOL ? "bool" : "u64",
                (unsigned long long)in->imm); break;
            case VEG_IR_ADD: case VEG_IR_SUB: case VEG_IR_MUL: case VEG_IR_EQ: case VEG_IR_LT:
                r = fprintf(out, "  v%u = op%u v%u, v%u\n", in->dst, in->opcode, in->a, in->b); break;
            case VEG_IR_JUMP: r = fprintf(out, "  jump b%u\n", in->target); break;
            case VEG_IR_BRANCH: r = fprintf(out, "  branch v%u, b%u, b%u\n", in->a, in->target, in->target_false); break;
            case VEG_IR_RETURN: r = fprintf(out, "  return v%u\n", in->a); break;
            default: return -1;
            }
            if (r < 0) return -1;
        }
    }
    return ferror(out) ? -1 : 0;
}
