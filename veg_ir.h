#ifndef VEG_IR_H
#define VEG_IR_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* First executable typed intermediate representation for Veggdor.
 * Values are SSA-like: each value ID is defined exactly once.
 * Arithmetic is explicitly wrapping unsigned 64-bit arithmetic.
 */
#define VEG_IR_MAX_VALUES 256
#define VEG_IR_MAX_BLOCKS 64
#define VEG_IR_MAX_INSTS 512

typedef enum {
    VEG_IR_T_INVALID = 0,
    VEG_IR_T_U64,
    VEG_IR_T_BOOL
} veg_ir_type;

typedef enum {
    VEG_IR_CONST = 1,
    VEG_IR_ADD,
    VEG_IR_SUB,
    VEG_IR_MUL,
    VEG_IR_EQ,
    VEG_IR_LT,
    VEG_IR_JUMP,
    VEG_IR_BRANCH,
    VEG_IR_RETURN
} veg_ir_opcode;

typedef struct {
    uint16_t opcode;
    uint16_t type;       /* result type for value-producing ops */
    uint32_t dst;        /* value ID; ignored by terminators */
    uint32_t a, b;       /* operands */
    uint64_t imm;        /* constant immediate */
    uint32_t target;     /* JUMP target block */
    uint32_t target_false; /* BRANCH false target */
} veg_ir_inst;

typedef struct {
    uint32_t first;
    uint32_t count;
} veg_ir_block;

typedef struct {
    veg_ir_inst insts[VEG_IR_MAX_INSTS];
    veg_ir_block blocks[VEG_IR_MAX_BLOCKS];
    uint32_t ninsts, nblocks, nvalues;
} veg_ir_module;

void veg_ir_init(veg_ir_module *m);
int veg_ir_add_block(veg_ir_module *m, uint32_t *block_id);
int veg_ir_emit_const(veg_ir_module *m, uint32_t block, uint32_t dst,
                      veg_ir_type type, uint64_t value);
int veg_ir_emit_binary(veg_ir_module *m, uint32_t block, veg_ir_opcode op,
                       uint32_t dst, uint32_t a, uint32_t b);
int veg_ir_emit_jump(veg_ir_module *m, uint32_t block, uint32_t target);
int veg_ir_emit_branch(veg_ir_module *m, uint32_t block, uint32_t cond,
                       uint32_t if_true, uint32_t if_false);
int veg_ir_emit_return(veg_ir_module *m, uint32_t block, uint32_t value);
int veg_ir_verify(const veg_ir_module *m, char *error, size_t error_size);
int veg_ir_run(const veg_ir_module *m, uint64_t *result);
int veg_ir_dump(const veg_ir_module *m, FILE *out);

#endif
