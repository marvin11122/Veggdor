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
    uint32_t def_block[VEG_IR_MAX_VALUES];
    uint32_t def_pos[VEG_IR_MAX_VALUES];
    uint64_t preds[VEG_IR_MAX_BLOCKS] = {0};
    uint64_t succs[VEG_IR_MAX_BLOCKS] = {0};
    uint64_t reachable = 0;
    uint64_t dom[VEG_IR_MAX_BLOCKS] = {0};
    uint32_t expected = 0;

    if (!m || !m->nblocks || m->nblocks > VEG_IR_MAX_BLOCKS ||
        m->ninsts > VEG_IR_MAX_INSTS || m->nvalues > VEG_IR_MAX_VALUES)
        return set_error(err, errn, "invalid module dimensions");

    /* Pass 1: validate block layout, terminators, definitions and CFG edges. */
    for (uint32_t bi = 0; bi < m->nblocks; bi++) {
        const veg_ir_block *blk = &m->blocks[bi];
        if (blk->first != expected || blk->count == 0 ||
            blk->first > m->ninsts || blk->count > m->ninsts - blk->first)
            return set_error(err, errn, "block %u has invalid instruction range", bi);
        expected += blk->count;
        const veg_ir_inst *term = &m->insts[blk->first + blk->count - 1];
        if (term->opcode != VEG_IR_JUMP && term->opcode != VEG_IR_BRANCH &&
            term->opcode != VEG_IR_RETURN)
            return set_error(err, errn, "block %u has no terminator", bi);

        for (uint32_t j = 0; j < blk->count; j++) {
            const veg_ir_inst *in = &m->insts[blk->first + j];
            int terminator = in->opcode == VEG_IR_JUMP ||
                             in->opcode == VEG_IR_BRANCH ||
                             in->opcode == VEG_IR_RETURN;
            if ((j + 1 == blk->count) != terminator)
                return set_error(err, errn, "block %u has misplaced terminator", bi);

            if (in->opcode == VEG_IR_CONST || in->opcode == VEG_IR_ADD ||
                in->opcode == VEG_IR_SUB || in->opcode == VEG_IR_MUL ||
                in->opcode == VEG_IR_EQ || in->opcode == VEG_IR_LT) {
                if (in->dst >= m->nvalues || values[in->dst].defined)
                    return set_error(err, errn, "invalid/duplicate definition v%u", in->dst);
                veg_ir_type want = in->opcode == VEG_IR_CONST ?
                    (veg_ir_type)in->type :
                    ((in->opcode == VEG_IR_EQ || in->opcode == VEG_IR_LT) ?
                     VEG_IR_T_BOOL : VEG_IR_T_U64);
                if (want != VEG_IR_T_U64 && want != VEG_IR_T_BOOL)
                    return set_error(err, errn, "invalid type for v%u", in->dst);
                if (in->opcode != VEG_IR_CONST && in->type != want)
                    return set_error(err, errn, "wrong result type for v%u", in->dst);
                values[in->dst].defined = 1;
                values[in->dst].type = want;
                def_block[in->dst] = bi;
                def_pos[in->dst] = j;
            } else if (in->opcode == VEG_IR_JUMP) {
                if (in->target >= m->nblocks)
                    return set_error(err, errn, "invalid jump in block %u", bi);
                succs[bi] |= UINT64_C(1) << in->target;
                preds[in->target] |= UINT64_C(1) << bi;
            } else if (in->opcode == VEG_IR_BRANCH) {
                if (in->target >= m->nblocks || in->target_false >= m->nblocks)
                    return set_error(err, errn, "invalid branch targets in block %u", bi);
                succs[bi] |= UINT64_C(1) << in->target;
                succs[bi] |= UINT64_C(1) << in->target_false;
                preds[in->target] |= UINT64_C(1) << bi;
                preds[in->target_false] |= UINT64_C(1) << bi;
            } else if (in->opcode != VEG_IR_RETURN) {
                return set_error(err, errn, "unknown opcode %u", in->opcode);
            }
        }
    }
    if (expected != m->ninsts)
        return set_error(err, errn, "orphan instructions after final block");

    /* Reachability: the entry block is b0; unreachable blocks are rejected. */
    {
        uint32_t work[VEG_IR_MAX_BLOCKS], nwork = 0;
        work[nwork++] = 0;
        reachable = UINT64_C(1);
        while (nwork) {
            uint32_t cur = work[--nwork];
            uint64_t edges = succs[cur] & ~reachable;
            for (uint32_t k = 0; k < m->nblocks; k++) {
                uint64_t bit = UINT64_C(1) << k;
                if (edges & bit) {
                    reachable |= bit;
                    work[nwork++] = k;
                }
            }
        }
    }
    if (reachable != (m->nblocks == 64 ? UINT64_MAX :
                      ((UINT64_C(1) << m->nblocks) - 1)))
        return set_error(err, errn, "module contains unreachable blocks");

    /* Iterative dominators: dom(entry)={entry}; others start as all blocks. */
    dom[0] = UINT64_C(1);
    for (uint32_t bi = 1; bi < m->nblocks; bi++)
        dom[bi] = reachable;
    {
        int changed;
        do {
            changed = 0;
            for (uint32_t bi = 1; bi < m->nblocks; bi++) {
                uint64_t p = preds[bi];
                uint64_t intersection = reachable;
                if (!p) return set_error(err, errn, "block %u has no predecessor", bi);
                for (uint32_t k = 0; k < m->nblocks; k++)
                    if (p & (UINT64_C(1) << k)) intersection &= dom[k];
                uint64_t next = intersection | (UINT64_C(1) << bi);
                if (next != dom[bi]) { dom[bi] = next; changed = 1; }
            }
        } while (changed);
    }

    /* Pass 2: every use must be defined and its definition must dominate it. */
    for (uint32_t bi = 0; bi < m->nblocks; bi++) {
        const veg_ir_block *blk = &m->blocks[bi];
        for (uint32_t j = 0; j < blk->count; j++) {
            const veg_ir_inst *in = &m->insts[blk->first + j];
            uint32_t uses[2], nuses = 0;
            if (in->opcode == VEG_IR_ADD || in->opcode == VEG_IR_SUB ||
                in->opcode == VEG_IR_MUL || in->opcode == VEG_IR_EQ ||
                in->opcode == VEG_IR_LT) {
                uses[nuses++] = in->a; uses[nuses++] = in->b;
            } else if (in->opcode == VEG_IR_BRANCH || in->opcode == VEG_IR_RETURN) {
                uses[nuses++] = in->a;
            }
            for (uint32_t k = 0; k < nuses; k++) {
                uint32_t id = uses[k];
                if (id >= m->nvalues || !values[id].defined)
                    return set_error(err, errn, "use of undefined value v%u in block %u", id, bi);
                uint32_t db = def_block[id];
                if (!(dom[bi] & (UINT64_C(1) << db)) ||
                    (db == bi && def_pos[id] >= j))
                    return set_error(err, errn, "definition of v%u does not dominate use in block %u", id, bi);
            }
            if (in->opcode == VEG_IR_ADD || in->opcode == VEG_IR_SUB ||
                in->opcode == VEG_IR_MUL || in->opcode == VEG_IR_EQ ||
                in->opcode == VEG_IR_LT) {
                if (values[in->a].type != VEG_IR_T_U64 ||
                    values[in->b].type != VEG_IR_T_U64)
                    return set_error(err, errn, "binary operands must be u64");
            } else if (in->opcode == VEG_IR_BRANCH &&
                       values[in->a].type != VEG_IR_T_BOOL) {
                return set_error(err, errn, "branch condition must be bool");
            }
        }
    }
    if (err && errn) err[0] = '\\0';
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
