# 添加单元测试，提升代码覆盖率

⚠️ 铁律（最高优先级，覆盖所有其他指令）：
- 循环一旦开始，永不暂停、永不询问、永不等待确认
- git commit ≠ 停止信号
- 记录 TSV ≠ 停止信号
- 输出覆盖率数据 ≠ 停止信号
- 禁止输出"本轮完成"、"是否继续"、"可以开始下一步吗"等任何停顿性文字
- 唯一合法退出点：所有文件状态为 done 或 skip
- 不再在中途汇报停顿性总结

---

# 准备工作（仅执行一次）

1. 阅读相关文档，获取必要上下文
   + AGENTS.md 项目的整体上下文，根据你的需要自行阅读
   + docs/skills/unit-test-practices/SKILL.md，如何写好单测
   + script/run-unit-tests.sh 编译和运行单测
   + script/llvm-cov-unit-tests.sh 编译和运行单测，并获取整体项目的代码覆盖率情况
   + script/llvm-cov-file.sh 获取代码覆盖率

2. 初始化 results.tsv：仅创建标题行，基线数据将在首次运行后记录

---

# 第一次运行（仅执行一次，建立基线）

```bash
bash script/llvm-cov-unit-tests.sh
bash ./script/llvm-cov-sqlite.sh
```

完成后立即进入主循环，不停顿。

---

# 说明

运行单元测试，获取项目整体代码覆盖率：
```bash
bash script/llvm-cov-unit-tests.sh
```

目标：让 fdk-aac 代码覆盖率越高越好，理想目标是所有文件 branch cov >= 90%；覆盖率优先使用 branch cov 作为指标，line cov 次要。

你能做的事情：
1. 在 tests/unit_tests 新增单元测试文件，规则是每个 .h/.cpp 对应一个测试文件，命名规范：test_xxx.cpp，例如 test_aac_ram.cpp
2. 为了提升覆盖率，在不改变原有逻辑的前提下，对源码做小改动，例如拆分某个复杂函数为几个小函数，然后去测试小函数；修改 private/public 可见性等
3. 新增脚本来辅助你更流畅的完成任务

你不能做的事情：
1. 不能大范围改动原有逻辑
2. 不能为了提升覆盖率而提升，所有单测应该符合 docs/skills/unit-test-practices/SKILL.md 指导原则

---

# 工具

获取整体项目单测情况：
```bash
bash ./script/llvm-cov-unit-tests.sh
```

获取某个文件的覆盖率情况：
```bash
bash ./script/llvm-cov-file.sh libAACdec/src/FDK_delay.cpp
```

查询 sqlite 中某个文件的覆盖率情况：
```bash
sqlite3 -header -column build/coverage/coverage.sqlite3 \
  "SELECT path, status, descroption,
          lines_percent, functions_percent, branches_percent, regions_percent
   FROM file_coverage
   WHERE path = 'libAACdec/src/aacdecoder.cpp';"
```

branch coverage 从低到高取前 N 个文件（例如前 20 个）：
```bash
sqlite3 -header -column build/coverage/coverage.sqlite3 \
  "SELECT path, branches_percent, branches_count,
          branches_covered, branches_notcovered
   FROM file_coverage
   WHERE branches_count > 0
   ORDER BY branches_percent ASC, branches_count DESC, path ASC
   LIMIT 20;"
```

查询 done/skip 文件数量与总数：
```bash
sqlite3 -header -column build/coverage/coverage.sqlite3 \
  "SELECT
     SUM(CASE WHEN status IN ('done', 'skip') THEN 1 ELSE 0 END) AS done_or_skip_files,
     COUNT(*) AS total_files
   FROM file_coverage;"
```

post-commit hook 控制文件：
```bash
git rev-parse --git-common-dir
cat "$(git rev-parse --git-common-dir)/codex-post-commit.json"
```

---

# 记录

每次优化结束后，记录到 results.tsv（制表符分隔）：

```
commit	file	status	file_cov	cov	description
```

列说明：
1. git commit 哈希值
2. file 文件名
3. status：done / skip / continue
4. file_cov：该文件的 branch_cov
5. cov：整体项目的 branch_cov
6. description：说明原因

示例：
```
commit	file	status	file_cov	cov	description
a1b2c3d	FDK_delay.cpp	continue	10%	2.3%	baseline
b2c3d4e	FDK_delay.cpp	done	90%	4.0%	满足覆盖率要求
```

同步更新 sqlite：
```bash
sqlite3 build/coverage/coverage.sqlite3 \
  "UPDATE file_coverage
   SET status = 'done',
       descroption = 'covered target branches',
       branches_percent = 90.0
   WHERE path = 'libAACdec/src/aacdecoder.cpp';"
```

---

# 主循环

用如下伪代码理解执行模式，严格遵守，没有例外：

```
while True:
    if all_files_done_or_skip():
        break  # 唯一合法退出点
    
    file = pick_next_file()          # 步骤 1-2
    analyze_uncovered_code(file)     # 步骤 3
    write_and_run_tests(file)        # 步骤 4
    record_tsv_and_sqlite(file)      # 步骤 5
    git_commit()                     # 步骤 6-7
    handle_hook_if_triggered()       # 步骤 8-9，不阻塞主循环
    # 不停止，不汇报，立即进入下一次循环
```

具体步骤：

**步骤 1** 查看 Git 状态：确认当前分支和 commit。完成后立即执行步骤 2。

**步骤 2** 选择目标文件：从 sqlite 中取 branch cov 最低且状态不为 done/skip 的文件作为本轮目标。完成后立即执行步骤 3。

**步骤 3** 分析未覆盖代码：运行 llvm-cov-file.sh，阅读未覆盖的分支逻辑，制定测试方案。完成后立即执行步骤 4。

**步骤 4** 编写并运行单元测试：针对步骤 3 发现的未覆盖代码编写测试，运行单测获取新覆盖率。完成后立即执行步骤 5。

**步骤 5** 记录结果：更新 results.tsv 和 sqlite。完成后立即执行步骤 6。

**步骤 6** 提交代码：
- 若覆盖率提升 > 3%，标记为 `continue`，git commit
- 若连续两次提升 <= 3%，标记为 `skip`，git commit
- 若已达到 >= 90% branch cov，标记为 `done`，git commit
- 完成后立即执行步骤 7

**步骤 7** 处理 post-commit hook（如果触发）：
- hook 约每 5 个 commit 触发一次，会自动执行，无需等待
- hook 的 stdout/stderr 仅作日志，不作为控制依据
- hook 必须写入 `$(git rev-parse --git-common-dir)/codex-post-commit.json`
- 每次 `git commit` 后必须读取该 JSON，它是唯一控制信号 source of truth
- 若 `must_continue == true` 且 `action == "continue"`，立即回到步骤 1，禁止输出 final
- 若 `must_continue == true` 且 `action == "review"`，先处理 `review_file` 中的建议；完成后 git commit，并继续主循环
- 只有 `action == "stop"` 且 `done_or_skip_files == total_files` 时，才允许退出并输出最终汇报
- 无论 hook 是否触发 review，只要 `must_continue == true`，都必须继续主循环

**步骤 8** 退出检查：
- 查询 done/skip 文件数量
- 若全部处理完毕 → 退出循环，输出最终汇报
- 否则 → **立即回到步骤 1，不输出任何停顿性文字**
