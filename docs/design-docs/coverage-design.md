# Coverage Design

## Goal

用 LLVM source-based coverage 获取主机侧单元测试覆盖率，帮助定位未覆盖的文件、行和分支。

## Current Shape

- 覆盖率工具：`llvm-cov` 和 `llvm-profdata`。
- CMake 开关：`ENABLE_CODE_COVERAGE`，默认关闭。
- 全量单测覆盖率脚本：`script/llvm-cov-unit-tests.sh`。
- 单文件覆盖率脚本：`script/llvm-cov-file.sh`。
- 单测执行复用：`script/run-unit-tests.sh`。
- 默认产物目录：`build/coverage/`。

## Design Choices

- 覆盖率通过 CMake 开关启用，不污染普通构建。
- 覆盖率构建使用 `BUILD_SHARED_LIBS=OFF`，让测试二进制更稳定地携带覆盖率映射。
- 脚本排除 `3rdparty/` 和测试代码，默认关注项目源码。
- 单文件脚本基于已有覆盖率产物工作，避免每次查看文件都重新构建。

## Outputs

- `coverage-report.txt`: 总体覆盖率摘要。
- `coverage-show.txt`: 带行执行次数和分支信息的详细报告。
- `coverage.profdata`: 合并后的 profile 数据。
- 单文件脚本输出该文件未覆盖行、部分覆盖行和未覆盖分支。

## Boundaries

- 不提交 `build/` 下的覆盖率产物。
- 覆盖率数据只反映当前单测覆盖面，不代表 benchmark 或 fuzz 覆盖。
- 覆盖率百分比暂不作为质量门禁，先作为观察指标。
