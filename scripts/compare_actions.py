import subprocess
import time
import csv

programs = {
    "heuristic": ".\\amazons_heuristic.exe",
    "neural": ".\\amazons_neural.exe",
    "fusion": ".\\amazons_fusion.exe"
}

# 第一回合测试输入
test_input = "1 -1 -1 -1 -1 -1 -1\n"

results = []

for i in range(20):
    row = {"case": i + 1}

    for name, exe in programs.items():
        start = time.time()
        proc = subprocess.run(
            exe,
            input=test_input,
            text=True,
            capture_output=True
        )
        end = time.time()

        action = proc.stdout.strip()
        row[name + "_action"] = action
        row[name + "_time"] = round(end - start, 4)

    row["heuristic_vs_neural_same"] = row["heuristic_action"] == row["neural_action"]
    row["heuristic_vs_fusion_same"] = row["heuristic_action"] == row["fusion_action"]
    row["neural_vs_fusion_same"] = row["neural_action"] == row["fusion_action"]

    results.append(row)

with open("compare_actions_result.csv", "w", newline="", encoding="utf-8-sig") as f:
    writer = csv.DictWriter(f, fieldnames=results[0].keys())
    writer.writeheader()
    writer.writerows(results)

print("对比完成，结果已保存到 compare_actions_result.csv")

for r in results[:5]:
    print(r)