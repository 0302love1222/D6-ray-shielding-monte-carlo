# D6 射线屏蔽蒙特卡洛系统（C99 版）

本目录按照 GitHub 课程题目的模块划分实现完整 C99 命令行工程，核心算法全部使用 C 语言，不调用 `rand()` 或 `srand()`。工程采用 12 个 `.c` 源文件和 1 个头文件，覆盖题目要求的 M1～M11。

网页版仍保留在上一级目录，用于交互展示；课程源码提交以本目录为准。

## 小组信息

| 角色 | 姓名 |
|---|---|
| 组长 | 彭毅 |
| 组员 | 石晋铭 |
| 组员 | 杨泽玉 |

详细模块责任和协作约定见 [docs/小组分工.md](docs/小组分工.md)，课程要求逐项对应见 [docs/课程要求对照.md](docs/课程要求对照.md)，实际验收过程见 [docs/验收记录.md](docs/验收记录.md)。

## 1. 编译与运行

Windows + MinGW：

```powershell
cd c_version
.\build.ps1
.\build\shield_mc.exe
```

自动运行完整流程：

```powershell
.\build\shield_mc.exe --auto
```

使用自定义配置：

```powershell
.\build\shield_mc.exe --auto data\shield_cfg.txt data\seed_cfg.txt
```

编译参数为：

```text
-std=c99 -Wall -Wextra -Wpedantic -O2
```

## 2. 题目模块对应

| 模块 | 源文件 | 主要接口 | 题目要求 |
|---|---|---|---|
| M1 | `src/ShieldIO.c` | `shieldReadFile()` | 跳过标题、逐行读入、报告缺失字段与行号 |
| M2 | `src/ShieldCheck.c` | `shieldValidateAll()` | μ、厚度、N、材料和工况标识校验 |
| M3 | `src/SeedIO.c` | `seedReadFile()` | 读入 LCG 参数、种子和最大穿越深度 |
| M4 | `src/Lcg.c` | `lcgSeed()`、`lcgNext()`、`lcgUnit()`、`lcgCheck()` | 手写 LCG、均匀性检验 |
| M5 | `src/Sample.c` | `sampleDepth()`、`sampleStatistics()` | 指数分布逆变换抽样与统计 |
| M6 | `src/Transmit.c` | `photonTransmit()`、`photonTransmitByDepth()` | 两种等价透射判定 |
| M7 | `src/Batch.c` | `batchSimulate()`、`batchRunAllCases()` | N 光子批量统计与进度输出 |
| M8 | `src/ThickCurve.c` | `thickCurveSetList()`、`thickCurveRun()` | 每个厚度重设同一种子并扫描曲线 |
| M9 | `src/Theory.c` | `theoryPrintReport()` | 理论值、相对偏差、半值层、十分值层 |
| M10 | `src/Converge.c` | `convergenceRun()` | 10 个累计样本批次、相邻波动、±0.005 标注 |
| M11 | `src/Stu_main.c` | `main()`、`writeResultFiles()` | `do-while + switch` 菜单和三个结果文件 |

辅助文件：

- `include/shield.h`：常量、结构体、全局数据和全部函数声明。
- `src/Utils.c`：全局数据、日志和通用解析函数。
- `data/`：课程格式的屏蔽参数和种子配置。
- `tests/`：模块测试、边界夹具和完整验收脚本。

## 3. 数据结构

实现使用题目给出的定长数组和结构体，不依赖动态内存：

```c
#define MAX_CASE  20
#define MAX_THICK 20
#define MAX_N     100000

struct ShieldCase {
    char   caseId[16];
    char   material[16];
    double mu;
    double thick;
    long   photonNum;
    int    valid;
    /* 课程扩展字段：来源行号、修正标记、异常说明 */
};

struct LcgState {
    unsigned long long a, c, m, seed;
    double maxDepth;
    long callCount;
};
```

## 4. 校验规则

- 工况标识：3～12 个字母、数字或下划线。
- 材料：仅允许 `lead`、`iron`、`concrete`、`water`。
- μ：`[0.01, 5.0] cm^-1`。
- 厚度：`[0.5, 50.0] cm`，且不得超过 `maxDepth`。
- N：`[1000, 100000]`；越界时修正为 `50000`。
- 非数字字段：打印源文件行号并跳过该行。
- m 必须为正，种子必须在 `[1, m-1]`，最大穿越深度必须为正。

## 5. 算法说明

线性同余发生器：

```text
r(n+1) = (a * r(n) + c) mod m
u = r(n+1) / m
```

理论透射率：

```text
T = exp(-mu * x)
```

直接判决为 `u <= T`。行程法使用指数分布逆变换：

```text
s = -ln(u) / mu
```

当 `s >= x` 时判为透射。题目中的文字写作 `s=-x·ln(u)`，但若直接作为自由程抽样，会得到与 `exp(-mu·x)` 不等价的概率；本实现采用单位一致的 `-ln(u)/mu`，并将结果截断到 `maxDepth`，从而同时满足物理模型与题目要求的两种判定等价性。

## 6. 测试

运行全部模块测试和 M11 结果文件验收：

```powershell
.\tests\run_all_tests.ps1
```

测试覆盖：

- M1：正常文件、文件不存在、空文件、非数字异常行。
- M2：有效记录、μ 越界、厚度越界、N 自动修正。
- M3：正常种子、非法模数/种子/深度、文件默认值。
- M4：已知序列、重设种子复现、10 区间总数与均匀性。
- M5：均值、范围、截断上界、非法 μ。
- M6：直接法与行程法同随机流计数一致。
- M7：相同参数可复现、N 下界修正。
- M8/M9：固定种子下厚度增加时透射率下降、半值层和十分值层。
- M10：10 个递增批次、累计样本、可复现。
- M11：三个结果文件存在，收敛文件包含 10 行数据。

测试日志写入 `build/module_tests_output.log` 和 `build/auto_run_output.log`。

## 7. 输出文件

- `transmit_result.csv`：厚度、模拟值、理论值、相对偏差和计数。
- `converge.csv`：10 个累计光子数批次的透射率及相邻波动。
- `lcg_report.txt`：LCG 参数、10 区间频数及最大偏差。

## 8. 示例数据错误

`data/shield_cfg.txt` 有意包含：

- `bad_mu`：负衰减系数，校验后剔除。
- `far_thick`：500 cm，超过范围，校验后剔除。
- `bad_n`：N 超限，修正为 50,000。
- `broken`：μ 字段为 `NA`，M1 按行号跳过。

这些记录用于展示异常处理，不影响其余有效工况。
