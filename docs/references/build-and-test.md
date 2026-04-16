# Build And Test

## 构建入口

- `CMakeLists.txt`: 主机构建入口。
- `configure.ac` + `Makefile.am`: Autotools 构建入口。
- `Android.bp`: Android 构建入口。

## 常用主机构建

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

如需命令行程序与主机侧测试工具：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_PROGRAMS=ON
cmake --build build -j
```

## 测试形态

- `test/run-test.sh`: 当前主机侧回归脚本。
- `tests/unit_tests/`: 主机侧 GoogleTest 单测入口。
- `tests/Aac*Benchmark/`: Android benchmark。
- `fuzzer/`: Android fuzz 入口。
- `.github/workflows/ci.yml`: CI 构建与回归执行入口。

## 单测

```bash
./script/run-unit-tests.sh
```

如需自定义构建目录：

```bash
BUILD_DIR=build/unit-tests ./script/run-unit-tests.sh
```
