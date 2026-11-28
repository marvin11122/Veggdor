# Veggdor tiny neural inference benchmark

This is a deterministic, integer-only, tiny dense network intended to exercise
Veggdor's explicit vector machine—not to claim useful AI model performance.

## Model

- Input: \(x=[1,2]\)
- Dense 2→3 weights: \(W_1=[[1,2],[2,1],[1,1]]\)
- ReLU activation
- Dense 3→1 weights: \(W_2=[1,2,1]\)
- No biases in this test fixture

The hidden values are \([5,4,3]\). They are all nonnegative, so ReLU leaves
them unchanged. The output is \(5+2(4)+3=16\).

## Files

- `examples/neural_inference.mc`: Veggdor instruction workload.
- `bench/neural_inference_reference.py`: independent Python reference and sanity check.

## Run

From the repository root:

```sh
make
./veg_mc examples/neural_inference.mc
./veg_mc --trace examples/neural_inference.mc
python3 bench/neural_inference_reference.py
```

Inspect the final memory dump for hidden lanes `0x170..0x172` = 5, 4, 3
and output lane `0x180` = 16. The reference script verifies the mathematics
independently. Runtime and performance are not yet certified; run the Veggdor
program locally and capture the actual result before publishing a benchmark.

## Scope

This workload demonstrates dense-layer arithmetic as explicit multiply and
reduction instructions. ReLU is documented as identity for this chosen positive
fixture; it is not implemented as a separate instruction here. No performance
comparison is valid until the Veggdor runtime is measured under a controlled,
repeatable procedure.
