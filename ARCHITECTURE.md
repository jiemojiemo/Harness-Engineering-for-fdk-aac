# Architecture

## 仓库主干

```text
fdk-aac/
|- libSYS/         基础类型、平台与公共系统头
|- libFDK/         公共底层算法与定点/DSP 工具
|- libMpegTPDec/   传输层解析
|- libMpegTPEnc/   传输层封装
|- libAACdec/      AAC 解码核心
|- libAACenc/      AAC 编码核心
|- libSBRdec/      SBR 解码
|- libSBRenc/      SBR 编码
|- libDRCdec/      DRC 解码
|- libPCMutils/    PCM 辅助处理
|- libArithCoding/ 算术编码公共能力
|- libSACdec/      SAC 解码
|- libSACenc/      SAC 编码
|- test/           主机侧回归脚本与基准输出
|- tests/          Android benchmark
|- fuzzer/         Android fuzz 入口
|- win32/          Windows 兼容辅助文件
`- CMakeLists.txt  主构建入口
```

## 依赖关系

```text
libSYS -> libFDK -> 传输层/编解码模块 -> fdk-aac
```

- `libSYS` 和 `libFDK` 是底层基础层。
- `libMpegTP*` 负责比特流传输封装/解封装。
- `libAAC*`、`libSBR*`、`libDRCdec`、`libSAC*` 组成主要编解码能力。
- 根目标 `fdk-aac` 将上述模块编译为一个统一库，对外暴露公共头文件。

## 对外接口

- 编码入口：`libAACenc/include/aacenc_lib.h`
- 解码入口：`libAACdec/include/aacdecoder_lib.h`
- 公共基础头：`libSYS/include/FDK_audio.h`

## 测试入口

- 主机侧回归：`test/run-test.sh`
- 命令行验证程序：`test-encode-decode`、`aac-enc`（需 `BUILD_PROGRAMS=ON`）
- Android 性能测试：`tests/AacDecBenchmark/`、`tests/AacEncBenchmark/`
- Fuzz：`fuzzer/`

## 参考文档

- `docs/references/index.md`
- `docs/references/modules.md`
- `docs/references/build-and-test.md`
