# Harness Engineering for fdk-aac

[中文版](README.zh-CN.md)

This repository is based on Fraunhofer FDK AAC. Its goal is not to rewrite the AAC codec library, but to build a practical Harness around a real, complex, long-running engineering task: helping code agents continuously add high-quality unit tests to `fdk-aac`, while using coverage data, state tracking, execution plans, and review hooks to keep the work observable and verifiable.

`fdk-aac` provides AAC audio encoding and decoding. This repository keeps the original C/C++ and CMake project structure, then adds GoogleTest unit tests, LLVM coverage scripts, a SQLite coverage status database, agent execution plans, and a post-commit review hook. Together, these pieces form a concrete Harness Engineering experiment on a real codebase.

## Background

Harness Engineering is about everything around the model that drives, constrains, observes, and verifies an agent's work.

In this repository, the long-running task is to add unit tests to a low-level codec library. That makes it a useful Harness Engineering case study because:

- The codebase is large enough to involve multiple domains: encoding, decoding, transport parsing, SBR, DRC, SAC, PCM helpers, and common fixed-point/DSP utilities.
- The work is not a one-off change. Improving unit coverage is an iterative, long-running task.
- Coverage gives the agent a measurable feedback signal.
- Test quality cannot be reduced to coverage numbers, so the workflow also needs coding guidelines, review, and repeated validation.

The workflow is: build the unit-test and coverage tooling, export per-file coverage into SQLite, let the agent pick low-coverage files, write tests, run verification, update state, commit changes, and periodically trigger review.

## Repository Layout

```text
fdk-aac/
|- libSYS/          Base types, platform adaptation, and system definitions
|- libFDK/          Bitstream, CRC, QMF, FFT, MDCT, fixed-point math, DSP helpers
|- libMpegTPDec/    ADIF, ADTS, LATM/LOAS, DRM transport parsing
|- libMpegTPEnc/    ADIF, ADTS, LATM transport packaging
|- libAACdec/       AAC decoder core
|- libAACenc/       AAC encoder core
|- libSBRdec/       SBR decoder
|- libSBRenc/       SBR encoder
|- libDRCdec/       Dynamic range control decoder
|- libPCMutils/     PCM helper utilities
|- libArithCoding/  Shared arithmetic coding implementation
|- libSACdec/       Spatial audio decoder
|- libSACenc/       Spatial audio encoder
|- tests/unit_tests/ GoogleTest unit tests
|- test/            Host regression scripts
|- fuzzer/          Android fuzz entry points
|- script/          Unit-test, coverage, and agent loop scripts
|- docs/            Architecture references, execution plans, and agent guidelines
`- CMakeLists.txt   Main host build entry
```

For more detail, see `ARCHITECTURE.md` and `docs/references/modules.md`.

## Requirements

- CMake and a working C/C++ compiler.
- Bash, Python 3, and sqlite3.
- Regular unit tests can run with Clang, AppleClang, or GCC.
- LLVM source-based coverage requires Clang or AppleClang, plus `llvm-cov` and `llvm-profdata`.
- GoogleTest is vendored under `3rdparty/googletest/`; no separate GoogleTest installation is needed.

## Quick Start

Build the library:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Build command-line tools and host-side test utilities:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_PROGRAMS=ON
cmake --build build -j
```

Run the GoogleTest unit tests:

```bash
./script/run-unit-tests.sh
```

`script/run-unit-tests.sh` defaults to:

- `BUILD_DIR=build/unit-tests`
- `CMAKE_BUILD_TYPE=Debug`
- `BUILD_SHARED_LIBS=ON`
- `BUILD_UNIT_TESTS=ON`
- `ENABLE_ADDRESS_SANITIZER=ON`

You can override these defaults with environment variables:

```bash
BUILD_DIR=build/unit-tests BUILD_JOBS=8 ./script/run-unit-tests.sh
```

## Coverage Workflow

Generate whole-repository unit-test coverage:

```bash
./script/llvm-cov-unit-tests.sh
```

The script builds the coverage-instrumented unit tests, runs them, and writes:

- `build/coverage/coverage-report.txt`
- `build/coverage/coverage-show.txt`
- `build/coverage/coverage.profdata`

Inspect coverage and uncovered branches for a single file:

```bash
./script/llvm-cov-file.sh libAACdec/src/FDK_delay.cpp
```

Export per-file coverage summaries into SQLite:

```bash
./script/llvm-cov-sqlite.sh
```

Default database path:

```text
build/coverage/coverage.sqlite3
```

Example query:

```bash
sqlite3 -header -column build/coverage/coverage.sqlite3 \
  "SELECT path, status, descroption,
          lines_percent, functions_percent, branches_percent, regions_percent
   FROM file_coverage
   ORDER BY branches_percent ASC
   LIMIT 20;"
```

## Agent Harness

This repository provides several Harness components for code agents:

- Fixed scripts: `script/run-unit-tests.sh`, `script/llvm-cov-unit-tests.sh`, `script/llvm-cov-file.sh`, and `script/llvm-cov-sqlite.sh` reduce build and coverage-analysis overhead.
- State tracking: `build/coverage/coverage.sqlite3` stores per-file coverage, status, and notes in the `file_coverage` table.
- Execution plan: `docs/exec-plans/active/add_unit_tests_v2.md` defines the main unit-test improvement loop.
- Unit-test guidelines: `docs/skills/unit-test-practices/SKILL.md` captures expectations for naming, structure, isolation, and maintainability.
- Review mechanism: `script/codex-review-post-commit.sh` periodically triggers review after commits.
- Long-running loop: `script/loop_codex_coverage.sh` repeatedly invokes the agent until all files are marked `done` or `skip`.

Prepare the coverage database once:

```bash
./script/llvm-cov-unit-tests.sh
./script/llvm-cov-sqlite.sh
```

Then run the coverage-improvement loop:

```bash
bash script/loop_codex_coverage.sh --max-iterations 20
```

`file_coverage.status` values:

- `done`: The file has reached the target, or is considered sufficient for the current phase.
- `skip`: The file is not worth further effort, or repeated attempts produced little improvement.
- `continue`: The file still has meaningful coverage-improvement opportunities.
- Empty: The file has not been processed yet.

## Unit-Test Conventions

- Unit tests live under `tests/unit_tests/`.
- Prefer one test file per source file, named `test_xxx.cpp`.
- Tests use the vendored GoogleTest target defined in `tests/unit_tests/CMakeLists.txt`.
- Branch coverage is the primary metric; line coverage is secondary.
- Tests should describe behavior, not merely execute lines.
- Do not make broad codec logic changes just to improve coverage. Any source change should be small, explainable, and verified.

## Reading Guide for Agents

If you are a code agent, read these files first:

1. `HARNESS_PROFILE.md`
2. `docs/references/llm-coding-guidelines.md`
3. `ARCHITECTURE.md`
4. `docs/references/build-and-test.md`
5. `docs/skills/unit-test-practices/SKILL.md`
6. `docs/exec-plans/active/add_unit_tests_v2.md`

These files provide the project facts, coding boundaries, architecture map, build and test entry points, unit-test quality bar, and long-running execution workflow.

## License

The original FDK AAC license is in `NOTICE`. The library includes AAC codec patent notices. Read the copyright and patent terms in `NOTICE` before using, distributing, or integrating this library into a product.

## References

- [mstorsjo/fdk-aac](https://github.com/mstorsjo/fdk-aac)
- [Anthropic: Harness design for long-running application development](https://www.anthropic.com/engineering/harness-design-long-running-apps)
- [OpenAI: Harness engineering](https://openai.com/index/harness-engineering/)
