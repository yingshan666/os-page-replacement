/*
 * opt.c
 * OPT（最优页面置换）算法实现
 *
 * 算法思想：
 *   当发生缺页且内存已满时，淘汰内存中未来最久不会被访问的页面。
 *   这是理论上的最优算法（需要预知未来），用作性能比较的基准上界。
 *
 * 编译：make opt  或  gcc -o opt opt.c instruction_gen.c -Wall
 * 运行：./opt
 */

#include "page_replacement.h"
#include <string.h>

/* ==================== OPT 算法核心 ==================== */

/*
 * 在内存的页面中，找到未来最久不会被使用的那一页
 *
 * 参数：
 *   frames[]     - 当前内存中的页面数组
 *   frame_count  - 内存页面数（容量）
 *   pages[]      - 完整的页号序列
 *   total        - 页号序列总长度
 *   current      - 当前正在处理的位置（从这里往后看）
 *
 * 返回：应该被淘汰的页面在 frames[] 中的下标
 */
static int find_opt_victim(int frames[], int frame_count,
                           int pages[], int total, int current)
{
    int farthest = -1;      /* 最远的下次使用位置 */
    int victim_index = 0;   /* 要淘汰的页面下标 */
    int i, j;

    for (i = 0; i < frame_count; i++) {
        int next_use = total + 1;  /* 默认：未来不再使用（设为极大值） */

        /* 从当前位置往后扫描，找该页下次出现的位置 */
        for (j = current + 1; j < total; j++) {
            if (pages[j] == frames[i]) {
                next_use = j;
                break;
            }
        }

        /* 如果这一页未来不再使用，直接选它淘汰 */
        if (next_use == total + 1) {
            return i;
        }

        /* 记录"下次使用最远"的页面 */
        if (next_use > farthest) {
            farthest = next_use;
            victim_index = i;
        }
    }

    return victim_index;
}

/*
 * 执行 OPT 算法
 *
 * 参数：
 *   seq          - 指令序列（含页号序列）
 *   frame_count  - 内存页面数（4~32）
 *   result       - 输出结果
 */
static void run_opt(const InstructionSequence *seq, int frame_count,
                    AlgorithmResult *result)
{
    int frames[MAX_FRAMES];     /* 内存中的页面 */
    int used = 0;               /* 当前已使用的内存页面数 */
    int page_faults = 0;        /* 缺页次数 */
    int i, j;
    int found;

    /* 初始化内存，-1 表示空闲 */
    for (i = 0; i < frame_count; i++) {
        frames[i] = -1;
    }

    /* 逐条处理页号序列 */
    for (i = 0; i < seq->count; i++) {
        int page = seq->pages[i];

        /* 检查该页是否已在内存中（命中） */
        found = 0;
        for (j = 0; j < used; j++) {
            if (frames[j] == page) {
                found = 1;
                break;
            }
        }

        if (found) {
            /* 命中，无需操作 */
            continue;
        }

        /* 缺页处理 */
        page_faults++;

        if (used < frame_count) {
            /* 内存未满，直接装入空闲位置 */
            frames[used++] = page;
        } else {
            /* 内存已满，用OPT策略找到要淘汰的页面 */
            int victim = find_opt_victim(frames, frame_count,
                                         (int *)seq->pages, seq->count, i);
            frames[victim] = page;
        }
    }

    /* 记录结果 */
    result->frame_count = frame_count;
    result->page_faults = page_faults;
    result->hit_rate = 1.0 - (double)page_faults / seq->count;
}

/* ==================== 主函数 ==================== */

int main()
{
    InstructionSequence seq;
    AlgorithmResult results[MAX_FRAMES - MIN_FRAMES + 1];
    int i, idx;

    printf("============================================\n");
    printf("  OPT 最优页面置换算法 —— 实验结果\n");
    printf("============================================\n\n");

    /* 第一步：生成指令序列（50%顺序执行） */
    printf("[1] 生成指令序列（320条，50%%顺序执行）...\n");
    generate_instruction_sequence(&seq, 50);
    print_page_sequence(&seq);

    /* 第二步：对不同内存容量运行OPT算法 */
    printf("\n[2] 运行 OPT 算法（内存容量 %d ~ %d 页面）\n\n", MIN_FRAMES, MAX_FRAMES);
    printf("+-----------+-----------+-----------+\n");
    printf("| 内存页面数 |  缺页次数  |   命中率   |\n");
    printf("+-----------+-----------+-----------+\n");

    idx = 0;
    for (i = MIN_FRAMES; i <= MAX_FRAMES; i++) {
        run_opt(&seq, i, &results[idx]);

        printf("|    %2d     |    %3d    |  %6.2f%%  |\n",
               results[idx].frame_count,
               results[idx].page_faults,
               results[idx].hit_rate * 100.0);

        idx++;
    }

    printf("+-----------+-----------+-----------+\n");

    /* 第三步：输出总结 */
    printf("\n[3] 结果分析\n");
    printf("    最小命中率（%d 页面）: %.2f%%\n",
           MIN_FRAMES, results[0].hit_rate * 100.0);
    printf("    最大命中率（%d 页面）: %.2f%%\n",
           MAX_FRAMES, results[MAX_FRAMES - MIN_FRAMES].hit_rate * 100.0);
    printf("    随着内存容量增加，命中率逐步提升。\n");
    printf("    OPT 为理论最优，实际中不可实现，用作性能比较上界。\n");

    return 0;
}
