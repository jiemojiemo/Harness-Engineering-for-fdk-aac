# HARNESS_PROFILE

## Project Identity

`fdk-aac` 是 Fraunhofer FDK AAC 的 C/C++ 编解码库，当前仓库以库构建、主机回归测试、Android benchmark/fuzz 为主要工程入口。

## Repo Map

- `CMakeLists.txt`: 主机构建入口。
- `libAACdec/`, `libAACenc/`: AAC 解码/编码核心。
- `libFDK/`, `libSYS/`: 底层工具、平台类型和公共基础能力。
- `libMpegTPDec/`, `libMpegTPEnc/`: 传输层解析和封装。
- `tests/unit_tests/`: GoogleTest 单元测试入口。
- `test/`: 现有主机回归脚本。
- `script/`: 本地工程辅助脚本，包括单测和覆盖率脚本。
- `3rdparty/googletest/`: vendored GoogleTest。

## Main Workflows

- 普通构建：
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

- 单测：
```bash
./script/run-unit-tests.sh
```

- 覆盖率：
```bash
./script/llvm-cov-unit-tests.sh
./script/llvm-cov-file.sh libAACdec/src/FDK_delay.cpp
```
