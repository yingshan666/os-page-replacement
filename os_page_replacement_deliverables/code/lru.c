#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#define TOTAL_INSTRUCTIONS  320
#define PAGE_SIZE           10
#define TOTAL_PAGES         32
#define MIN_FRAMES          4
#define MAX_FRAMES          32

typedef struct {
    int instructions[TOTAL_INSTRUCTIONS];
    int pages[TOTAL_INSTRUCTIONS];
    int count;
} InstructionSequence;

typedef struct {
    int frame_count;
    int page_faults;
    double hit_rate;
} AlgorithmResult;

static int rand_range(int low, int high)
{
    if (low > high) return low;
    return low + rand() % (high - low + 1);
}

static int addr_to_page(int addr)
{
    return addr / PAGE_SIZE;
}

void generate_instruction_sequence(InstructionSequence *seq, int sequential)
{
    int i = 0;
    int s, m;
    srand((unsigned int)time(NULL));
    while (i < TOTAL_INSTRUCTIONS) {
        s = rand_range(0, TOTAL_INSTRUCTIONS - 1);
        if (i >= TOTAL_INSTRUCTIONS) break;
        seq->instructions[i++] = s;
        if (i >= TOTAL_INSTRUCTIONS) break;
        seq->instructions[i++] = (s + 1) % TOTAL_INSTRUCTIONS;
        if (i >= TOTAL_INSTRUCTIONS) break;
        m = rand_range(0, s);
        seq->instructions[i++] = m;
        if (i >= TOTAL_INSTRUCTIONS) break;
        seq->instructions[i++] = (m + 1) % TOTAL_INSTRUCTIONS;
        if (m + 2 < TOTAL_INSTRUCTIONS) {
            s = rand_range(m + 2, TOTAL_INSTRUCTIONS - 1);
        } else {
            s = rand_range(0, TOTAL_INSTRUCTIONS - 1);
        }
    }
    seq->count = TOTAL_INSTRUCTIONS;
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
        if ((i + 1) % 20 == 0) printf("\n");
    }
    printf("\n");
}

static void run_lru(const InstructionSequence *seq, int frame_count, AlgorithmResult *result)
{
    int frames[MAX_FRAMES];
    int last_used[MAX_FRAMES];
    int used = 0;
    int page_faults = 0;
    int clock = 0;
    int i, j;
    int found, pos;
    for (i = 0; i < frame_count; i++) {
        frames[i] = -1;
        last_used[i] = 0;
    }
    for (i = 0; i < seq->count; i++) {
        int page = seq->pages[i];
        found = 0;
        pos = -1;
        for (j = 0; j < used; j++) {
            if (frames[j] == page) {
                found = 1;
                pos = j;
                break;
            }
        }
        if (found) {
            last_used[pos] = ++clock;
            continue;
        }
        page_faults++;
        if (used < frame_count) {
            frames[used] = page;
            last_used[used] = ++clock;
            used++;
        } else {
            int lru_idx = 0;
            for (j = 1; j < frame_count; j++) {
                if (last_used[j] < last_used[lru_idx])
                    lru_idx = j;
            }
            frames[lru_idx] = page;
            last_used[lru_idx] = ++clock;
        }
    }
    result->frame_count = frame_count;
    result->page_faults = page_faults;
    result->hit_rate = 1.0 - (double)page_faults / seq->count;
}

int main()
{
    InstructionSequence seq;
    AlgorithmResult results[MAX_FRAMES - MIN_FRAMES + 1];
    int i, idx;
    printf("============================================\n");
    printf("  LRU 页面置换算法 —— 实验结果\n");
    printf("============================================\n\n");
    generate_instruction_sequence(&seq, 50);
    print_page_sequence(&seq);
    printf("\n[2] 运行 LRU 算法（内存容量 %d ~ %d 页面）\n\n", MIN_FRAMES, MAX_FRAMES);
    printf("+-----------+-----------+-----------+\n");
    printf("| 内存页面数 |  缺页次数  |   命中率   |\n");
    printf("+-----------+-----------+-----------+\n");
    idx = 0;
    for (i = MIN_FRAMES; i <= MAX_FRAMES; i++) {
        run_lru(&seq, i, &results[idx]);
        printf("|    %2d     |    %3d    |  %6.2f%%  |\n",
               results[idx].frame_count,
               results[idx].page_faults,
               results[idx].hit_rate * 100.0);
        idx++;
    }
    printf("+-----------+-----------+-----------+\n");
    return 0;
}
