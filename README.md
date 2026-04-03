# 差分隐私命令行工具

这是一个面向表格数据分析场景的差分隐私工具，是电子科技大学《先进密码理论》课程的大作业。它不是通用密码学库，而是将差分隐私机制、预算控制和批处理查询脚本组合在一起，帮助你在“可用统计结果”和“个体隐私保护”之间取得平衡。可以把它理解为一个可审计、可复现的小型隐私发布流水线。

## 项目简介

在实际数据分析中，直接发布均值、频次或类别结果，可能会泄露个体信息。本项目通过受控随机化机制，在保证统计分析可用性的同时降低个体数据暴露风险。它聚焦于两个典型任务：数值型均值查询（mean）和类别型候选选择（mode），并通过统一的 epsilon 预算记账控制多次查询的隐私开销。

这个工具的现实价值在于把“隐私保护”从抽象概念落地为可执行流程。它适用于医疗统计发布、政务开放数据、企业内部数据协作以及教学实验等场景，尤其适合需要“可复现、可审计、可量化”隐私约束的分析任务。

## 基本原理

项目围绕差分隐私的三个核心思想实现：

1. 对数值统计先约束敏感度，再加噪发布

对于均值查询，先将每条记录截断到 [L, U] 区间（clip），再对统计值加入拉普拉斯噪声：

$$
M(D) = f(D) + Lap\left(\frac{\Delta_f}{\epsilon}\right)
$$

2. 对类别结果进行概率化选择

对于 mode 查询，在候选集合上根据效用函数构造分布并采样，而不是直接返回最高计数类别：

$$
P[M(D)=r] \propto \exp\left(\frac{\epsilon \cdot u(D,r)}{2\Delta_u}\right)
$$

3. 对多次查询进行预算组合管理

每条查询在执行前先尝试扣减预算，预算不足则拒绝执行：

$$
\epsilon_{spent} = \sum \epsilon_i
$$

## 项目结构

- CMakeLists.txt
- src/
  - main.cpp
  - common/
  - data/
  - query/
  - dp/
  - security/
  - cli/
- tests/
- examples/

## 使用

典型使用流程是：准备输入文件，编写查询脚本，执行命令并读取 JSONL 输出。

输入文件包括：

- CSV 数据文件，例如 [examples/adult_sample.csv](examples/adult_sample.csv)
- 查询脚本文件，例如 [examples/queries.txt](examples/queries.txt)
- 可选列别名文件（source=target）

查询脚本中，每一行非空且非注释文本代表一条查询。当前支持两类查询：

均值查询：

type=mean epsilon=<eps> column=<numeric_col> where=<k:v,k:v> clip=<L:U>

类别查询：

type=mode epsilon=<eps> column=<categorical_col> where=<k:v,k:v> candidates=<c1|c2|c3>

运行示例：

```bash
./build/dp_cli --csv ./examples/adult_sample.csv --queries ./examples/queries.txt --epsilon-total 1.0 --seed 42
```

如果想观察预算拒绝行为，可以使用 [examples/queries_budget_exceed.txt](examples/queries_budget_exceed.txt) 作为查询脚本。

输出为 JSONL（每条查询一行），包含 line、status、query_type、epsilon_requested、epsilon_consumed、budget 等字段；成功结果含 result 和 privacy，失败结果含 error_code 和 message。

## 构建

在仓库根目录执行：

```bash
cmake -S . -B build
cmake --build build -j
```

## 测试方法

```bash
ctest --test-dir build --output-on-failure
```



