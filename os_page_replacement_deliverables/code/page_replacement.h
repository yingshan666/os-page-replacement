/*
 * page_replacement.h
 * 公共头文件 —— 定义常量、数据结构和接口函数
 * 供所有成员（A/B/C）共同使用
 */

#ifndef PAGE_REPLACEMENT_H
#define PAGE_REPLACEMENT_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* ==================== 常量定义 ==================== */

#define TOTAL_INSTRUCTIONS  320     /* 总指令数 */
#define PAGE_SIZE           10      /* 每页包含的指令数（1K页面，每条指令占1K/10） */
#define TOTAL_PAGES         32      /* 虚存总页数 = 320 / 10 */
#define MIN_FRAMES          4       /* 最小内存页面数 */
#define MAX_FRAMES          32      /* 最大内存页面数 */

/* ==================== 数据结构 ==================== */

/* 指令序列结构体 */
typedef struct {
    int instructions[TOTAL_INSTRUCTIONS];   /* 指令地址序列 [0, 319] */
    int pages[TOTAL_INSTRUCTIONS];          /* 对应的页号序列 [0, 31] */
    int count;                              /* 实际生成的指令数 */
} InstructionSequence;

/* 算法运行结果 */
typedef struct {
    int frame_count;        /* 内存页面数 */
    int page_faults;        /* 缺页次数 */
    double hit_rate;        /* 命中率 = 1 - 缺页率 */
} AlgorithmResult;

/* ==================== 接口函数声明 ==================== */

/*
 * 生成指令序列并转换为页地址流
 * 参数:
 *   seq          - 输出的指令序列结构体
 *   sequential   - 顺序执行的比例（如 50 表示 50%）
 *                  默认传 50，成员C做参数调整时传 25 或 75
 */
void generate_instruction_sequence(InstructionSequence *seq, int sequential);

/*
 * 打印页号序列（调试用）
 */
void print_page_sequence(const InstructionSequence *seq);

#endif /* PAGE_REPLACEMENT_H */
