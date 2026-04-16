# RELIABILITY

## Purpose

记录 `fdk-aac` 的可靠性风险、验证入口和测试缺口。这里关注事实和风险，不做主观评分。

## Reliability Priorities

- 编码/解码结果正确。
- 公开 API 行为稳定。
- 位流解析对异常输入保持健壮。
- 跨平台构建不被破坏。
- 第三方依赖变更可控。

## High Risk Areas

- `libAACdec/`: 解码状态机、错误输入、损坏 bitstream。
- `libAACenc/`: 参数配置、码率/采样率/声道模式组合。
- `libMpegTPDec/`, `libMpegTPEnc/`: ADTS、ADIF、LATM/LOAS 传输封装。
- `libFDK/`: 定点数学、FFT、MDCT、QMF 等底层 DSP。
- 公共头文件：`aacdecoder_lib.h`、`aacenc_lib.h`、`FDK_audio.h`。

## Current Verification

- 普通构建：
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

- 单测：
```bash
cmake -S . -B build/unit-tests -DBUILD_UNIT_TESTS=ON
cmake --build build/unit-tests -j
ctest --test-dir build/unit-tests --output-on-failure
```

- 回归测试：
```bash
test/run-test.sh
```

- 覆盖率：
```bash
script/llvm-cov-unit-tests.sh
script/llvm-cov-file.sh libAACdec/src/FDK_delay.cpp
```

## Known Gaps

- 真实单测覆盖还很少。
- 覆盖率偏低。
- 新增 GoogleTest 单测尚未接入 CI。
- 覆盖率报告尚未接入 CI。
- Android benchmark/fuzz 与主机侧单测不是同一套验证入口。

## Change Guidelines

- 改公开 API：必须说明兼容性影响。
- 改 bitstream/transport：优先补异常输入测试。
- 改编码参数逻辑：补参数组合测试。
- 改底层 DSP/定点数学：需要更强的回归验证，不只看编译通过。
- 改构建系统：至少验证默认构建和相关开关构建。

## Next Improvements

- 给 `libAACdec` 增加错误输入单测。
- 给 `libAACenc` 增加参数校验单测。
- 把 `BUILD_UNIT_TESTS=ON` 接入 CI。
- 选几个核心文件建立覆盖率基线。
