# VecMath: deterministic vector arithmetic demonstration
# A = [1, 2, 3, 4], B = [5, 6, 7, 8]
# Expected:
#   A+B = [6, 8, 10, 12] at 0x120..0x123
#   A*B = [5, 12, 21, 32] at 0x130..0x133
#   sum(A+B) = 36 at 0x140
#   dot(A,B) = 70 at 0x141
#   sum(A*B) = 70 at 0x142

set 0x100, 1, 1
set 0x101, 2, 1
set 0x102, 3, 1
set 0x103, 4, 1

set 0x110, 5, 1
set 0x111, 6, 1
set 0x112, 7, 1
set 0x113, 8, 1

# Vector addition and element-wise multiplication
add 0x120, 0x100, 0x110, 4
mul 0x130, 0x100, 0x110, 4

# Reductions
red 0x140, 0x120, 4, add
red 0x141, 0x130, 4, add
red 0x142, 0x130, 4, add
