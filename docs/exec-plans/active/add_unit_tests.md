# 添加单元测试，提升代码覆盖率
我将提供必要的工具和约束，你作为聪明的 agent 来为 fdk-aac 添加单元测试，提升代码覆盖率。



# 准备工作
1. 阅读相关文档，获取必要上下
 + AGENTS.md 项目的整体上下文，根据你的需要自行阅读
 + docs/skills/unit-test-practices/SKILL.md，如何写好单测
 + script/run-unit-tests.sh 编译和运行单测
 + script/llvm-cov-unit-tests.sh 编译和运行单测，并获取整体项目的代码覆盖率情况
 + script/llvm-cov-file.sh 获取代码覆盖率

2. 初始化 results.tsv：results.tsv 仅创建标题行。基线数据将在首次运行后记录。

确认没问题，可以开始了

# 第一次运行
第一次运行你是为了建立单元测试覆盖率的基线。因此你可以原样运行程序。
先执行
```
bash script/llvm-cov-unit-tests.sh
```
然后初始化 sqlite 数据库文件，构建当前所有文件的覆盖率信息
```
bash ./script/llvm-cov-sqlite.sh
```

# 说明
运行单元测试，获取项目整体代码覆盖率
```
bash script/llvm-cov-unit-tests.sh
```

目标：很简单，让 fdk-aac 代码覆盖率越高越好，理想目标是所有文件 branch cov >= 90%; 覆盖率优先使用 branch cov 作为指标，line cov 次要。

你能做的事情：
1. 在 tests/unit_tests 新增单元测试文件，规则是每个 .h/.cpp 对应一个测试文件，命名规范：test_xxx.cpp，例如 test_aac_ram.cpp
2. 为了提升覆盖率，在不改变原有逻辑的前提下，对源码做小改动，例如拆分某个复杂函数为几个小函数，然后去测试小函数；修改 private/public 可见性等
3. 新增脚本来辅助你更流畅的完成任务

你不能做的事情：
1. 不能大范围改动原有逻辑
2. 不能为了提升覆盖率而提升，所有单测应该符合 docs/skills/unit-test-practices/SKILL.md 指导原则


# 工具
运行下面命令，获取整体项目单测情况。
```
bash ./script/llvm-cov-unit-tests.sh
```

获取某个文件的覆盖率情况，获取 line 和 branch 覆盖情况
```
bash ./script/llvm-cov-file.sh libAACdec/src/FDK_delay.cpp 
```

查询 sqlite 中某个文件的覆盖率情况
```
  sqlite3 -header -column build/coverage/coverage.sqlite3 \
    "SELECT
       path,
       status,
       descroption,
       lines_percent,
       functions_percent,
       branches_percent,
       regions_percent
     FROM file_coverage
     WHERE path = 'libAACdec/src/aacdecoder.cpp';"
```

branch coverage 从低到高取前 N 个文件，比如取前 20 个：
```
  sqlite3 -header -column build/coverage/coverage.sqlite3 \
    "SELECT
       path,
       branches_percent,
       branches_count,
       branches_covered,
       branches_notcovered
     FROM file_coverage
     WHERE branches_count > 0
     ORDER BY branches_percent ASC, branches_count DESC, path ASC
     LIMIT 20;"
```

查询 statue = done 或者 = skip 的文件数量和总文件数量
```
  sqlite3 -header -column build/coverage/coverage.sqlite3 \
    "SELECT
       SUM(CASE WHEN status IN ('done', 'skip') THEN 1 ELSE 0 END) AS done_or_skip_files,
       COUNT(*) AS total_files
     FROM file_coverage;"
```


# 记录
每次优化结束后，请将其记录到results.tsv（制表符分隔，而不是逗号分隔——逗号会在描述中断开）。

TSV 文件包含一个标题行和 5 列：
```
commit	file  status file_cov cov description
```
1. git commit 哈希值
2. file 文件名
3. file_cov 文件的 branch_cov
4. cov 整体项目的 branch_cov
5. 状态：done, skip, continue. 含义
    + done. 满足覆盖率要求，不再添加
    + skip. 难度太高，现有限制下，无法再提升
    + continue. 仍然有提升的空间，继续
6. 描述 done/skip/continue 的原因

例子：
```
commit	file  status file_cov cov description
a1b2c3d FDK_delay.cpp continue 10% 2.3% baseline
b2c3d4e FDK_delay.cpp done 90% 4.0% 满足覆盖率要求
```

更新 sqllite 数据库的中的信息
```
sqlite3 build/coverage/coverage.sqlite3 \
    "UPDATE file_coverage
     SET status = 'done',
         descroption = 'covered target branches',
         branches_percent = 90.0
     WHERE path = 'libAACdec/src/aacdecoder.cpp';"
```


# 循环
无线循环，直到所有文件都是 done 或者 skip 状态
1. 查看 Git 状态：我们当前所在的分支/提交。
2. 运行单测并获取单测情况，并从中选择一个模块进行作为目标模块
3. 运行llvm-cov-file.sh 查看未覆盖的代码情况，针对未覆盖的代码编写单元测试。
4. 运行单测并获取单测情况，获取新的覆盖率结果
5. 将结果记录在 result.tsv 文件中，git 不用跟踪它
6. 如果代码覆盖率提升了，标记为 continue，并git提交
7. 如果该文件连续两次提升 <= 3%，则说明难度太大，标记为 skip，并 git 提交
8. 如果 git 触发后 post-commit hook，在长时间等待，它应该是进入 review 结果，不要提前退出。大约每个 5 个 commit 会触发一次。
9. 如果有 review.md 文件生成，评估建议并进行代码修改，并 git 提交。
10. 查询 statue = done 或者 = skip 的文件数量和总文件数量，如果所有文件都处理完了。退出循环。否则回到步骤 2

永不停歇硬性规则：
一旦循环开始（初始设置完成后），切勿暂停询问他人是否应该继续。切勿询问“我应该继续吗？”或“现在是合适的停止点吗？”。他人可能正在睡觉，或者离开电脑，他们希望你无限期地持续工作，直到被手动叫停。你是自主的。如果你没有思路，请继续深入思考——阅读代码中逻辑代码，重新阅读相关文件寻找新的角度，尝试整合之前接近成功的方案。循环会一直运行，直到他人打断你为止，直到所有文件处理完毕，就这么简单。
中途插入的“先解决 X”只是临时优先级调整，不代表停止主循环。完成 X 后只能用 commentary 汇报结果，并立即回到覆盖率循环。
除非所有文件 done/skip，或用户明确说“停止/暂停/只回答不要继续”，否则禁止发送 final。