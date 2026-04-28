import pandas as pd

df = pd.read_csv("compare_actions_result.csv")

print("样本数：", len(df))

print("\n平均决策时间：")
print("heuristic:", df["heuristic_time"].mean())
print("neural:", df["neural_time"].mean())
print("fusion:", df["fusion_time"].mean())

print("\n动作相同率：")
print("heuristic vs neural:", df["heuristic_vs_neural_same"].mean())
print("heuristic vs fusion:", df["heuristic_vs_fusion_same"].mean())
print("neural vs fusion:", df["neural_vs_fusion_same"].mean())

print("\n动作不同率：")
print("heuristic vs neural:", 1 - df["heuristic_vs_neural_same"].mean())
print("heuristic vs fusion:", 1 - df["heuristic_vs_fusion_same"].mean())
print("neural vs fusion:", 1 - df["neural_vs_fusion_same"].mean())