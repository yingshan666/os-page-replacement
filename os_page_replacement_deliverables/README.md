# 页式虚拟存储管理：Web服务器内存压力下的页面置换策略

## 1. 项目简介
本项目围绕操作系统课程中的页式虚拟存储管理展开，模拟 Web 服务器在高并发和内存压力下发生频繁缺页与页面置换的场景。项目使用 C 语言实现指令序列生成、页地址流转换以及 OPT、FIFO、LRU 三种页面置换算法，并在不同内存页框数、不同顺序执行比例和不同访问序列类型下统计命中率与缺页率。

## 2. 实验环境
- 操作系统：Linux / WSL / 虚拟机 Linux 环境均可
- 编译器：GCC
- C 标准：C99
- 可视化：Python 3、pandas、matplotlib

## 3. 目录结构
```text
.
├── code/
│   ├── instruction_gen.c
│   ├── page_replacement.h
│   ├── opt.c
│   ├── fifo.c
│   ├── lru.c
│   ├── taskC_experiment.c
│   └── taskC_visualize.py
├── data/
│   ├── taskC_result.csv
│   ├── summary_average.csv
│   └── 任务三说明.md
├── figures/
│   ├── chart_25_algorithms_hit_rate.png
│   ├── chart_50_algorithms_hit_rate.png
│   ├── chart_75_algorithms_hit_rate.png
│   ├── chart_opt_ratio_hit_rate.png
│   ├── chart_fifo_ratio_hit_rate.png
│   ├── chart_lru_ratio_hit_rate.png
│   └── chart_sequence_avg_fault_rate.png
├── screenshots/
└── docs/
```

## 4. 编译与运行
### 4.1 单独运行 OPT
```bash
cd code
gcc -std=c99 -Wall -Wextra -o opt opt.c instruction_gen.c
./opt
```

### 4.2 运行统一实验程序
```bash
cd code
gcc -std=c99 -Wall -Wextra -o taskC_experiment taskC_experiment.c
./taskC_experiment
```
程序会生成 `taskC_result.csv`。如需重新生成图表，可将 CSV 放在可视化脚本同级目录后运行：

```bash
python taskC_visualize.py
```

## 5. 实验内容
1. 生成 320 条满足局部性原理的指令序列，并转换为页地址流。
2. 设置页面大小为 1K、虚存大小为 32K，按 10 条指令对应 1 页进行页号转换。
3. 在内存页框数 4 到 32 的范围内运行 OPT、FIFO、LRU 三种算法。
4. 修改顺序执行比例为 25%、50%、75%，比较局部性变化对命中率的影响。
5. 增加随机序列和循环序列作为扩展实验，分析不同访问模式下的缺页行为。

## 6. 数据版本说明
本发布包保留了成员提交时的 CSV 数据和图表。若提交前重新运行程序，建议同时重新运行可视化脚本，保证代码、CSV、图表和实验报告中的数据版本一致。

## 7. 成员分工
- 林宇轩：指令序列生成、页地址流转换、OPT算法实现。
- 吴豪特：FIFO算法、LRU算法、三算法基准对比。
- 陈俐文：参数调整实验、扩展序列测试、数据可视化。
- 刘可依：实验报告撰写、科技伦理分析、项目结构整理与开源发布。
