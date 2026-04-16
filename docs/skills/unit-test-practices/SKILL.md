---
name: unit-test-practices
description: TDD（测试驱动开发）方法论指导，涵盖如何写出高质量单元测试、如何在 TDD 流程下设计可测试性强的 API。当用户提到"怎么写好单测"、"单测怎么组织"、"TDD 怎么用"、"这个接口怎么测"、"可测试性"、"依赖注入"、"Mock"、"测试设计"、"单测难写"、"用 TDD 开发"、"补充单测"、"添加单测"、"补单测"、"写测试"、"测试覆盖率"等话题时，主动使用此 skill，即使用户没有明确说"TDD"也应触发。
---

# TDD 方法论：写好单测 & 设计可测试 API

本 skill 总结了两件互相促进的事：**如何写出好的单测**，以及**如何设计出便于测试的 API**。两者不是独立的——TDD 最核心的价值之一，就是写测试的过程本身会倒逼出更好的设计。

---

## 一、写好单测的方法论

### 1. 结构：AAA / Given-When-Then

每个测试只做三件事，保持这个结构是强制的：

```
Arrange（Given）  → 准备上下文、输入数据
Act    （When）   → 触发被测行为
Assert （Then）   → 验证结果
```

这个结构让测试可以"盲读"——不需要理解实现，只看测试本身就知道系统在做什么。测试结构混乱（Arrange 和 Assert 交织）通常意味着测试在同时验证多个行为，应该拆分。

**Bad case**：结构混乱，Arrange/Act/Assert 掺杂在一起，读者需要仔细分辨每行在做什么：

```cpp
TEST(PlayerTest, Play) {
    player.setVolume(80);
    ASSERT_FALSE(player.isPlaying());   // Assert 提前出现
    player.load("song.mp3");
    player.play();
    ASSERT_TRUE(player.isPlaying());
    player.setVolume(50);               // 又在做 Arrange？
    ASSERT_EQ(player.volume(), 50);     // 夹杂了另一个行为的断言
}
```

**Good case**：结构清晰，三个阶段一目了然，每个测试只验证一件事：

```cpp
TEST(PlayerTest, IsPlayingAfterPlay) {
    // Given
    player.load("song.mp3");

    // When
    player.play();

    // Then
    ASSERT_TRUE(player.isPlaying());
}

TEST(PlayerTest, VolumeChangesAfterSetVolume) {
    // Given / When
    player.setVolume(50);

    // Then
    ASSERT_EQ(player.volume(), 50);
}
```

### 2. 命名：测试名 = 一句话的行为规格

测试名不是方法名的重复，而是一个完整的行为描述。

| 坏命名 | 好命名 |
|--------|--------|
| `testAdd` | `ContainerIsNoLongerEmptyAfterElementAdded` |
| `testConvert` | `ConvertTwoBytesToNormalizedFloat_Returns1Over32768` |

命名公式：**[被测对象] + [触发条件/上下文] + [预期结果]**

一组测试的命名集合，就是系统行为的"活文档"。这是单测最被低估的价值——当测试命名写得好，读测试列表就能理解整个模块的行为边界。

### 3. 不写注释（除非用户要求）

单测代码默认不加注释。

原因很简单：**测试名本身就是注释**。一个命名准确的测试，已经完整描述了"在什么条件下，做什么事，期望什么结果"。再加注释只是重复，是噪音。

如果你发现某个测试不加注释就看不懂，这是一个强烈信号：**被测 API 太复杂了**。测试复杂是因为 API 复杂——功能太多、职责不清、参数语义模糊。正确的做法是拆分 API，而不是用注释掩盖复杂度。

> 如果一个测试必须靠注释才能读懂，说明是时候重构 API 了，而不是写更多注释。

**注意**：上面 Good case 示例中的 `// Given` `// When` `// Then` 注释只用于教学说明 AAA 结构，实际代码中不需要写这些标记。

### 4. 一个测试，一个行为

每个测试只验证一个行为。多个断言不是问题，但它们必须服务于同一个语义（同一件事的多个侧面），而不是顺手把另一个行为也塞进来。

违反这一点的代价是：测试失败时，你不知道到底是哪个行为坏了。另外，一个测试包含多个行为，测试名就无法准确描述，文档价值也就丧失了。

**典型反例**：`add(x)` 这个接口实际上会触发多个独立行为，把它们全塞进一个测试：

```cpp
// Bad：一个测试验证多个行为，失败时不知道哪个行为有问题
TEST(ListTest, Add) {
    List list;
    list.add(42);
    ASSERT_FALSE(list.isEmpty());   // 行为一：不再为空
    ASSERT_EQ(list.count(), 1);     // 行为二：数量增加
    ASSERT_EQ(list.get(0), 42);     // 行为三：元素值正确
}
```

**正确做法**：每个行为单独一个测试，命名精确描述该行为：

```cpp
// Good：三个独立行为，三个独立测试

TEST(ListTest, IsNotEmptyAfterElementAdded) {
    List list;
    list.add(42);
    ASSERT_FALSE(list.isEmpty());
}

TEST(ListTest, CountIncreasesAfterElementAdded) {
    List list;
    list.add(42);
    ASSERT_EQ(list.count(), 1);
}

TEST(ListTest, AddedElementIsAccessibleByIndex) {
    List list;
    list.add(42);
    ASSERT_EQ(list.get(0), 42);
}
```

这样做的好处不只是测试失败时能精确定位：**测试名列表本身就是 `List.add()` 行为的完整文档**，任何人读这三个名字就知道 `add` 会做哪三件事。

### 5. FIRST 原则（测试健康度检查）

| 原则 | 含义 | 常见违反场景 |
|------|------|-------------|
| **Fast** | 毫秒级完成 | 访问数据库、文件、网络、UI |
| **Isolated** | 测试间无共享状态 | 使用全局变量、单例、静态状态 |
| **Repeatable** | 任意时间、任意机器结果相同 | 依赖系统时间、随机数、外部服务 |
| **Self-verifying** | 自动断言，不靠人眼 | 用 log/print 代替断言 |
| **Timely** | 先写测试 | 功能写完再补测试 |

**Fast + Isolated** 是最容易被破坏的。一旦单测依赖外部系统，它就升级成了集成测试，运行变慢，没人频繁跑，TDD 的快速反馈循环就断了。

### 6. 不测私有方法，拆类代替

私有方法无法直接测试，但如果你发现强烈想测某个私有方法，这通常是个信号：**这个类的职责太重了**。

正确解法是把内聚的私有逻辑提取成独立的类（公有接口），然后单独测这个新类。这既解决了测试问题，也改善了设计。

```cpp
// 重构前：复杂类，私有逻辑无法测试
class AudioProcessor {
    void processInternal();  // 私有，难测
};

// 重构后：拆出独立类，可以单独测
class SampleNormalizer {
public:
    float normalize(float sample, float maxVal);  // 可直接测
};
```

### 7. 用 fixture/setUp 消除测试间的重复

多个测试共享相同的初始化逻辑时，提取到 fixture（测试类的共享初始化）中。好处有两个：
- 每个测试只保留与它真正相关的代码，读起来更聚焦
- 将来初始化逻辑变化，只需改一处

### 8. TDD 是"够用心态"，而非穷举

TDD 中的测试主要用来**描述并驱动行为的实现**，不是用来穷举所有边界情况的。写下一个测试，是为了驱动你去实现下一个行为。

边界覆盖和压力测试是测试工程师的工作（回归测试、集成测试）。TDD 产出的测试是行为规格书，不是 fuzzing。

---

## 二、TDD 开发周期：红-绿-重构

```
红  →  写一个会失败的测试（描述新行为）
绿  →  用最快最直接的方式让它通过（不要想设计）
重构 →  在不改变行为的前提下，清理代码
```

几个重要约束：

- **绿阶段**：先让测试通过，哪怕硬编码返回值。不要在此阶段想"架构是否优雅"
- **重构阶段**：只整理，不加新功能。每次重构完都要重跑所有测试确认没有破坏行为
- **周期尽量小**：周期越短，反馈越快，出错越容易定位

---

## 三、设计可测试性强的 API

"难以测试"往往不是测试本身的问题，而是 API 设计的问题。下面是核心设计原则。

### 原则 1：依赖注入，而非内部构造

**不好的设计**——依赖在内部被硬编码创建，测试时无法替换：

```cpp
class AudioProcessor {
    FileReader reader;      // 内部构造，无法换成 Mock
    Logger logger;          // 同上
public:
    void process(const std::string& path);
};
```

**可测试的设计**——依赖从外部注入，测试时可以传入 Fake/Mock：

```cpp
class AudioProcessor {
    IFileReader& reader;
    ILogger& logger;
public:
    AudioProcessor(IFileReader& reader, ILogger& logger)
        : reader(reader), logger(logger) {}
    void process(const std::string& path);
};
```

测试时只需注入一个假的 `IFileReader`，完全不需要真实文件或 I/O。

**核心原则**：不要在类内部 `new` 依赖，让依赖从外部传入（构造函数、方法参数、setter 均可）。

### 原则 2：纯函数处理核心逻辑，副作用推到边界

纯函数（相同输入必然相同输出、无副作用）是最容易测试的单元。

**做法**：把核心计算逻辑写成纯函数，把副作用（文件 IO、网络、UI 更新、状态修改）推到外层边界，两者之间只用数据传递。

```cpp
// 核心逻辑：纯函数，极易测试
std::vector<float> convertBytesToSamples(const std::vector<uint8_t>& bytes);
float normalizeAudio(float sample, float maxVal);

// 副作用层：只做 IO，不做计算
void writeToFile(const std::vector<float>& samples, const std::string& path);
```

测试时只需覆盖纯函数部分，副作用层留给集成测试或手动验证即可。

```
输入数据
   ↓
[纯函数：计算]   ← 单元测试覆盖这里
   ↓
输出数据
   ↓
[副作用层：IO]   ← 集成测试或不测
```

### 原则 3：输入输出显式，消灭隐式依赖

隐式全局状态（单例、全局变量、系统时钟、随机数）让测试无法控制输入，结果不可预测。

```cpp
// 不好：隐式依赖
void process() {
    auto config = GlobalConfig::getInstance();   // 隐式
    auto now = std::time(nullptr);               // 隐式
}

// 可测试：依赖显式传入
void process(const Config& config, TimeProvider& clock);
```

把所有"隐式输入"变成"显式参数"，测试就可以完全控制行为。

### 原则 4：接口细粒度，职责单一

接口越胖，需要 Mock 的方法越多，测试越脆弱。按职责把大接口拆成小接口。

```cpp
// 胖接口：Mock 时要实现所有方法，大量无关逻辑
class IAudioService {
    virtual void load() = 0;
    virtual void process() = 0;
    virtual void save() = 0;
    virtual void reportMetrics() = 0;
};

// 拆分后：各自独立可测
class IAudioLoader    { virtual void load() = 0; };
class IAudioProcessor { virtual void process() = 0; };
class IAudioSaver     { virtual void save() = 0; };
```

### 原则 5：避免单例和静态状态

单例是全局状态的语法糖。测试 A 修改了单例状态，测试 B 的结果就不可预测，违反 Isolated 原则。

解法：不用单例，用依赖注入。如果历史原因必须保留单例，为测试提供 reset 接口（这是妥协）。

---

## 四、"测试难写"是设计的晴雨表

这是 TDD 最核心的洞察之一：

> **如果一个 API 的测试很难写，那它通常就是真的难用。**

写测试时，你是 API 的第一个用户。如果：
- Arrange 阶段需要大量复杂的前置准备 → 接口依赖太多，职责可能太重
- 必须 Mock 很多东西才能跑起来 → 依赖没有被很好地隔离
- 测试名很难起，说不清楚在测什么 → 行为边界模糊，接口语义不清晰

这些感受都是信号，说明需要重新审视设计，而不是硬着头皮把测试写出来。

---

## 五、什么情况不适合 TDD

以下场景单元测试难以发挥作用，应换用其他手段：

| 场景 | 原因 | 替代方案 |
|------|------|----------|
| 复杂算法（FFT、机器学习等） | 结果难以验证，或依赖数据而非逻辑 | 集成测试、回归对比测试 |
| 物理边界（音频听感、UI 渲染） | 结果需要人感知，无法自动断言 | 手动验证、截图对比 |
| 与外部系统深度耦合的代码 | 环境难以构建，测试不稳定 | 集成测试，或先重构隔离边界 |
| 数据驱动行为（数据变则结果变） | 没有稳定的"正确答案" | 回归对比、snapshot 测试 |

---

## 速查卡

```
好的单测                        好的可测试 API
──────────────────────────      ────────────────────────────
命名描述行为，不重复方法名        依赖注入，不在内部 new 依赖
AAA 结构清晰                    核心逻辑是纯函数，副作用在边界
一个测试一个行为                 接口细粒度，职责单一
不写注释（测试名即文档）          输入输出显式，无隐式全局依赖
FIRST：Fast + Isolated 优先     避免单例和静态状态
fixture 消除重复初始化           先问"为什么难测"，再改设计
测试难写 = 设计需要审查
```
