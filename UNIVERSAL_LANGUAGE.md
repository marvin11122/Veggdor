# Veggdor — Universal Language Architecture

**Status: architecture proposal, not an implemented language version.**

Veggdor's goal is to become a universal-purpose programming language while
preserving its defining property: source programs must have explicit,
inspectable semantics and a mechanically defined path to execution.

"Universal" has two distinct meanings:

1. **Universal-purpose:** suitable for systems software, applications,
   scripting, data processing, scientific computing, and AI workloads.
2. **Computational universality:** able to express general computation.
   The current machine has conditional and unconditional jumps, but the
   completeness of every surface-language subset must be demonstrated by
   concrete programs and tests. Do not infer this property from branding.

This document defines the direction. It does not claim that all features below
already exist.

## 1. Design principles

- One language, multiple programming styles; no separate incompatible DSLs.
- A small semantic core; libraries and modules provide most higher-level power.
- Explicit effects: I/O, filesystem, network, clocks, processes, and devices
  cross a visible host boundary.
- Explicit memory and data layout where representation matters.
- Safe defaults, with separately marked low-level/unsafe operations.
- Deterministic integer semantics; numeric floating-point semantics specified
  by type and target.
- Portable source and intermediate representation; target-specific backends
  may optimize but must preserve defined behavior.
- Every compiler phase emits diagnostics and can produce inspectable IR.
- Tests, reference interpreters, fuzzing, and formal models are evidence;
  none may be described as a proof unless the proof actually covers the claim.

## 2. Layered architecture

```
Libraries / packages / application frameworks
                |
Universal surface language (modules, types, functions, control flow)
                |
Typed, effect-aware intermediate representation (VIR)
                |
Verified lowering + optimizer (each pass has invariants)
                |
Portable bytecode / Veggdor machine IR
                |
Interpreter | native CPU | GPU | WASM | bare-metal backends
                |
Explicit host capability interface
```

The existing V1 lane machine remains a useful low-level execution target.
It should not be forced to carry every high-level language concept directly.
A typed IR is the bridge between expressive source code and explicit machine
operations.

## 3. Core language domains

### Values and types

The language should eventually define:
- fixed-width integers: `u8/u16/u32/u64`, `i8/i16/i32/i64`;
- `bool`, `unit`, byte and Unicode text types;
- `f32/f64` with specified IEEE-754 behavior;
- arrays, slices, tuples, records, enums, and tagged unions;
- references, explicit ownership/borrowing, and controlled raw pointers;
- generic functions and parametric data types;
- explicit error/result types and optional values.

The existing `v1` and `v8` lane-oriented types remain available as
low-level vector types, not as the only general-purpose types.

### Control and composition

- lexical scopes and block expressions;
- `if/else`, `while`, bounded iteration, and pattern matching;
- functions, closures, recursion, and generics;
- modules, imports, package boundaries, and a linker;
- structured concurrency and async tasks only after their cancellation,
  memory, and effect semantics are specified.

### Effects and capabilities

I/O is not an implicit instruction. A program receives capabilities such as
`fs.read`, `fs.write`, `net.connect`, `clock.read`, or `process.spawn`.
The host grants only the capabilities requested and authorized. Effects must
be visible in function signatures or an equivalent effect system.

### Systems programming

The language needs explicit layout, alignment, atomics, memory ordering,
interrupt/ABI boundaries, foreign-function interfaces, and an unsafe subset.
These are separate, target-aware facilities; they must not be simulated by
undefined behavior.

### Data, math, and AI

Vectors, matrices, tensors, SIMD, GPU kernels, serialization, and numerical
libraries should be standard libraries or typed IR operations with specified
semantics. The tiny neural inference example is an application-level regression
fixture, not evidence that a complete ML stack exists.

## 4. Compiler contract

Every source program follows this pipeline:

1. Lexing and parsing produce a syntax tree with source spans.
2. Name resolution produces stable symbol identities.
3. Type checking rejects invalid operations before lowering.
4. Effect checking validates required capabilities.
5. Typed VIR records values, control flow, memory regions, and effects.
6. Verification checks IR invariants before and after each transformation.
7. Lowering maps VIR to a target representation.
8. The runtime or backend executes only validated target code.

The compiler must support:
- deterministic builds and reproducible diagnostics;
- source maps from machine operations back to source spans;
- readable IR dumps and per-pass dumps;
- explicit target triples and feature detection;
- versioned package and bytecode formats;
- resource limits for compilation and execution.

## 5. Safety and memory model

The safe subset must prevent out-of-bounds access, use-after-free, data races
where the language claims race freedom, invalid type punning, and uninitialized
reads. The unsafe subset may expose lower-level operations but must be
syntactically marked and documented with preconditions.

Memory layout and ABI rules are part of the specification. Integer overflow,
shift behavior, pointer provenance, aliasing, atomics, and concurrency must
never be left to accidental host compiler behavior.

## 6. Standard library strategy

A universal language needs a stable, portable standard library:
- core: collections, iterators, strings, formatting, errors;
- system: files, paths, processes, environment, clocks;
- data: parsing, serialization, compression, hashing;
- math: numeric traits, linear algebra, statistics;
- concurrency: channels, synchronization, task runtime;
- platform: sockets, graphics, device and OS interfaces behind capabilities.

Keep the compiler small. Put domain-specific functionality in versioned
libraries wherever possible.

## 7. Compatibility with current Veggdor

Current repository reality:
- V1: flat `uint64_t` lane machine and executor;
- V2: limited structured surface frontend;
- V3: implemented subset for functions and fixed-layout structs;
- explicit host callback for effects;
- partial Lean model, not yet a proof of executor equivalence.

The existing V3 calling convention uses fixed global argument, return, and
continuation lanes. It is a useful prototype but is not sufficient for
re-entrant calls, recursion, or concurrent execution without a properly
specified frame model. The universal compiler must introduce explicit
per-call frames and verified stack/frame management before claiming those
features.

## 8. Acceptance criteria for "universal-purpose"

Do not call the language universal-purpose until the repository contains
working, tested examples in each domain below:

1. CLI application with arguments, files, errors, and tests.
2. Data transformation tool with collections and text/byte handling.
3. Numerical program with defined integer and floating-point behavior.
4. Modular multi-file program with package imports and linking.
5. Systems example with explicit ABI and memory layout.
6. Concurrent program with specified synchronization semantics.
7. Network service using explicit capabilities.
8. GPU/vector workload with a portable reference implementation.
9. Bare-metal or freestanding example on a documented target.
10. Cross-target reproducible build and conformance suite.

Each example must compile and run; documentation alone does not count.

## 9. Non-goals

- Replacing every language by syntax imitation.
- Adding keywords for every domain.
- Claiming formal verification because a Lean file exists.
- Claiming portability without multiple tested backends.
- Hiding host calls, memory allocation, or runtime behavior behind magic.

The north star is one coherent language with explicit semantics, portable
abstractions, and a low-level execution model that can be inspected.
