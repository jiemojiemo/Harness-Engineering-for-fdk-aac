# Unit Test Design

## Goal

为 `fdk-aac` 增加一个轻量、可持续扩展的主机侧单元测试入口，用于承载后续模块级测试。

## Current Shape

- 测试框架：GoogleTest。
- 第三方位置：`3rdparty/googletest/`。
- 测试目录：`tests/unit_tests/`。
- CMake 开关：`BUILD_UNIT_TESTS`，默认关闭。
- 执行脚本：`script/run-unit-tests.sh`。

## Design Choices

- 单测放在 `tests/unit_tests/`，和 Android benchmark 的 `tests/Aac*Benchmark/` 保持区分。
- GoogleTest 作为 vendored dependency，减少本地环境差异。
- 单测默认不参与普通构建，避免影响库消费者的默认构建路径。
- 测试目标链接 `fdk-aac`，优先测试公开 API 和稳定边界。
- 脚本统一封装 CMake configure/build 和 `ctest`，避免覆盖率脚本重复维护同一段流程。

## Boundaries

- 不在单测里引入大型音频资源。
- 不把 benchmark 当作单测。
- 不为了测试方便暴露内部实现，除非先明确设计收益。
- 不做回归测试，只做快测试
