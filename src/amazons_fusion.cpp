#include "value_net_weights.h"
#include<iostream>
#include<algorithm>
#include<ctime>
#include<cmath>
#include<queue>
#include<thread>
#include<cstring>
#include<chrono>
#include <random>
#include <fstream>
std::mt19937 global_rng(2026);

using namespace std;

const double INF = numeric_limits<double>::max();
const int MAXDIST = (int)1e9;
#define GRIDSIZE 8
#define OBSTACLE 2
#define judge_black 0
#define judge_white 1
#define grid_black 1
#define grid_white -1
int currBotColor; // 我所执子颜色（1为黑，-1为白，棋盘状态亦同）
int gridInfo[GRIDSIZE][GRIDSIZE] = { 0 }; // 先x后y，记录棋盘状态
int dx[] = { -1,-1,-1,0,0,1,1,1 };
int dy[] = { -1,0,1,-1,1,-1,0,1 };

// 回合数（我方，全体）
int turnID, nowRound;
// 结果
int startX, startY, resultX, resultY, obstacleX, obstacleY;

// 用于计算棋子的灵活度
int map_m[8][8];
// 估值函数的参数
double t1, t2, p1, p2;
double mobility[2][4];
// KingMove和QueenMove的值
int b_Kmove_value[GRIDSIZE][GRIDSIZE];
int w_Kmove_value[GRIDSIZE][GRIDSIZE];
int b_Qmove_value[GRIDSIZE][GRIDSIZE];
int w_Qmove_value[GRIDSIZE][GRIDSIZE];
// 用于计算mobility
int globeKingMove[8][8][8][8];


// 打印棋盘
inline void printGRID() {
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			//cout << gridInfo[i][j] << ' ';
		}
		//cout << endl;
	}
}
// 判断是否在地图内(通用不关注目前棋盘状态)
inline bool inMap(int x, int y)
{
	if (x < 0 || x >= GRIDSIZE || y < 0 || y >= GRIDSIZE)
		return false;
	return true;
}

// 在坐标处落子，检查是否合法或模拟落子(关注当前棋盘状态)
bool ProcStep(int x0, int y0, int x1, int y1, int x2, int y2, int color, bool check_only)
{
	if ((!inMap(x0, y0)) || (!inMap(x1, y1)) || (!inMap(x2, y2)))
		return false;
	if (gridInfo[x0][y0] != color || gridInfo[x1][y1] != 0)
		return false;
	if ((gridInfo[x2][y2] != 0) && !(x2 == x0 && y2 == y0))
		return false;
	if (!check_only)
	{
		gridInfo[x0][y0] = 0;
		gridInfo[x1][y1] = color;
		gridInfo[x2][y2] = OBSTACLE;
	}
	return true;
}

// Move值计算工具
struct MoveCalTool
{
	int x, y, step;
	inline void SetMoveCalTool(int cx, int cy, int cs) {
		x = cx; y = cy; step = cs;
	}
};
// KingMove至多八中可能
void cal_b_Kmove(int x, int y) {
	MoveCalTool q[70];
	bool vis[8][8];
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			vis[i][j] = false;
		}
	}
	int total = 0;
	int front = 0;
	q[front].SetMoveCalTool(x, y, 0);
	total++;
	while (front < total)
	{
		int cx = q[front].x, cy = q[front].y, cstep = q[front].step;
		// 八个方向
		for (int i = 0; i < 8; i++) {
			int tempx = x + dx[i], tempy = y + dy[i];
			if (!inMap(tempx, tempy) || gridInfo[tempx][tempy] != 0 || vis[tempx][tempy])
				continue;
			vis[tempx][tempy] = true;
			q[total].SetMoveCalTool(tempx, tempy, cstep + 1);
			total++;
		}
		if (cstep < b_Kmove_value[cx][cy]) {
			b_Kmove_value[cx][cy] = cstep;
		}
		globeKingMove[x][y][cx][cy] = cstep;
		front++;
	}
}
void cal_b_Qmove(int x, int y) {
	MoveCalTool q[70];
	bool vis[8][8];
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			vis[i][j] = false;
		}
	}
	int total = 0;
	int front = 0;
	q[front].SetMoveCalTool(x, y, 0);
	total++;


	// 主循环
	while (front < total)
	{
		// 八个移动方向
		for (int i = 0; i < 8; i++) {
			// 每一轮for循环都要初始化
			int cx = q[front].x, cy = q[front].y, cstep = q[front].step;
			while (1)
			{
				cx += dx[i]; cy += dy[i];
				// 若超过地图或者有障碍物说明不能继续走了
				if (!inMap(cx, cy) || gridInfo[cx][cy] != 0)
					break;
				if (vis[cx][cy])
					continue;
				vis[cx][cy] = true;
				q[total].SetMoveCalTool(cx, cy, cstep + 1);
				total++;
			}
		}

		if (q[front].step < b_Qmove_value[q[front].x][q[front].y]) {
			b_Qmove_value[q[front].x][q[front].y] = q[front].step;
		}
		// for循环过后出队
		front++;
	}
}
void cal_w_Kmove(int x, int y) {
	MoveCalTool q[70];
	bool vis[8][8];
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			vis[i][j] = false;
		}
	}
	int total = 0;
	int front = 0;
	q[front].SetMoveCalTool(x, y, 0);
	total++;
	while (front < total)
	{
		int cx = q[front].x, cy = q[front].y, cstep = q[front].step;
		// 八个方向
		for (int i = 0; i < 8; i++) {
			int tempx = x + dx[i], tempy = y + dy[i];
			if (!inMap(tempx, tempy) || gridInfo[tempx][tempy] != 0 || vis[tempx][tempy])
				continue;
			vis[tempx][tempy] = true;
			q[total].SetMoveCalTool(tempx, tempy, cstep + 1);
			total++;
		}
		if (cstep < w_Kmove_value[cx][cy]) {
			w_Kmove_value[cx][cy] = cstep;
		}
		globeKingMove[x][y][cx][cy] = cstep;
		front++;
	}
}
void cal_w_Qmove(int x, int y) {
	MoveCalTool q[70];
	bool vis[8][8];
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			vis[i][j] = false;
		}
	}
	int total = 0;
	int front = 0;
	q[front].SetMoveCalTool(x, y, 0);
	total++;


	// 主循环
	while (front < total)
	{
		// 八个移动方向
		for (int i = 0; i < 8; i++) {
			// 每一轮for循环都要初始化
			int cx = q[front].x, cy = q[front].y, cstep = q[front].step;
			while (1)
			{
				cx += dx[i]; cy += dy[i];
				// 若超过地图或者有障碍物说明不能继续走了
				if (!inMap(cx, cy) || gridInfo[cx][cy] != 0)
					break;
				if (vis[cx][cy])
					continue;
				vis[cx][cy] = true;
				q[total].SetMoveCalTool(cx, cy, cstep + 1);
				total++;
			}
		}

		if (q[front].step < w_Qmove_value[q[front].x][q[front].y]) {
			w_Qmove_value[q[front].x][q[front].y] = q[front].step;
		}
		// for循环过后出队
		front++;
	}
}

// QueenMove方法(1为QueenMove)
inline void cal_t1(double k) {
	t1 = 0;
	//printGRID(state);
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			if (gridInfo[i][j] == 0) {
				double v = 0;
				// 相等
				if (b_Qmove_value[i][j] == w_Qmove_value[i][j]) {
					if (b_Qmove_value[i][j] == MAXDIST)
						v = 0;
					else
						v = k;
				}
				else {
					if (b_Qmove_value[i][j] > w_Qmove_value[i][j])
						v = 1;
					else
						v = -1;
				}
				t1 += v;
			}
		}
	}
	return;
}
// KingMove方法(2为KingMove)
inline void cal_t2(double k) {
	t2 = 0;
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			if (gridInfo[i][j] == 0) {
				double v = 0;
				// 相等
				if (b_Kmove_value[i][j] == w_Kmove_value[i][j]) {
					if (b_Kmove_value[i][j] == MAXDIST)
						v = 0;
					else
						v = k;
				}
				else {
					if (b_Kmove_value[i][j] > w_Kmove_value[i][j])
						v = 1;
					else
						v = -1;
				}
				t2 += v;
			}
		}
	}
	return;
}

inline void cal_p1() {
	p1 = 0;
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			if (gridInfo[i][j] == 0) {
				int d1 = w_Qmove_value[i][j];
				int d2 = b_Qmove_value[i][j];
				double temp1 = 1 / double(2 << d1);
				double temp2 = 1 / double(2 << d2);
				p1 += 2 * (temp1 - temp2);
			}
		}
	}
}

inline void cal_p2() {
	p2 = 0;
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			if (gridInfo[i][j] == 0) {
				int d1 = w_Kmove_value[i][j];
				int d2 = b_Kmove_value[i][j];
				p2 += min(double(1), max(double(-1), double(d2 - d1) / 6));
			}
		}
	}
}

inline void cal_map_m() {
	// 初始化
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			map_m[i][j] = 0;
		}
	}
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			if (gridInfo[i][j] == 0) {
				for (int k = 0; k < 8; k++) {
					int tmpx = i + dx[k];
					int tmpy = j + dy[k];
					if (!inMap(tmpx, tmpy))
						continue;
					if (gridInfo[tmpx][tmpy] == 0)
						map_m[i][j]++;
				}
			}
		}
	}
}

inline void cal_mobility(int x, int y, int cnt, int color) {
	int co = 0;
	if (color == 1)
		co = 1;
	bool vis[8][8];
	for (int i = 0; i < 8; i++)
		for (int j = 0; j < 8; j++)
			vis[i][j] = false;

	double sum = 0;
	// 求皇后移动可以到达的集合
	for (int i = 0; i < 8; i++) {
		int tempx = x;
		int tempy = y;
		while (1)
		{
			tempx = tempx + dx[i];
			tempy = tempy + dy[i];
			if (!inMap(tempx, tempy))
				break;
			if (gridInfo[tempx][tempy] != 0)
				break;
			vis[tempx][tempy] = true;

		}
	}
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			if (vis[i][j]) {
				if (globeKingMove[x][y][i][j] == -1)
					continue;
				sum += map_m[i][j] / double(globeKingMove[x][y][i][j]);
			}
		}
	}
	mobility[co][cnt] = sum;
}

struct ActionMove
{
	int startX, startY, resultX, resultY;
	inline void setAction(int sx, int sy, int rx, int ry) {
		startX = sx; startY = sy; resultX = rx; resultY = ry;
	}
};

struct ActionArr
{
	int obstacleX, obstacleY;
	inline void setAction(int ox, int oy) {
		obstacleX = ox; obstacleY = oy;
	}
};

struct Position
{
	int p[2][8];//0为白棋，1为黑棋
	Position() {
		int cntw = 0, cntb = 0;
		for (int i = 0; i < GRIDSIZE; i++) {
			for (int j = 0; j < GRIDSIZE; j++) {

				if (gridInfo[i][j] == 0 || gridInfo[i][j] == 2)continue;
				// 白棋
				if (gridInfo[i][j] == -1) {
					p[0][cntw * 2] = i;
					p[0][cntw * 2 + 1] = j;
					cntw++;
				}
				// 黑棋
				else {
					p[1][cntb * 2] = i;
					p[1][cntb * 2 + 1] = j;
					cntb++;
				}
				if (cntb + cntw == 8)break;
			}

		}
	}
};

struct Position_single
{
	int color;
	int p[8];
	Position_single(int co) {
		if (co != 1 && co != -1) {
			//cout << "Position_single:color is wrong." << endl;
			return;
		}
		color = co;
		int cnt = 0;
		for (int i = 0; i < 8; i++) {
			for (int j = 0; j < 8; j++) {
				if (gridInfo[i][j] == co) {
					p[cnt * 2] = i;
					p[cnt * 2 + 1] = j;
					cnt++;
					if (cnt == 4)
						return;
				}
			}
		}
	}
};

// 移动
void doActionMove(ActionMove* act_m, int color) {
	if (act_m == nullptr)
		return;
	gridInfo[act_m->startX][act_m->startY] = 0;
	gridInfo[act_m->resultX][act_m->resultY] = color;
	return;
}

// 射箭
void doActionArr(ActionArr* act_a) {
	if (act_a == nullptr)
		return;
	gridInfo[act_a->obstacleX][act_a->obstacleY] = 2;
	return;
}

void recover(ActionMove* act_m, int color) {
	gridInfo[act_m->resultX][act_m->resultY] = 0;
	gridInfo[act_m->startX][act_m->startY] = color;
	return;
}

void recover(ActionArr* act_a) {
	gridInfo[act_a->obstacleX][act_a->obstacleY] = 0;
	return;
}
inline double relu(double x) {
    return x > 0 ? x : 0;
}

inline double neural_evaluation_cpp(
    double round,
    double color,
    double t1,
    double t2,
    double p1,
    double p2,
    double dm
) {
    double x[7] = { round, color, t1, t2, p1, p2, dm };

    // 标准化，必须和 Python 训练时一致
    for (int i = 0; i < 7; i++) {
        x[i] = (x[i] - NN_MEAN[i]) / NN_SCALE[i];
    }

    // 第一层：7 -> 32
    double h1[32];
    for (int i = 0; i < 32; i++) {
        double sum = B1[i];
        for (int j = 0; j < 7; j++) {
            sum += W1[i * 7 + j] * x[j];
        }
        h1[i] = relu(sum);
    }

    // 第二层：32 -> 16
    double h2[16];
    for (int i = 0; i < 16; i++) {
        double sum = B2[i];
        for (int j = 0; j < 32; j++) {
            sum += W2[i * 32 + j] * h1[j];
        }
        h2[i] = relu(sum);
    }

    // 输出层：16 -> 1
    double out = B3[0];
    for (int j = 0; j < 16; j++) {
        out += W3[j] * h2[j];
    }

    // tanh
    double y = tanh(out);

    // 还原到原始 score 尺度
    return y * SCORE_SCALE;
}
struct Node
{
	int color;//当前要下棋子的颜色
	Node* parent;//父节点
	Node* children[120];//子节点
	int childCnt;//儿子个数
	int actionCnt;//动作的个数(-1表示没有获取过动作)
	int n;//被访问次数
	double vals;//总价值
	bool isArrow;//是射箭节点吗
	int curRound;//当前的回合数
	ActionMove nextMove[120];
	ActionArr nextArr[28];
	int beforeAction[4];//之前动作
	inline Node(int cround, int color_now, bool is_arr, Node* p = nullptr, ActionMove* act_m = nullptr, ActionArr* act_a = nullptr) {
		curRound = cround; color = color_now; isArrow = is_arr; parent = p; childCnt = 0; n = 0; vals = 0, actionCnt = -1;
		memset(beforeAction, -1, sizeof(beforeAction));

		if (isArrow && act_m) {
			beforeAction[0] = act_m->startX;
			beforeAction[1] = act_m->startY;
			beforeAction[2] = act_m->resultX;
			beforeAction[3] = act_m->resultY;
		}
		else if ((!isArrow) && act_a) {
			beforeAction[0] = act_a->obstacleX;
			beforeAction[1] = act_a->obstacleY;
		}
	}
	inline void getActionMove() {
		if (actionCnt != -1)
			return;
		actionCnt = 0;
		Position_single p(color);
		for (int cnt = 0; cnt < 4; cnt++) {
			int sx = p.p[cnt * 2], sy = p.p[cnt * 2 + 1];
			for (int i = 0; i < 8; i++) {
				int cx = sx, cy = sy;
				while (true) {
					cx += dx[i]; cy += dy[i];
					if (!inMap(cx, cy) || gridInfo[cx][cy] != 0)
						break;
					nextMove[actionCnt++].setAction(sx, sy, cx, cy);
				}
			}
		}
		std::shuffle(nextMove, nextMove + actionCnt, global_rng);
	}

	inline void getActionArrow() {
		if (actionCnt != -1)
			return;
		actionCnt = 0;
		int rx = beforeAction[2], ry = beforeAction[3];
		for (int i = 0; i < 8; i++) {
			int cx = rx, cy = ry;
			while (true) {
				cx += dx[i]; cy += dy[i];
				if (!inMap(cx, cy) || gridInfo[cx][cy] != 0)
					break;
				nextArr[actionCnt++].setAction(cx, cy);
			}
		}
		std::shuffle(nextArr, nextArr + actionCnt, global_rng);
	}
	inline double evaluation() {
		// 设置k值
		double k = -0.1;

		// 参数表
		double k1 = 0.30, k2 = 0.25, k3 = 0.20, k4 = 0.20, k5 = 0.05;
		if (curRound <= 20) {
			k1 = 0.14; k2 = 0.37; k3 = 0.13; k4 = 0.13; k5 = 0.20;
		}
		if (curRound >= 50) {
			k1 = 0.80; k2 = 0.10; k3 = 0.05; k4 = 0.05; k5 = 0.0;
		}
		if (currBotColor == 1) {
			k1 *= -1; k2 *= -1; k3 *= -1; k4 *= -1; k5 *= -1;
		}

		// 初始化值矩阵
		for (int i = 0; i < 8; ++i) {
			for (int j = 0; j < 8; ++j) {
				b_Kmove_value[i][j] = b_Qmove_value[i][j] = MAXDIST;
				w_Kmove_value[i][j] = w_Qmove_value[i][j] = MAXDIST;
			}
		}
		memset(globeKingMove, -1, sizeof(globeKingMove));

		Position position;
		// ↓ 串行计算替代12线程
		for (int cnt = 0; cnt < 4; cnt++) {
			int wx = position.p[0][cnt * 2];
			int wy = position.p[0][cnt * 2 + 1];
			int bx = position.p[1][cnt * 2];
			int by = position.p[1][cnt * 2 + 1];

			cal_b_Kmove(bx, by);
			cal_b_Qmove(bx, by);
			cal_w_Kmove(wx, wy);
			cal_w_Qmove(wx, wy);
		}

		cal_map_m();
		for (int cnt = 0; cnt < 4; cnt++) {
			cal_mobility(position.p[0][cnt * 2], position.p[0][cnt * 2 + 1], cnt, -1);
			cal_mobility(position.p[1][cnt * 2], position.p[1][cnt * 2 + 1], cnt, 1);
		}
		cal_t1(k);
		cal_t2(k);
		cal_p1();
		cal_p2();

		double wm = 0, bm = 0;
		for (int i = 0; i < 4; i++) {
			wm += mobility[0][i];
			bm += mobility[1][i];
		}

		double dm = wm - bm;
double heuristicScore = k1 * t1 + k2 * t2 + k3 * p1 + k4 * p2 + k5 * dm;

double neuralScore = neural_evaluation_cpp(
    curRound,
    currBotColor,
    t1,
    t2,
    p1,
    p2,
    dm
);

// Fusion evaluation: combine handcrafted heuristic and neural value estimation.
double finalScore = 0.7 * heuristicScore + 0.3 * neuralScore;
return finalScore;
	}
};

void delTree(Node*& root) {
	if (root == nullptr)
		return;
	for (int i = 0; i < root->childCnt; i++) {
		delTree(root->children[i]);
	}
	delete root;
	root = nullptr;
	return;
}

inline Node* bestChild(Node* v) {
	Node* bestc = v;
	double MaxMark = -INF;
	if (v->isArrow) {
		ActionArr act;
		act.setAction(-1, -1);
		for (int i = 0; i < v->childCnt; i++) {
			Node* temp = v->children[i];
			double ucb = temp->vals / temp->n + sqrt((2 * log(v->n)) / temp->n);
			if (ucb > MaxMark) {
				bestc = temp;
				MaxMark = ucb;
				act.setAction(temp->beforeAction[0], temp->beforeAction[1]);
			}
		}
		doActionArr(&act);
	}
	else {
		ActionMove act;
		act.setAction(-1, -1, -1, -1);
		for (int i = 0; i < v->childCnt; i++) {
			Node* temp = v->children[i];
			double ucb = temp->vals / temp->n + sqrt((2 * log(v->n)) / temp->n);
			if (ucb > MaxMark) {
				bestc = temp;
				MaxMark = ucb;
				act.setAction(temp->beforeAction[0], temp->beforeAction[1], temp->beforeAction[2], temp->beforeAction[3]);
			}
		}
		doActionMove(&act, v->color);
	}

	return bestc;
}

inline Node* Selection(Node* root) {
	Node* v = root;

	while (1)
	{
		// 若是射箭节点
		if (v->isArrow) {
			if (v->actionCnt == -1)
				v->getActionArrow();
			if (v->childCnt < v->actionCnt)
				return v;
		}
		// 移动节点
		else
		{
			if (v->actionCnt == -1)
				v->getActionMove();
			// 到达终点
			if (v->actionCnt == 0)
				break;
			if (v->childCnt < v->actionCnt)
				return v;
		}

		v = bestChild(v);
	}
	return v;
}

inline Node* Expansion(Node* root) {
	Node* ch = root;
	// 若是射箭节点(一定能射箭)
	if (root->isArrow) {
		int color = -1;
		if (root->color == -1)
			color = 1;
		ActionArr* act = &(root->nextArr[root->childCnt]);
		root->children[root->childCnt] = new Node((root->curRound) + 1, color, false, root, nullptr, act);
		doActionArr(act);
		ch = root->children[root->childCnt];
		root->childCnt++;
	}
	// 移动节点
	else {
		if (root->childCnt == root->actionCnt)
			return ch;
		ActionMove* act = &(root->nextMove[root->childCnt]);
		root->children[root->childCnt] = new Node(root->curRound, root->color, true, root, act, nullptr);
		doActionMove(act, root->color);
		ch = root->children[root->childCnt];
		root->childCnt++;
	}
	return ch;
}

inline void Rollout(Node* s, int depth, double& sum) {
	if (s->isArrow) s->getActionArrow();
	else s->getActionMove();

	Node cur = *s;
	int depthnow = depth;

	while (depthnow-- > 0) {
		if (cur.isArrow) {
			cur.getActionArrow();
			if (cur.actionCnt == 0) break;

			ActionArr* act = &cur.nextArr[0];
			doActionArr(act);

			int nextColor = -cur.color;
			cur = Node(cur.curRound + 1, nextColor, false, nullptr);
		}
		else {
			cur.getActionMove();
			if (cur.actionCnt == 0) break;

			ActionMove* act = &cur.nextMove[0];
			doActionMove(act, cur.color);

			cur = Node(cur.curRound, cur.color, true, nullptr);
		}
	}

	sum += cur.evaluation();
}
inline double Simulation(Node* s) {
	double sum = 0;
	if (s->isArrow) {
		Rollout(s, 5, sum);
	}
	else {
		Rollout(s, 4, sum);
	}
	return sum;
}


inline void Backup(Node* s, double value) {
	Node* cur = s;
	while (cur != nullptr)
	{
		cur->n += 1;
		cur->vals += value;
		cur = cur->parent;
	}
	return;
}

inline void copyGrid(int orginGrid[8][8]) {
	for (int i = 0; i < 8; i++)
		for (int j = 0; j < 8; j++)
			orginGrid[i][j] = gridInfo[i][j];
}

inline void recoverGrid(int orginGrid[8][8]) {
	for (int i = 0; i < 8; i++)
		for (int j = 0; j < 8; j++)
			gridInfo[i][j] = orginGrid[i][j];
}

inline void greedyActionArr(Node* v) {
	double maxVal = -INF;
	// cout << "greedyActionArr is running" << endl;
	v->getActionArrow();
	int color = -1;
	if (v->color == -1)
		color = 1;
	for (int i = 0; i < v->actionCnt; i++) {
		ActionArr* act = &v->nextArr[i];
		v->children[i] = new Node(v->curRound + 1, color, false, v, nullptr, act);
		v->childCnt++;
		doActionArr(act);
		double nowVal = v->children[i]->evaluation();
		if (nowVal > maxVal) {
			maxVal = nowVal;
			obstacleX = act->obstacleX;
			obstacleY = act->obstacleY;
		}
		recover(act);
	}
}

inline void MCTS() {

	auto start = chrono::high_resolution_clock::now();
	auto end = start;
	auto duration = chrono::duration_cast<chrono::microseconds>(end - start);
	int threshold = 950000;
	if (turnID == 1)
		threshold = 1950000;

	Node* root = new Node(nowRound, currBotColor, false, nullptr);

	int orginGrid[8][8];
	copyGrid(orginGrid);
	int cnt = 0;
	while (duration.count() < threshold)
	{
		// 还原现场
		recoverGrid(orginGrid);
		Node* v1 = Selection(root);
		Node* v2 = Expansion(v1);
		double delter = Simulation(v2);
		Backup(v2, delter);
		end = chrono::high_resolution_clock::now();
		duration = chrono::duration_cast<chrono::microseconds>(end - start);
		cnt++;
	}
	//cout << "总循环次数：" << cnt << endl;
	double maxAvgVals = -INF; int maxCnt = 0;
	Node* bestCh = root;
	for (int i = 0; i < root->childCnt; i++) {
		Node* temp = root->children[i];
		double tempAvgVals = temp->vals / temp->n;
		if (tempAvgVals > maxAvgVals) {
			maxAvgVals = tempAvgVals;
			maxCnt = temp->n;
			bestCh = temp;
			startX = bestCh->beforeAction[0];
			startY = bestCh->beforeAction[1];
			resultX = bestCh->beforeAction[2];
			resultY = bestCh->beforeAction[3];
		}
		else if (tempAvgVals == maxAvgVals && temp->n > maxCnt) {
			maxCnt = temp->n;
			bestCh = temp;
			startX = bestCh->beforeAction[0];
			startY = bestCh->beforeAction[1];
			resultX = bestCh->beforeAction[2];
			resultY = bestCh->beforeAction[3];
		}
	}
	// 若没有儿子则贪心的找到这个射箭动作
	if (bestCh->childCnt == 0) {
		greedyActionArr(bestCh);
	}
	else {
		maxAvgVals = -INF; maxCnt = 0;
		Node* bestChCh = bestCh;
		for (int i = 0; i < bestCh->childCnt; i++) {
			Node* temp = bestCh->children[i];
			double tempAvgVals = temp->vals / temp->n;
			if (tempAvgVals > maxAvgVals) {
				maxAvgVals = tempAvgVals;
				maxCnt = temp->n;
				bestChCh = temp;
				obstacleX = bestChCh->beforeAction[0];
				obstacleY = bestChCh->beforeAction[1];
			}
			else if (tempAvgVals == maxAvgVals && temp->n > maxCnt) {
				maxCnt = temp->n;
				bestChCh = temp;
				obstacleX = bestChCh->beforeAction[0];
				obstacleY = bestChCh->beforeAction[1];
			}
		}
	}

	delTree(root);

	//cout <<"总运行时间：" <<duration.count()<<"毫秒" << endl;
	return;
}

int main() {
	// 加速输入

	istream::sync_with_stdio(false);

	int x0, y0, x1, y1, x2, y2;

	// 初始化棋盘
	gridInfo[0][(GRIDSIZE - 1) / 3] = gridInfo[(GRIDSIZE - 1) / 3][0]
		= gridInfo[GRIDSIZE - 1 - ((GRIDSIZE - 1) / 3)][0]
		= gridInfo[GRIDSIZE - 1][(GRIDSIZE - 1) / 3] = grid_black;
	gridInfo[0][GRIDSIZE - 1 - ((GRIDSIZE - 1) / 3)] = gridInfo[(GRIDSIZE - 1) / 3][GRIDSIZE - 1]
		= gridInfo[GRIDSIZE - 1 - ((GRIDSIZE - 1) / 3)][GRIDSIZE - 1]
		= gridInfo[GRIDSIZE - 1][GRIDSIZE - 1 - ((GRIDSIZE - 1) / 3)] = grid_white;



	cin >> turnID;
	nowRound = turnID * 2;
	// 读入到当前回合为止，自己和对手的所有行动，从而把局面恢复到当前回合
	currBotColor = grid_white; // 先假设自己是白方
	for (int i = 0; i < turnID; i++)
	{
		// 根据这些输入输出逐渐恢复状态到当前回合

		// 首先是对手行动
		cin >> x0 >> y0 >> x1 >> y1 >> x2 >> y2;
		if (x0 == -1) {
			currBotColor = grid_black; // 第一回合收到坐标是-1, -1，说明我是黑方
			nowRound -= 1;
		}
		else
			ProcStep(x0, y0, x1, y1, x2, y2, -currBotColor, false); // 模拟对方落子

		// 然后是自己当时的行动
		// 对手行动总比自己行动多一个
		if (i < turnID - 1)
		{
			cin >> x0 >> y0 >> x1 >> y1 >> x2 >> y2;
			if (x0 >= 0)
				ProcStep(x0, y0, x1, y1, x2, y2, currBotColor, false); // 模拟己方落子
		}
	}

	// 做出决策（你只需修改以下部分）


	MCTS();



	// 决策结束，输出结果（你只需修改以上部分）
	cout << startX << ' ' << startY << ' ' << resultX << ' ' << resultY << ' ' << obstacleX << ' ' << obstacleY << endl;
	return 0;

}