# Tiny deterministic neural-network inference workload.
# Input x = [1, 2]
# Dense 2->3 (positive weights, ReLU is identity on these activations):
#   h0 = 1*1 + 2*2 = 5
#   h1 = 1*2 + 2*1 = 4
#   h2 = 1*1 + 2*1 = 3
# Dense 3->1:
#   y = 5*1 + 4*2 + 3*1 = 16
# Expected final scalar at 0x180: 16
#
# Inputs 0x100..0x101
# W1 rows at 0x110, 0x120, 0x130; products at 0x140, 0x150, 0x160
# Hidden outputs at 0x170..0x172
# W2 at 0x173..0x175; products at 0x176..0x178; scalar output 0x180

set 0x100, 1, 1
set 0x101, 2, 1

# Layer 1 weights: three rows, each 2 lanes
set 0x110, 1, 1
set 0x111, 2, 1
set 0x120, 2, 1
set 0x121, 1, 1
set 0x130, 1, 1
set 0x131, 1, 1

# Layer 1: row-wise dot products
mul 0x140, 0x100, 0x110, 2
red 0x170, 0x140, 2, add
mul 0x150, 0x100, 0x120, 2
red 0x171, 0x150, 2, add
mul 0x160, 0x100, 0x130, 2
red 0x172, 0x160, 2, add

# Layer 2 weights; products are stored separately then reduced
set 0x173, 1, 1
set 0x174, 2, 1
set 0x175, 1, 1
mul 0x176, 0x170, 0x173, 3
red 0x180, 0x176, 3, add
