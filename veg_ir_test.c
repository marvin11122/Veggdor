#include "veg_ir.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    veg_ir_module m;
    uint32_t entry, yes, no;
    uint64_t result = 0;
    char error[128];
    veg_ir_init(&m);
    assert(veg_ir_add_block(&m, &entry) == 0);
    assert(veg_ir_add_block(&m, &yes) == 0);
    assert(veg_ir_add_block(&m, &no) == 0);
    assert(veg_ir_emit_const(&m, entry, 0, VEG_IR_T_U64, 7) == 0);
    assert(veg_ir_emit_const(&m, entry, 1, VEG_IR_T_U64, 9) == 0);
    assert(veg_ir_emit_binary(&m, entry, VEG_IR_ADD, 2, 0, 1) == 0);
    assert(veg_ir_emit_const(&m, entry, 3, VEG_IR_T_U64, 10) == 0);
    assert(veg_ir_emit_binary(&m, entry, VEG_IR_LT, 4, 2, 3) == 0);
    assert(veg_ir_emit_branch(&m, entry, 4, yes, no) == 0);
    assert(veg_ir_emit_const(&m, yes, 5, VEG_IR_T_U64, 123) == 0);
    assert(veg_ir_emit_return(&m, yes, 5) == 0);
    assert(veg_ir_emit_const(&m, no, 6, VEG_IR_T_U64, 456) == 0);
    assert(veg_ir_emit_return(&m, no, 6) == 0);
    assert(veg_ir_verify(&m, error, sizeof error) == 0);
    assert(veg_ir_run(&m, &result) == 0 && result == 123);
    assert(veg_ir_dump(&m, stdout) == 0);

    /* Reject unterminated blocks. */
    veg_ir_init(&m);
    assert(veg_ir_add_block(&m, &entry) == 0);
    assert(veg_ir_emit_const(&m, entry, 0, VEG_IR_T_U64, 1) == 0);
    assert(veg_ir_verify(&m, error, sizeof error) != 0);

    /* Reject a branch with a non-boolean condition. */
    veg_ir_init(&m);
    assert(veg_ir_add_block(&m, &entry) == 0);
    assert(veg_ir_add_block(&m, &yes) == 0);
    assert(veg_ir_emit_const(&m, entry, 0, VEG_IR_T_U64, 1) == 0);
    assert(veg_ir_emit_branch(&m, entry, 0, yes, yes) == 0);
    assert(veg_ir_emit_const(&m, yes, 1, VEG_IR_T_U64, 2) == 0);
    assert(veg_ir_emit_return(&m, yes, 1) == 0);
    assert(veg_ir_verify(&m, error, sizeof error) != 0);
    puts("veg_ir_test: ok");
    return 0;
}
