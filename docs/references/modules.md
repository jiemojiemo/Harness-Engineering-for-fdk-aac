# Modules

## 基础层

- `libSYS/`: 基础类型、平台适配、公共系统定义。
- `libFDK/`: 位流、CRC、QMF、FFT、MDCT、定点数学等通用底层能力。

## 传输层

- `libMpegTPDec/`: ADIF、ADTS、LATM/LOAS、DRM 等输入传输解析。
- `libMpegTPEnc/`: ADIF、ADTS、LATM 等输出传输封装。

## 编解码核心

- `libAACdec/`: AAC 解码主流程与相关工具。
- `libAACenc/`: AAC 编码主流程、心理声学、量化、码率控制。
- `libSBRdec/`: SBR 解码。
- `libSBRenc/`: SBR 编码。
- `libDRCdec/`: 动态范围控制解码处理。
- `libPCMutils/`: PCM 辅助处理。
- `libArithCoding/`: 算术编码相关公共实现。
- `libSACdec/`: 空间音频解码。
- `libSACenc/`: 空间音频编码。

## 对外头文件

- `libAACdec/include/aacdecoder_lib.h`: 解码公共 API。
- `libAACenc/include/aacenc_lib.h`: 编码公共 API。
- `libSYS/include/FDK_audio.h`: 公共音频基础定义。

## 阅读顺序

1. `libSYS/`
2. `libFDK/`
3. `libMpegTPDec/` / `libMpegTPEnc/`
4. `libAACdec/` 或 `libAACenc/`
5. 按需再看 `libSBR*`、`libDRCdec/`、`libSAC*`
