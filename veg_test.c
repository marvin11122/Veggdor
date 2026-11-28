#include <assert.h>
#include <stdio.h>
#include "veg.h"

static uint64_t mem[VEG_MEM_SIZE];

int main(void) {
    static veg_instr_t prog[8];
    size_t np;

    for (uint64_t i = 0; i < VEG_MEM_SIZE; i++) mem[i] = i + 1;

    /* add: a=0x0, b=0x8, out=0x20 -> out[k] = a[k]+b[k] = (k+1)+(k+9) */
    assert(veg_parse_line("add 0x20, 0x0, 0x8, 8", &prog[0]) == 0);
    np = 1;
    assert(veg_exec(prog, np, mem, VEG_MEM_SIZE) == 0);
    for (int k = 0; k < 8; k++)
        assert(mem[0x20 + k] == (uint64_t)(k + 1) + (uint64_t)(k + 9));

    /* mul: out[k] = a[k]*b[k] */
    assert(veg_parse_line("mul 0x28, 0x0, 0x8, 8", &prog[0]) == 0);
    np = 1;
    assert(veg_exec(prog, np, mem, VEG_MEM_SIZE) == 0);
    for (int k = 0; k < 8; k++)
        assert(mem[0x28 + k] == (uint64_t)(k + 1) * (uint64_t)(k + 9));

    /* red add over a=0x0 (lanes 1..8): sum = 36 */
    assert(veg_parse_line("red 0x30, 0x0, 8, add", &prog[0]) == 0);
    np = 1;
    assert(veg_exec(prog, np, mem, VEG_MEM_SIZE) == 0);
    assert(mem[0x30] == 36);

    /* red max over b=0x8 (lanes 9..16): max = 16 */
    assert(veg_parse_line("red 0x38, 0x8, 8, max", &prog[0]) == 0);
    np = 1;
    assert(veg_exec(prog, np, mem, VEG_MEM_SIZE) == 0);
    assert(mem[0x38] == 16);

    /* red min over a=0x0 (lanes 1..8): min = 1 */
    assert(veg_parse_line("red 0x40, 0x0, 8, min", &prog[0]) == 0);
    np = 1;
    assert(veg_exec(prog, np, mem, VEG_MEM_SIZE) == 0);
    assert(mem[0x40] == 1);

    /* ld/st: mem[0x48+k] = mem[0x8+k], k < 4 */
    assert(veg_parse_line("ld 0x48, 0x8, 4", &prog[0]) == 0);
    np = 1;
    assert(veg_exec(prog, np, mem, VEG_MEM_SIZE) == 0);
    for (int k = 0; k < 4; k++) assert(mem[0x48 + k] == mem[0x8 + k]);

    /* Reject negative and overflowing unsigned operands. */
    {
        veg_instr_t bad;
        assert(veg_parse_line("set 0, -1, 1", &bad) != 0);
        assert(veg_parse_line("set 0, 18446744073709551616, 1", &bad) != 0);
    }

    /* Hand-built instructions must also be range-checked without overflow. */
    {
        uint64_t small[16] = {0};
        size_t pc = 0;
        veg_instr_t bad[] = {
            { .op = V_SET, .v = { UINT64_MAX, 7, 2 } },
            { .op = V_LD, .v = { 0, UINT64_MAX, 2 } },
            { .op = V_ADD, .v = { 0, 1, UINT64_MAX, 2 } },
            { .op = V_RED, .v = { 0, UINT64_MAX, 2 }, .redop = 0 },
            { .op = V_RED, .v = { 0, 0, 1 }, .redop = 99 }
        };
        for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
            pc = 0;
            assert(veg_step(&bad[i], 1, small, 16, &pc) == -1);
            assert(pc == 0);
        }
        /* A zero-length range at the exact end is valid for vector ops. */
        veg_instr_t zero = { .op = V_SET, .v = { 16, 123, 0 } };
        pc = 0;
        assert(veg_step(&zero, 1, small, 16, &pc) == 0);
        assert(pc == 1);
    }

    /* File parser: comments/blanks are ignored, malformed code is fatal. */
    {
        veg_instr_t parsed[4];
        size_t count = 99;
        FILE *src = tmpfile();
        assert(src != NULL);
        fputs("; comment\\n\\n  ; indented comment\\nset 0, 7, 1\\n", src);
        rewind(src);
        assert(veg_parse_file(src, parsed, 4, &count) == 0);
        assert(count == 1);
        fclose(src);

        src = tmpfile();
        assert(src != NULL);
        fputs("set 0, 7, 1\\nthis_is_not_valid\\n", src);
        rewind(src);
        count = 99;
        assert(veg_parse_file(src, parsed, 4, &count) == -1);
        assert(count == 0);
        fclose(src);
    }

    printf("veg_test: ok (core ops + parser/range overflow regressions)\n");
    return 0;
}
