# Harness Engineering for fdk-aac

这个仓库基于 Fraunhofer FDK AAC，目标不是重新实现 AAC 编解码库，而是围绕一个真实、复杂、长期任务搭建 Harness：让 code agent 可以持续地为 `fdk-aac` 添加高质量单元测试，并用覆盖率、状态记录、执行计划和 review 机制约束执行过程。

`fdk-aac` 本身提供 AAC 音频编码和解码能力。这个仓库在原有 C/C++ 和 CMake 工程之上，增加了 GoogleTest 单测入口、LLVM coverage 脚本、SQLite 覆盖率状态库、agent 执行计划和 post-commit review hook，用来探索 Harness Engineering 在真实代码库里的落地方式。

## 项目背景

Harness Engineering 的核心思想是：在 LLM 之外，为 agent 提供能驱动、约束、观测和验证任务执行的工程环境。

对这个项目来说，任务是为 `fdk-aac` 这类底层编解码库持续补充单元测试。这个任务天然适合作为 Harness Engineering 实战样例，因为它具备几个特点：

- 代码规模较大，涉及编码、解码、传输层、SBR、DRC、SAC、PCM 工具等多个模块。
- 原项目缺少系统化单元测试，补测试是一个长任务，而不是一次性改动。
- 覆盖率可以作为可观测、可量化的反馈信号。
- 单测质量不能只看覆盖率，还需要编码准则、review 和持续验证来约束。

本仓库围绕这个目标沉淀了一套工作流：先构建单测和覆盖率工具，再把每个源文件的覆盖率状态写入 SQLite，agent 每轮选择低覆盖文件、补测试、运行验证、更新状态、提交代码，并按固定节奏触发 review。

## 仓库结构

```text
fdk-aac/
|- libSYS/          基础类型、平台适配和公共系统定义
|- libFDK/          位流、CRC、QMF、FFT、MDCT、定点数学等底层能力
|- libMpegTPDec/    ADIF、ADTS、LATM/LOAS、DRM 等传输层解析
|- libMpegTPEnc/    ADIF、ADTS、LATM 等传输层封装
|- libAACdec/       AAC 解码核心
|- libAACenc/       AAC 编码核心
|- libSBRdec/       SBR 解码
|- libSBRenc/       SBR 编码
|- libDRCdec/       动态范围控制解码
|- libPCMutils/     PCM 辅助处理
|- libArithCoding/  算术编码公共实现
|- libSACdec/       空间音频解码
|- libSACenc/       空间音频编码
|- tests/unit_tests/ GoogleTest 单元测试
|- test/            主机侧回归脚本
|- fuzzer/          Android fuzz 入口
|- script/          单测、覆盖率和 agent 循环脚本
|- docs/            架构参考、执行计划和 agent 协作约束
`- CMakeLists.txt   主机构建入口
```

更完整的模块说明见 `ARCHITECTURE.md` 和 `docs/references/modules.md`。

## 环境要求

- CMake 和可用的 C/C++ 编译器。
- Bash、Python 3、sqlite3。
- 运行普通单测可使用 Clang、AppleClang 或 GCC。
- 生成 LLVM source-based coverage 需要 Clang 或 AppleClang，并需要 `llvm-cov`、`llvm-profdata`。
- GoogleTest 已 vendored 在 `3rdparty/googletest/`，无需单独安装。

## 快速开始

普通构建：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

如需构建命令行工具和主机侧测试程序：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_PROGRAMS=ON
cmake --build build -j
```

运行 GoogleTest 单测：

```bash
./script/run-unit-tests.sh
```

`script/run-unit-tests.sh` 默认使用：

- `BUILD_DIR=build/unit-tests`
- `CMAKE_BUILD_TYPE=Debug`
- `BUILD_SHARED_LIBS=ON`
- `BUILD_UNIT_TESTS=ON`
- `ENABLE_ADDRESS_SANITIZER=ON`

可以通过环境变量覆盖这些默认值，例如：

```bash
BUILD_DIR=build/unit-tests BUILD_JOBS=8 ./script/run-unit-tests.sh
```

## 覆盖率工作流

生成整仓单测覆盖率：

```bash
./script/llvm-cov-unit-tests.sh
```

该脚本会构建 coverage 版本的单测，运行测试，并生成：

- `build/coverage/coverage-report.txt`
- `build/coverage/coverage-show.txt`
- `build/coverage/coverage.profdata`

查看单个文件的覆盖率和未覆盖分支：

```bash
./script/llvm-cov-file.sh libAACdec/src/FDK_delay.cpp
```

将每个源文件的覆盖率摘要写入 SQLite：

```bash
./script/llvm-cov-sqlite.sh
```

默认数据库位置：

```text
build/coverage/coverage.sqlite3
```

常用查询示例：

```bash
sqlite3 -header -column build/coverage/coverage.sqlite3 \
  "SELECT path, status, descroption,
          lines_percent, functions_percent, branches_percent, regions_percent
   FROM file_coverage
   ORDER BY branches_percent ASC
   LIMIT 20;"
```

## Agent Harness

这个仓库给 agent 准备了几类 Harness 能力：

- 固定脚本：用 `script/run-unit-tests.sh`、`script/llvm-cov-unit-tests.sh`、`script/llvm-cov-file.sh`、`script/llvm-cov-sqlite.sh` 降低构建和覆盖率分析成本。
- 状态记录：用 `build/coverage/coverage.sqlite3` 的 `file_coverage` 表记录每个文件的覆盖率、状态和说明。
- 执行计划：用 `docs/exec-plans/active/add_unit_tests_v2.md` 固化补单测主循环。
- 单测准则：用 `docs/skills/unit-test-practices/SKILL.md` 约束测试命名、结构、隔离性和可维护性。
- Review 机制：用 `script/codex-review-post-commit.sh` 在提交后按固定节奏触发 review。
- 长循环入口：用 `script/loop_codex_coverage.sh` 反复唤起 agent，直到所有文件状态进入 `done` 或 `skip`。

手动准备一次覆盖率数据库：

```bash
./script/llvm-cov-unit-tests.sh
./script/llvm-cov-sqlite.sh
```

之后可以启动 agent 覆盖率提升循环：

```bash
bash script/loop_codex_coverage.sh --max-iterations 20
```

`file_coverage.status` 的含义：

- `done`: 文件已达到目标或当前阶段认为足够。
- `skip`: 文件不适合继续投入，或连续提升很低。
- `continue`: 文件仍有可提升空间。
- 空值: 尚未处理。

## 添加单测的约定

- 单测放在 `tests/unit_tests/`。
- 每个源文件优先对应一个测试文件，命名为 `test_xxx.cpp`。
- 测试框架使用 vendored GoogleTest，入口见 `tests/unit_tests/CMakeLists.txt`。
- 覆盖率优先看 branch coverage，line coverage 作为辅助指标。
- 单测应描述行为，而不是只为执行到某行代码。
- 不为了覆盖率大范围改动编解码逻辑；如需调整源码，应保持小范围、可解释、可验证。

## 给 Agent 的阅读入口

如果你是 code agent，建议先按顺序阅读：

1. `HARNESS_PROFILE.md`
2. `docs/references/llm-coding-guidelines.md`
3. `ARCHITECTURE.md`
4. `docs/references/build-and-test.md`
5. `docs/skills/unit-test-practices/SKILL.md`
6. `docs/exec-plans/active/add_unit_tests_v2.md`

这些文件分别提供项目事实、编码边界、架构地图、构建测试入口、单测质量标准和长任务执行流程。

## 许可证

FDK AAC 的原始许可见 `NOTICE`。该库涉及 AAC 编解码相关专利声明，使用、分发或集成到产品前请阅读 `NOTICE` 中的版权和专利条款。

## 参考

- [mstorsjo/fdk-aac](https://github.com/mstorsjo/fdk-aac)
- [Anthropic: Harness design for long-running application development](https://www.anthropic.com/engineering/harness-design-long-running-apps)
- [OpenAI: Harness engineering](https://openai.com/index/harness-engineering/)
