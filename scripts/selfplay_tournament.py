import subprocess
import csv
import time
import os
from itertools import combinations


GRIDSIZE = 8
EMPTY = 0
BLACK = 1
WHITE = -1
OBSTACLE = 2

dx = [-1, -1, -1, 0, 0, 1, 1, 1]
dy = [-1, 0, 1, -1, 1, -1, 0, 1]

PROGRAMS = {
    "heuristic": ".\\amazons_heuristic.exe",
    "neural": ".\\amazons_neural.exe",
    "fusion": ".\\amazons_fusion.exe",
}

# 每组方法交换先后手后，各跑多少局

GAMES_PER_SIDE = 10

# 防止极端情况无限对局
MAX_MOVES = 120


def init_board():
    board = [[0 for _ in range(GRIDSIZE)] for _ in range(GRIDSIZE)]

    board[0][(GRIDSIZE - 1) // 3] = BLACK
    board[(GRIDSIZE - 1) // 3][0] = BLACK
    board[GRIDSIZE - 1 - ((GRIDSIZE - 1) // 3)][0] = BLACK
    board[GRIDSIZE - 1][(GRIDSIZE - 1) // 3] = BLACK

    board[0][GRIDSIZE - 1 - ((GRIDSIZE - 1) // 3)] = WHITE
    board[(GRIDSIZE - 1) // 3][GRIDSIZE - 1] = WHITE
    board[GRIDSIZE - 1 - ((GRIDSIZE - 1) // 3)][GRIDSIZE - 1] = WHITE
    board[GRIDSIZE - 1][GRIDSIZE - 1 - ((GRIDSIZE - 1) // 3)] = WHITE

    return board


def in_map(x, y):
    return 0 <= x < GRIDSIZE and 0 <= y < GRIDSIZE


def clear_path(board, x0, y0, x1, y1):
    dx_step = 0 if x1 == x0 else (1 if x1 > x0 else -1)
    dy_step = 0 if y1 == y0 else (1 if y1 > y0 else -1)

    x, y = x0 + dx_step, y0 + dy_step
    while (x, y) != (x1, y1):
        if not in_map(x, y) or board[x][y] != EMPTY:
            return False
        x += dx_step
        y += dy_step

    return True


def is_queen_line(x0, y0, x1, y1):
    return (
        x0 == x1
        or y0 == y1
        or abs(x0 - x1) == abs(y0 - y1)
    )


def is_legal_move(board, move, color):
    if len(move) != 6:
        return False

    x0, y0, x1, y1, x2, y2 = move

    if not all(in_map(x, y) for x, y in [(x0, y0), (x1, y1), (x2, y2)]):
        return False

    if board[x0][y0] != color:
        return False

    if board[x1][y1] != EMPTY:
        return False

    if not is_queen_line(x0, y0, x1, y1):
        return False

    if not clear_path(board, x0, y0, x1, y1):
        return False

    # 模拟棋子移动后再检查射箭
    board[x0][y0] = EMPTY
    board[x1][y1] = color

    ok = True

    if board[x2][y2] != EMPTY:
        ok = False

    if not is_queen_line(x1, y1, x2, y2):
        ok = False

    if ok and not clear_path(board, x1, y1, x2, y2):
        ok = False

    board[x1][y1] = EMPTY
    board[x0][y0] = color

    return ok


def apply_move(board, move, color):
    x0, y0, x1, y1, x2, y2 = move
    board[x0][y0] = EMPTY
    board[x1][y1] = color
    board[x2][y2] = OBSTACLE


def has_legal_move(board, color):
    for x in range(GRIDSIZE):
        for y in range(GRIDSIZE):
            if board[x][y] != color:
                continue

            for d in range(8):
                cx, cy = x, y
                while True:
                    cx += dx[d]
                    cy += dy[d]

                    if not in_map(cx, cy) or board[cx][cy] != EMPTY:
                        break

                    # 只要棋子能移动到一个空格，就一定至少有可能射箭
                    return True

    return False


def build_input_for_bot(color, black_moves, white_moves):
    """
    根据当前执棋方构造 C++ 程序需要的输入。
    black_moves / white_moves 中存储的是已经发生的历史动作。
    """

    lines = []

    if color == BLACK:
        # 当前黑方第 k 手，黑方历史比当前少一手
        turn_id = len(black_moves) + 1
        lines.append(str(turn_id))

        for i in range(turn_id):
            # 黑方第一手之前没有对手动作，用 -1 表示
            if i == 0:
                lines.append("-1 -1 -1 -1 -1 -1")
            else:
                lines.append(" ".join(map(str, white_moves[i - 1])))

            # 除当前轮外，需要补充自己过去动作
            if i < turn_id - 1:
                lines.append(" ".join(map(str, black_moves[i])))

    else:
        # 当前白方第 k 手，此时黑方已经比白方多走一手
        turn_id = len(white_moves) + 1
        lines.append(str(turn_id))

        for i in range(turn_id):
            lines.append(" ".join(map(str, black_moves[i])))

            if i < turn_id - 1:
                lines.append(" ".join(map(str, white_moves[i])))

    return "\n".join(lines) + "\n"


def call_bot(exe, bot_input):
    start = time.time()

    proc = subprocess.run(
        exe,
        input=bot_input,
        text=True,
        capture_output=True,
        timeout=10
    )

    elapsed = time.time() - start

    out = proc.stdout.strip().split()
    if len(out) != 6:
        raise RuntimeError(f"程序输出格式错误: {proc.stdout}, stderr={proc.stderr}")

    move = list(map(int, out))
    return move, elapsed


def play_one_game(black_name, white_name, game_id):
    board = init_board()
    black_moves = []
    white_moves = []

    total_time_black = 0.0
    total_time_white = 0.0

    for move_idx in range(MAX_MOVES):
        # 黑方走
        if not has_legal_move(board, BLACK):
            return {
                "game_id": game_id,
                "black": black_name,
                "white": white_name,
                "winner": white_name,
                "winner_color": "white",
                "reason": "black_no_legal_move",
                "moves": move_idx,
                "black_time": total_time_black,
                "white_time": total_time_white,
            }

        bot_input = build_input_for_bot(BLACK, black_moves, white_moves)
        move, elapsed = call_bot(PROGRAMS[black_name], bot_input)
        total_time_black += elapsed

        if not is_legal_move(board, move, BLACK):
            return {
                "game_id": game_id,
                "black": black_name,
                "white": white_name,
                "winner": white_name,
                "winner_color": "white",
                "reason": f"black_illegal_move_{move}",
                "moves": move_idx,
                "black_time": total_time_black,
                "white_time": total_time_white,
            }

        apply_move(board, move, BLACK)
        black_moves.append(move)

        # 白方走
        if not has_legal_move(board, WHITE):
            return {
                "game_id": game_id,
                "black": black_name,
                "white": white_name,
                "winner": black_name,
                "winner_color": "black",
                "reason": "white_no_legal_move",
                "moves": move_idx + 1,
                "black_time": total_time_black,
                "white_time": total_time_white,
            }

        bot_input = build_input_for_bot(WHITE, black_moves, white_moves)
        move, elapsed = call_bot(PROGRAMS[white_name], bot_input)
        total_time_white += elapsed

        if not is_legal_move(board, move, WHITE):
            return {
                "game_id": game_id,
                "black": black_name,
                "white": white_name,
                "winner": black_name,
                "winner_color": "black",
                "reason": f"white_illegal_move_{move}",
                "moves": move_idx + 1,
                "black_time": total_time_black,
                "white_time": total_time_white,
            }

        apply_move(board, move, WHITE)
        white_moves.append(move)

    return {
        "game_id": game_id,
        "black": black_name,
        "white": white_name,
        "winner": "draw",
        "winner_color": "draw",
        "reason": "max_moves_reached",
        "moves": MAX_MOVES,
        "black_time": total_time_black,
        "white_time": total_time_white,
    }


def run_tournament():
    results = []
    game_id = 1

    names = list(PROGRAMS.keys())

    for a, b in combinations(names, 2):
        for _ in range(GAMES_PER_SIDE):
            print(f"Game {game_id}: {a}(black) vs {b}(white)",flush=True)
            result = play_one_game(a, b, game_id)
            print(result,flush=True)
            results.append(result)
            game_id += 1

        for _ in range(GAMES_PER_SIDE):
            print(f"Game {game_id}: {b}(black) vs {a}(white)",flush=True)
            result = play_one_game(b, a, game_id)
            print(result,flush=True)
            results.append(result)
            game_id += 1

    file_path = "selfplay_results.csv"

    file_exists = os.path.exists(file_path) and os.path.getsize(file_path) > 0

    with open(file_path, "a", newline="", encoding="utf-8-sig") as f:
        writer = csv.DictWriter(f, fieldnames=results[0].keys())

        if not file_exists:
            writer.writeheader()

        writer.writerows(results)

    print("\n全部对局完成，结果已追加保存到 selfplay_results.csv",flush=True)


if __name__ == "__main__":
    run_tournament()