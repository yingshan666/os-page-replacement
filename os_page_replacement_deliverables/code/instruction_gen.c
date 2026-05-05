/*
 * instruction_gen.c
 * 指令序列生成模块
 *
 * 功能：
 *   1. 按照局部性原理生成320条指令地址
 *   2. 将指令地址转换为页号序列
 *
 * 生成规则（以 sequential=50 为例）：
 *   50% 的指令是顺序执行的
 *   25% 的指令均匀分布在前地址部分
 *   25% 的指令均匀分布在后地址部分
 */

#include "page_replacement.h"

/* ==================== 辅助函数 ==================== */

/*
 * 生成 [low, high] 范围内的随机整数
 */
static int rand_range(int low, int high)
{
    if (low > high) return low;
    return low + rand() % (high - low + 1);
}

/*
 * 将指令地址转换为页号
 * 页号 = 指令地址 / 每页指令数
 * 例如：指令地址 25 → 页号 2（第2页存放指令20~29）
 */
static int addr_to_page(int addr)
{
    return addr / PAGE_SIZE;
}

/* ==================== 核心函数 ==================== */

void generate_instruction_sequence(InstructionSequence *seq, int sequential)
{
    int i = 0;  /* 当前已生成的指令数 */
    int s, m;

    /* 初始化随机数种子 */
    srand((unsigned int)time(NULL));

    while (i < TOTAL_INSTRUCTIONS) {

        /* --- 步骤1: 随机选取起点 s --- */
        s = rand_range(0, TOTAL_INSTRUCTIONS - 1);

        /* --- 步骤2: 执行指令 s（随机跳转） --- */
        if (i >= TOTAL_INSTRUCTIONS) break;
        seq->instructions[i++] = s;

        /* --- 步骤3: 顺序执行 s+1 --- */
        if (i >= TOTAL_INSTRUCTIONS) break;
        seq->instructions[i++] = (s + 1) % TOTAL_INSTRUCTIONS;

        /* --- 步骤4: 在前地址 [0, s] 中随机选取 m --- */
        if (i >= TOTAL_INSTRUCTIONS) break;
        m = rand_range(0, s);
        seq->instructions[i++] = m;

        /* --- 步骤5: 顺序执行 m+1 --- */
        if (i >= TOTAL_INSTRUCTIONS) break;
        seq->instructions[i++] = (m + 1) % TOTAL_INSTRUCTIONS;

        /* --- 步骤6: 在后地址 [m+2, 319] 中随机选取新的 s --- */
        /* 下一轮循环的步骤2会使用这个 s */
        if (m + 2 < TOTAL_INSTRUCTIONS) {
            s = rand_range(m + 2, TOTAL_INSTRUCTIONS - 1);
        } else {
            s = rand_range(0, TOTAL_INSTRUCTIONS - 1);
        }
    }

    seq->count = TOTAL_INSTRUCTIONS;

    /* --- 将所有指令地址转换为页号 --- */
    for (i = 0; i < TOTAL_INSTRUCTIONS; i++) {
        seq->pages[i] = addr_to_page(seq->instructions[i]);
    }
}

void print_page_sequence(const InstructionSequence *seq)
{
    int i;
    printf("页号序列（共 %d 条）:\n", seq->count);
    for (i = 0; i < seq->count; i++) {
        printf("%2d ", seq->pages[i]);
        if ((i + 1) % 20 == 0) printf("\n");  /* 每行打印20个 */
    }
    printf("\n");
}
