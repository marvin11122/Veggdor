# Veggdor Language Roadmap

This roadmap separates architecture from delivered capability. A milestone is
complete only when code, tests, examples, and documentation agree.

## Stage 0 — Baseline and conformance
- [ ] Freeze and document V1 instruction semantics.
- [ ] Add parser diagnostics with file, line, and column.
- [ ] Reject malformed lines instead of silently skipping them.
- [ ] Add instruction-level golden tests and randomized differential tests.
- [ ] Establish sanitizer builds and reproducible CI.
- [ ] Document current V2/V3 implemented subsets precisely.

## Stage 1 — Typed universal core
- [ ] Define source grammar and stable language versioning.
- [ ] Add scalar types, arrays/slices, records, enums, and result/option types.
- [ ] Implement lexical scopes, block expressions, and complete control flow.
- [ ] Add type checker and name resolver.
- [ ] Add source spans and structured diagnostics.
- [ ] Keep existing V1/V2/V3 programs working as compatibility fixtures.

## Stage 2 — Typed Veggdor IR (VIR)
- [ ] Define SSA or an equivalently explicit control-flow representation.
- [ ] Specify value types, memory operations, effects, and terminators.
- [ ] Build an IR verifier with negative tests.
- [ ] Add stable text dump and source maps.
- [ ] Define total lowering from VIR to current machine IR where possible.
- [ ] Add interpreter for VIR as a semantic reference.

## Stage 3 — Functions, modules, packages
- [ ] Replace global call slots with explicit activation frames.
- [ ] Support recursion and re-entrant calls with frame bounds checks.
- [ ] Add modules, imports, separate compilation, and linking.
- [ ] Define generics and monomorphization or another explicit strategy.
- [ ] Version package metadata and dependency resolution.

## Stage 4 — Memory safety and systems interface
- [ ] Specify ownership/borrowing or another memory-safety model.
- [ ] Define allocation and deallocation APIs with explicit failure behavior.
- [ ] Define ABI, layout, alignment, atomics, and memory ordering.
- [ ] Mark raw pointers and unchecked operations as unsafe.
- [ ] Add C ABI interoperability tests.

## Stage 5 — Effects and runtime
- [ ] Replace untyped host callback assumptions with typed capability handles.
- [ ] Add filesystem, process, clock, and network interfaces.
- [ ] Make effect requirements visible and testable.
- [ ] Add deterministic test hosts and capability-denial tests.
- [ ] Define async/concurrency only with cancellation and memory semantics.

## Stage 6 — Standard library
- [ ] Strings, bytes, collections, iterators, formatting.
- [ ] Files, paths, environment, errors, serialization.
- [ ] Math, linear algebra, statistics.
- [ ] Testing, logging, command-line argument support.
- [ ] Package manager and documentation generator.

## Stage 7 — Backends
- [ ] Portable bytecode format and reference interpreter.
- [ ] Native x86-64 backend.
- [ ] WebAssembly backend.
- [ ] GPU backend for explicitly supported operations.
- [ ] Freestanding/bare-metal target with documented runtime contract.
- [ ] Cross-backend conformance tests.

## Stage 8 — Universal-purpose release gate
- [ ] CLI, data, numerical, modular, systems, concurrency, networking,
      GPU/vector, and freestanding examples all compile and run.
- [ ] Every example has an independent expected-output test.
- [ ] Compiler and runtime pass sanitizers and fuzzing corpus.
- [ ] Reproducible multi-target release build.
- [ ] Language specification matches implementation.
- [ ] Known limitations and unsupported features published.

## Rules for progress reports

Use exactly these distinctions:
- **Implemented:** code exists.
- **Tested:** automated test actually ran and passed.
- **Verified:** a stated property has a proof or independently checked evidence
  whose scope is explicit.
- **Designed:** specification exists, implementation does not.
- **Experimental:** behavior exists but is unstable or incompletely tested.

Never promote a designed feature to implemented or a passing test to a proof.
