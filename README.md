# Neural-enhanced MCTS for Game of the Amazons

本仓库实现了一个面向亚马逊棋（Game of the Amazons）的神经网络增强蒙特卡洛树搜索（MCTS）智能体。项目探索了在高分支因子博弈中，将手工空间控制特征与轻量级 MLP 价值网络结合，用于改进传统启发式 MCTS 的局面评估能力。

## Motivation

亚马逊棋具有高分支因子、强空间封锁和长程决策依赖等特点。传统 MCTS 依赖手工启发式估值函数，难以充分刻画 QueenMove、KingMove、位置潜力、mobility 等局面特征之间的非线性关系。因此，本项目在 MCTS 叶节点评估阶段引入轻量级神经网络价值函数，形成启发式估值与学习型估值融合的搜索决策框架。

## Method

本项目采用“两阶段 MCTS”建模完整动作：

1. Amazon movement selection
2. Arrow placement selection

局面特征包括：

- `round`: 当前回合数
- `color`: 当前执棋方
- `t1`: QueenMove-based territory control
- `t2`: KingMove-based territory control
- `p1`: QueenMove potential
- `p2`: KingMove potential
- `dm`: mobility difference

价值网络结构为：

```text
Input 7 -> Hidden 32 -> Hidden 16 -> Output 1
```

最终融合估值函数为：

```text
FinalScore = 0.7 * HeuristicScore + 0.3 * NeuralScore
```

## Repository Structure

```text
src/        C++ source code for Heuristic / Neural / Fusion MCTS agents
scripts/    Python scripts for training, weight export, self-play and analysis
data/       Generated search-state features for value-network training
models/     Trained MLP checkpoint and scaler files
results/    Self-play results and action-difference results
figures/    Experimental figures and method pipeline figures
```

## Experimental Results

我们对 Heuristic MCTS、Neural MCTS 和 Fusion MCTS 三种估值策略进行消融实验。胜率统计基于 72 局自博弈实验；动作差异率基于 20 次重复决策测试。

| Method | Overall Win Rate | Black / White Win Rate | Side Sensitivity | Action Diff. vs Heuristic | Avg. Decision Time | Direct Win vs Heuristic |
|---|---:|---:|---:|---:|---:|---:|
| Heuristic MCTS | 58.33% | 75.00 / 41.67% | 33.33% | — | 2.4618s | — |
| Neural MCTS | 18.75% | 37.50 / 0.00% | 37.50% | 100.00% | 2.4617s | 25.00% |
| **Fusion MCTS** | **72.92%** | **83.33 / 62.50%** | **20.83%** | 100.00% | 2.4658s | **58.33%** |

Fusion MCTS 相比 Heuristic MCTS 总体胜率提升 **14.59 个百分点**，并将先后手敏感性从 **33.33%** 降至 **20.83%**，说明学习型价值估值能够在保持实时性的前提下增强传统启发式搜索。

## Build

在仓库根目录执行：

```bash
g++ src/amazons_heuristic.cpp -O2 -std=c++11 -o amazons_heuristic
g++ src/amazons_neural.cpp -O2 -std=c++11 -o amazons_neural
g++ src/amazons_fusion.cpp -O2 -std=c++11 -o amazons_fusion
```

如果你的 `value_net_weights.h` 位于 `src/` 内，且源码中使用 `#include "value_net_weights.h"`，直接以上命令即可。

## Run

```bash
echo "1 -1 -1 -1 -1 -1 -1" | ./amazons_fusion
```

Windows PowerShell：

```powershell
echo "1 -1 -1 -1 -1 -1 -1" | .\amazons_fusion.exe
```

## Training

如果要重新训练价值网络，可以将 `data/amazons_features.csv` 复制到仓库根目录，或修改脚本中的路径，然后运行：

```bash
python scripts/train_value_net.py
python scripts/export_weights.py
```

`export_weights.py` 会导出 C++ 可直接使用的 `value_net_weights.h`。

## Self-play Evaluation

```bash
python scripts/selfplay_tournament.py
python scripts/analyze_selfplay.py
```

## Notes

- `src/amazons_fusion.cpp` 是最终推荐版本。
- `src/amazons_heuristic.cpp` 和 `src/amazons_neural.cpp` 用于消融对比。
- 本项目中的 Neural MCTS 基于启发式价值函数蒸馏训练，纯神经网络版本不一定优于启发式版本；融合版本用于保留启发式稳定性并引入非线性估值能力。
