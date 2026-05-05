import pandas as pd
import matplotlib.pyplot as plt
from pathlib import Path

# 中文字体设置：优先微软雅黑，备用黑体；修复负号显示
plt.rcParams['font.sans-serif'] = ['Microsoft YaHei', 'SimHei']
plt.rcParams['axes.unicode_minus'] = False

BASE_DIR = Path('.')
RESULT_CSV = BASE_DIR / 'taskC_result.csv'
SUMMARY_CSV = BASE_DIR / 'summary_average.csv'

# 读取实验结果
raw_df = pd.read_csv(RESULT_CSV)
df = raw_df[['sequence_type', 'seq_ratio', 'algorithm', 'frames', 'page_fault_rate', 'hit_rate']].copy()

# 序列中文标签映射
sequence_label_map = {
    ('locality', 25): '局部性序列-25%顺序',
    ('locality', 50): '局部性序列-50%顺序',
    ('locality', 75): '局部性序列-75%顺序',
    ('random', 0): '随机序列',
    ('loop', 0): '循环序列',
}

def to_sequence_label(row):
    return sequence_label_map.get((row['sequence_type'], int(row['seq_ratio'])), f"{row['sequence_type']}-{int(row['seq_ratio'])}")

df['sequence_label'] = df.apply(to_sequence_label, axis=1)

# 汇总平均缺页率和平均命中率
summary_df = (
    df.groupby(['sequence_type', 'seq_ratio', 'sequence_label', 'algorithm'], as_index=False)
      .agg(avg_page_fault_rate=('page_fault_rate', 'mean'),
           avg_hit_rate=('hit_rate', 'mean'))
)
summary_df.to_csv(SUMMARY_CSV, index=False, float_format='%.6f')

# 通用保存函数
def save_figure(filename):
    plt.grid(True, linestyle='--', alpha=0.5)
    plt.tight_layout()
    plt.savefig(BASE_DIR / filename, dpi=300)
    plt.close()

# 1-3: 25/50/75 顺序比例下 OPT/FIFO/LRU 命中率对比
ratio_title_map = {
    25: '25%顺序比例下三种页面置换算法命中率对比',
    50: '50%顺序比例下三种页面置换算法命中率对比',
    75: '75%顺序比例下三种页面置换算法命中率对比',
}
ratio_file_map = {
    25: 'chart_25_algorithms_hit_rate.png',
    50: 'chart_50_algorithms_hit_rate.png',
    75: 'chart_75_algorithms_hit_rate.png',
}

for ratio in [25, 50, 75]:
    sub = df[(df['sequence_type'] == 'locality') & (df['seq_ratio'] == ratio)]
    plt.figure(figsize=(10, 6))
    for alg in ['OPT', 'FIFO', 'LRU']:
        line = sub[sub['algorithm'] == alg]
        plt.plot(line['frames'], line['hit_rate'], marker='o', linewidth=2, label=alg)
    plt.title(ratio_title_map[ratio])
    plt.xlabel('内存页框数')
    plt.ylabel('命中率')
    plt.ylim(0, 1)
    plt.legend(title='算法')
    save_figure(ratio_file_map[ratio])

# 4-6: 各算法在 25/50/75 下命中率对比
alg_title_map = {
    'OPT': 'OPT算法在不同顺序比例下的命中率对比',
    'FIFO': 'FIFO算法在不同顺序比例下的命中率对比',
    'LRU': 'LRU算法在不同顺序比例下的命中率对比',
}
alg_file_map = {
    'OPT': 'chart_opt_ratio_hit_rate.png',
    'FIFO': 'chart_fifo_ratio_hit_rate.png',
    'LRU': 'chart_lru_ratio_hit_rate.png',
}
ratio_legend_map = {
    25: '25%顺序',
    50: '50%顺序',
    75: '75%顺序',
}

for alg in ['OPT', 'FIFO', 'LRU']:
    sub = df[(df['sequence_type'] == 'locality') & (df['algorithm'] == alg)]
    plt.figure(figsize=(10, 6))
    for ratio in [25, 50, 75]:
        line = sub[sub['seq_ratio'] == ratio]
        plt.plot(line['frames'], line['hit_rate'], marker='o', linewidth=2, label=ratio_legend_map[ratio])
    plt.title(alg_title_map[alg])
    plt.xlabel('内存页框数')
    plt.ylabel('命中率')
    plt.ylim(0, 1)
    plt.legend(title='顺序比例')
    save_figure(alg_file_map[alg])

# 7: 五类序列下三种算法平均缺页率对比（分组柱状图）
wanted_order = [
    '局部性序列-25%顺序',
    '局部性序列-50%顺序',
    '局部性序列-75%顺序',
    '随机序列',
    '循环序列',
]

avg_fault_df = (
    df.groupby(['sequence_label', 'algorithm'], as_index=False)
      .agg(avg_page_fault_rate=('page_fault_rate', 'mean'))
)
avg_fault_df['sequence_label'] = pd.Categorical(avg_fault_df['sequence_label'], categories=wanted_order, ordered=True)
avg_fault_df = avg_fault_df.sort_values(['sequence_label', 'algorithm'])

pivot_fault = avg_fault_df.pivot(index='sequence_label', columns='algorithm', values='avg_page_fault_rate').reindex(wanted_order)

plt.figure(figsize=(12, 6))
pivot_fault.plot(kind='bar', ax=plt.gca(), width=0.75)
plt.title('不同访问序列下三种算法平均缺页率对比')
plt.xlabel('访问序列类型')
plt.ylabel('平均缺页率')
plt.ylim(0, 1)
plt.legend(title='算法')
plt.xticks(rotation=30, ha='right')
save_figure('chart_sequence_avg_fault_rate.png')

# 9: 终端输出所有图片文件名
png_files = sorted([p.name for p in BASE_DIR.glob('*.png')])
print('已生成图片文件：')
for name in png_files:
    print(name)
