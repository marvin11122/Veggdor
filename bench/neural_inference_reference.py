#!/usr/bin/env python3
"""Independent reference for examples/neural_inference.mc; uses only Python stdlib."""
from time import perf_counter

X = [1, 2]
W1 = [[1, 2], [2, 1], [1, 1]]
W2 = [1, 2, 1]

def relu(v):
    return max(0, v)

def infer(x):
    hidden = [relu(sum(a*b for a, b in zip(x, row))) for row in W1]
    out = sum(a*b for a, b in zip(hidden, W2))
    return hidden, out

def main():
    hidden, out = infer(X)
    assert hidden == [5, 4, 3], hidden
    assert out == 16, out
    # Repeated reference runs are only a Python baseline, not a Veggdor timing.
    reps = 100_000
    t0 = perf_counter()
    for _ in range(reps):
        infer(X)
    elapsed = perf_counter() - t0
    print("reference: PASS")
    print(f"input={X} hidden={hidden} output={out}")
    print(f"python_reference_runs={reps} elapsed_seconds={elapsed:.6f}")
    print("Note: compare only after measuring Veggdor with the same workload and methodology.")

if __name__ == "__main__":
    main()
