# AGENTS.md

## 适用范围
- 本文件适用于仓库根目录及其全部子目录。

## 基本要求
- 修改保持最小化，不顺手做无关重构。
- 不要回退或覆盖用户已有改动。

## 仓库概览
- 这是 `fdk-aac` 的 C/C++ 音频编解码库。
- 核心模块位于 `libAACdec/`、`libAACenc/`、`libFDK/`、`libSBRdec/`、`libSBRenc/` 等目录。
- 根目录 `CMakeLists.txt` 是常用构建入口；仓库也包含 Android/Autotools 相关文件。
- `fuzzer/` 和 `tests/` 下主要是 Android 侧 fuzz/benchmark 说明，不是常规主机单元测试入口。

## 构建
- 推荐使用 CMake out-of-tree 构建：
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```
- 如需构建附加程序，打开 `BUILD_PROGRAMS`：
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_PROGRAMS=ON
cmake --build build -j
```

## 验证
- 涉及库代码修改时，至少保证默认 CMake 配置能通过编译。
- 涉及命令行程序或编码流程修改时，优先验证 `BUILD_PROGRAMS=ON` 下的 `test-encode-decode` 或 `aac-enc` 可编译。
- 若无法完成运行时验证，明确说明阻塞点。

## 修改约定
- 优先沿用现有代码风格、命名和宏约定。
- 这是偏底层库代码，避免引入不必要抽象或额外依赖。
- 涉及接口、位流、定点运算或平台兼容性时，先确认影响面，再改实现。
