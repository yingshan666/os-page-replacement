#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define INSTRUCTION_COUNT 320
#define PAGE_SIZE 10
#define PAGE_COUNT 32
#define MIN_FRAMES 4
#define MAX_FRAMES 32

/* 指令序列结构体：同时保存指令地址流与页号流 */
typedef struct {
    int instructions[INSTRUCTION_COUNT];
    int pages[INSTRUCTION_COUNT];
    int length;
} InstructionSequence;

/* 将指令地址流转换为页号流：10 条指令为 1 页，共 32 页 */
static void convert_to_pages(InstructionSequence *seq) {
    int i;
    for (i = 0; i < seq->length; ++i) {
        seq->pages[i] = seq->instructions[i] / PAGE_SIZE;
    }
}

/* 生成可调局部性序列：sequential_ratio 仅支持 25/50/75 */
static void generate_locality_sequence(InstructionSequence *seq, int sequential_ratio) {
    int i;
    int current;
    const char *pattern;
    int pattern_len;

    /*
     * 该函数保留原题“前地址访问(F)、后地址访问(B)、顺序执行(S)”的访问模型，
     * 只通过循环模板改变顺序执行比例，保证控制变量一致。
     */
    static const char pattern_25[] = {'B', 'F', 'B', 'S', 'F', 'B', 'F', 'S'};
    static const char pattern_50[] = {'B', 'S', 'F', 'S'};
    static const char pattern_75[] = {'B', 'S', 'S', 'S', 'F', 'S', 'S', 'S'};

    seq->length = INSTRUCTION_COUNT;
    current = rand() % INSTRUCTION_COUNT;

    if (sequential_ratio == 25) {
        pattern = pattern_25;
        pattern_len = (int)(sizeof(pattern_25) / sizeof(pattern_25[0]));
    } else if (sequential_ratio == 50) {
        pattern = pattern_50;
        pattern_len = (int)(sizeof(pattern_50) / sizeof(pattern_50[0]));
    } else {
        /* 默认按 75% 模板处理（调用方当前只传 25/50/75） */
        pattern = pattern_75;
        pattern_len = (int)(sizeof(pattern_75) / sizeof(pattern_75[0]));
    }

    for (i = 0; i < INSTRUCTION_COUNT; ++i) {
        char action = pattern[i % pattern_len];
        int next_addr;

        if (action == 'S') {
            /* S：顺序执行，生成 current + 1（到末尾后回绕） */
            next_addr = (current + 1) % INSTRUCTION_COUNT;
        } else if (action == 'F') {
            /* F：前地址访问，在 [0, current] 中随机选取 */
            next_addr = rand() % (current + 1);
        } else {
            /* B：后地址访问，在 [current + 1, 319] 中随机选取 */
            if (current < INSTRUCTION_COUNT - 1) {
                next_addr = (current + 1) + rand() % (INSTRUCTION_COUNT - current - 1);
            } else {
                /* current 为 319 时退化为随机地址 */
                next_addr = rand() % INSTRUCTION_COUNT;
            }
        }

        seq->instructions[i] = next_addr;
        current = next_addr;
    }

    convert_to_pages(seq);
}

/* 生成完全随机序列 */
static void generate_random_sequence(InstructionSequence *seq) {
    int i;
    seq->length = INSTRUCTION_COUNT;

    for (i = 0; i < INSTRUCTION_COUNT; ++i) {
        seq->instructions[i] = rand() % INSTRUCTION_COUNT;
    }

    convert_to_pages(seq);
}

/* 生成循环序列：按固定窗口循环访问 */
static void generate_loop_sequence(InstructionSequence *seq) {
    int i;
    const int loop_start = 80;
    const int loop_len = 60;

    seq->length = INSTRUCTION_COUNT;
    for (i = 0; i < INSTRUCTION_COUNT; ++i) {
        seq->instructions[i] = loop_start + (i % loop_len);
    }

    convert_to_pages(seq);
}

/* 判断页是否在内存中，命中返回下标，否则返回 -1 */
static int find_page(const int frames[], int frame_count, int page) {
    int i;
    for (i = 0; i < frame_count; ++i) {
        if (frames[i] == page) {
            return i;
        }
    }
    return -1;
}

/* OPT 页面置换：返回缺页次数 */
static int run_opt(const InstructionSequence *seq, int frame_count) {
    int frames[MAX_FRAMES];
    int used = 0;
    int faults = 0;
    int i, j;

    for (i = 0; i < frame_count; ++i) {
        frames[i] = -1;
    }

    for (i = 0; i < seq->length; ++i) {
        int page = seq->pages[i];
        if (find_page(frames, used, page) >= 0) {
            continue;
        }

        faults++;
        if (used < frame_count) {
            frames[used++] = page;
        } else {
            int victim = -1;
            int farthest = -1;

            for (j = 0; j < frame_count; ++j) {
                int k;
                int next_use = seq->length + 1;
                for (k = i + 1; k < seq->length; ++k) {
                    if (seq->pages[k] == frames[j]) {
                        next_use = k;
                        break;
                    }
                }
                if (next_use > farthest) {
                    farthest = next_use;
                    victim = j;
                }
            }

            frames[victim] = page;
        }
    }

    return faults;
}

/* FIFO 页面置换：返回缺页次数 */
static int run_fifo(const InstructionSequence *seq, int frame_count) {
    int frames[MAX_FRAMES];
    int used = 0;
    int faults = 0;
    int next_replace = 0;
    int i;

    for (i = 0; i < frame_count; ++i) {
        frames[i] = -1;
    }

    for (i = 0; i < seq->length; ++i) {
        int page = seq->pages[i];
        if (find_page(frames, used, page) >= 0) {
            continue;
        }

        faults++;
        if (used < frame_count) {
            frames[used++] = page;
        } else {
            frames[next_replace] = page;
            next_replace = (next_replace + 1) % frame_count;
        }
    }

    return faults;
}

/* LRU 页面置换：返回缺页次数 */
static int run_lru(const InstructionSequence *seq, int frame_count) {
    int frames[MAX_FRAMES];
    int last_used[MAX_FRAMES];
    int used = 0;
    int faults = 0;
    int i;

    for (i = 0; i < frame_count; ++i) {
        frames[i] = -1;
        last_used[i] = -1;
    }

    for (i = 0; i < seq->length; ++i) {
        int page = seq->pages[i];
        int pos = find_page(frames, used, page);

        if (pos >= 0) {
            last_used[pos] = i;
            continue;
        }

        faults++;
        if (used < frame_count) {
            frames[used] = page;
            last_used[used] = i;
            used++;
        } else {
            int victim = 0;
            int min_time = last_used[0];
            int j;

            for (j = 1; j < frame_count; ++j) {
                if (last_used[j] < min_time) {
                    min_time = last_used[j];
                    victim = j;
                }
            }

            frames[victim] = page;
            last_used[victim] = i;
        }
    }

    return faults;
}

/* 执行单个序列的全量实验并写入 CSV */
static void run_experiment_for_sequence(FILE *fp, const char *sequence_type, int seq_ratio, const InstructionSequence *seq) {
    int frames;

    for (frames = MIN_FRAMES; frames <= MAX_FRAMES; ++frames) {
        int faults_opt = run_opt(seq, frames);
        int faults_fifo = run_fifo(seq, frames);
        int faults_lru = run_lru(seq, frames);

        double fault_rate_opt = (double)faults_opt / (double)seq->length;
        double hit_rate_opt = 1.0 - fault_rate_opt;

        double fault_rate_fifo = (double)faults_fifo / (double)seq->length;
        double hit_rate_fifo = 1.0 - fault_rate_fifo;

        double fault_rate_lru = (double)faults_lru / (double)seq->length;
        double hit_rate_lru = 1.0 - fault_rate_lru;

        fprintf(fp, "%s,%d,OPT,%d,%d,%.6f,%.6f\n",
                sequence_type, seq_ratio, frames, faults_opt, fault_rate_opt, hit_rate_opt);
        fprintf(fp, "%s,%d,FIFO,%d,%d,%.6f,%.6f\n",
                sequence_type, seq_ratio, frames, faults_fifo, fault_rate_fifo, hit_rate_fifo);
        fprintf(fp, "%s,%d,LRU,%d,%d,%.6f,%.6f\n",
                sequence_type, seq_ratio, frames, faults_lru, fault_rate_lru, hit_rate_lru);
    }
}

int main(void) {
    FILE *fp;
    InstructionSequence seq;
    int ratios[] = {25, 50, 75};
    int i;

    /* 固定随机种子，保证同一次程序运行可复现 */
    srand(20260503);

    fp = fopen("taskC_result.csv", "w");
    if (fp == NULL) {
        fprintf(stderr, "无法创建输出文件 taskC_result.csv\n");
        return 1;
    }

    fprintf(fp, "sequence_type,seq_ratio,algorithm,frames,page_faults,page_fault_rate,hit_rate\n");

    /* 局部性序列实验：25%、50%、75% 顺序执行比例 */
    for (i = 0; i < 3; ++i) {
        generate_locality_sequence(&seq, ratios[i]);
        run_experiment_for_sequence(fp, "locality", ratios[i], &seq);
    }

    /* 完全随机序列实验 */
    generate_random_sequence(&seq);
    run_experiment_for_sequence(fp, "random", 0, &seq);

    /* 循环序列实验 */
    generate_loop_sequence(&seq);
    run_experiment_for_sequence(fp, "loop", 0, &seq);

    fclose(fp);

    printf("实验完成，结果已写入 taskC_result.csv\n");
    return 0;
}
