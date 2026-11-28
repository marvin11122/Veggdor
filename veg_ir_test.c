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
    /* Reject a value defined on only one side of a diamond at the merge. */
    veg_ir_init(&m);
    {
        uint32_t entry2, left, right, merge;
        assert(veg_ir_add_block(&m, &entry2) == 0);
        assert(veg_ir_add_block(&m, &left) == 0);
        assert(veg_ir_add_block(&m, &right) == 0);
        assert(veg_ir_add_block(&m, &merge) == 0);
        assert(veg_ir_emit_const(&m, entry2, 0, VEG_IR_T_BOOL, 1) == 0);
        assert(veg_ir_emit_branch(&m, entry2, 0, left, right) == 0);
        assert(veg_ir_emit_const(&m, left, 1, VEG_IR_T_U64, 11) == 0);
        assert(veg_ir_emit_jump(&m, left, merge) == 0);
        assert(veg_ir_emit_const(&m, right, 2, VEG_IR_T_U64, 22) == 0);
        assert(veg_ir_emit_jump(&m, right, merge) == 0);
        assert(veg_ir_emit_binary(&m, merge, VEG_IR_ADD, 3, 1, 1) == 0);
        assert(veg_ir_emit_return(&m, merge, 3) == 0);
        assert(veg_ir_verify(&m, error, sizeof error) != 0);
    }

    /* A loop may use an invariant value defined in its dominating entry. */
    veg_ir_init(&m);
    {
        uint32_t entry2, loop, exit;
        assert(veg_ir_add_block(&m, &entry2) == 0);
        assert(veg_ir_add_block(&m, &loop) == 0);
        assert(veg_ir_add_block(&m, &exit) == 0);
        assert(veg_ir_emit_const(&m, entry2, 0, VEG_IR_T_U64, 7) == 0);
        assert(veg_ir_emit_const(&m, entry2, 1, VEG_IR_T_BOOL, 0) == 0);
        assert(veg_ir_emit_jump(&m, entry2, loop) == 0);
        assert(veg_ir_emit_branch(&m, loop, 1, loop, exit) == 0);
        assert(veg_ir_emit_return(&m, exit, 0) == 0);
        assert(veg_ir_verify(&m, error, sizeof error) == 0);
    }

    puts("veg_ir_test: ok");
    return 0;
}
