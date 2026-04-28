import pandas as pd

df = pd.read_csv("selfplay_results.csv")

methods = sorted(set(df["black"]).union(set(df["white"])))

print("总对局数：", len(df))
print()

for m in methods:
    played = df[(df["black"] == m) | (df["white"] == m)]
    won = played[played["winner"] == m]
    win_rate = len(won) / len(played) if len(played) else 0

    black_games = df[df["black"] == m]
    black_wins = black_games[black_games["winner"] == m]

    white_games = df[df["white"] == m]
    white_wins = white_games[white_games["winner"] == m]

    print(f"{m}:")
    print(f"  总场次: {len(played)}")
    print(f"  总胜场: {len(won)}")
    print(f"  总胜率: {win_rate:.2%}")
    print(f"  黑方胜率: {len(black_wins) / len(black_games):.2%}" if len(black_games) else "  黑方胜率: N/A")
    print(f"  白方胜率: {len(white_wins) / len(white_games):.2%}" if len(white_games) else "  白方胜率: N/A")
    print()

print("两两对战统计：")
pairs = {}

for _, row in df.iterrows():
    a, b = row["black"], row["white"]
    key = tuple(sorted([a, b]))
    if key not in pairs:
        pairs[key] = {key[0]: 0, key[1]: 0, "draw": 0, "total": 0}

    pairs[key]["total"] += 1
    if row["winner"] in pairs[key]:
        pairs[key][row["winner"]] += 1
    else:
        pairs[key]["draw"] += 1

for key, stat in pairs.items():
    a, b = key
    total = stat["total"]
    print(f"{a} vs {b}:")
    print(f"  {a}: {stat[a]} / {total} = {stat[a] / total:.2%}")
    print(f"  {b}: {stat[b]} / {total} = {stat[b] / total:.2%}")
    print(f"  draw: {stat['draw']} / {total} = {stat['draw'] / total:.2%}")
    print()