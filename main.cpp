#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
using namespace std;

struct Pos { int r, c; }; // 位置（0基）

// 栈帧：描述当前所在格子的回溯状态
struct Frame {
    Pos pos;                 // 当前位置（0基）
    int nextX;             // 下一个候选的下标
    vector<Pos> moves;       // 候选走法列表（简单按固定8方向顺序）
};

// 马走日的8个方向增量
static const int DR[8] = { 2, 2, 1, 1, -1, -1, -2, -2 };
static const int DC[8] = { 1, -1, 2, -2, 2, -2, 1, -1 };

static bool inBounds(int r, int c, int H, int W) {
    return r >= 0 && r < H && c >= 0 && c < W;
}

// 线性化坐标
static int x(int r, int c, int W) { return r * W + c; }

// 计算当前位置的可走下一步数量（在界且未访问）
static int accessibleTarget(int r, int c, int H, int W, const vector<int>& visitedPos) {
    int d = 0;
    for (int k = 0; k < 8; ++k) {
        int new_r = r + DR[k], new_c = c + DC[k];
        if (inBounds(new_r, new_c, H, W) && !visitedPos[x(new_r, new_c, W)]) {
            d++;
        }
    }
    return d;
}

// 生成当前位置的候选走法：出度少优先
static vector<Pos> genMoves(int r, int c, int H, int W, const vector<int>& vis) {
    struct Cand { Pos p; int d; };
    vector<Cand> candidates; candidates.reserve(8);//因为一个位置最多有八个目标点，所以这里预设容量为8
    for (int k = 0; k < 8; ++k) {
        int new_r = r + DR[k], new_c = c + DC[k];
        if (inBounds(new_r, new_c, H, W) && !vis[x(new_r, new_c, W)]) {
            candidates.push_back({ Pos{new_r, new_c}, accessibleTarget(new_r, new_c, H, W, vis) });//将新的候选走法加入到候选列表
        }
    }
    sort(candidates.begin(), candidates.end(), [](const Cand& a, const Cand& b){ return a.d < b.d; });//根据出度从小到大排序
    vector<Pos> moves; moves.reserve(candidates.size());
    // 只提取候选走法的目标位置，组成 moves 列表
    for (const auto& cand  : candidates) {
        moves.push_back(cand.p);
    }
    return moves;
}

// 显式栈的迭代回溯：找到一条覆盖全部格子的路径则返回 true
static bool solveOneStart(int H, int W, Pos s0, vector<int>& outPath) {
    const int N = H * W;
    vector<int> visitedPos(N, 0);      // 访问标记：0未访问，1已访问
    vector<int> path; path.reserve(N); // 路径（保存线性索引 r*W+c）
    vector<Frame> st; st.reserve(N);   // 显式“栈”

    // 压入起点
    visitedPos[x(s0.r, s0.c, W)] = 1;
    path.push_back(x(s0.r, s0.c, W));
    //为“新位置”创建一个新的栈帧，并计算它的候选走法（genMoves 内部会用 inBounds/visitedPos 过滤）
    Frame f{ s0, 0, {} };
    f.moves = genMoves(s0.r, s0.c, H, W, visitedPos); // genMoves 会对 8 个“马走日”方向尝试生成新坐标，并用 accessibleTarget 计算出度以排序
    st.push_back(f);

    while (!st.empty()) {
        // 说明：st 是“显式栈”，栈非空表示仍有“当前状态”需要处理；栈顶 st.back() 是“当前格子”的状态。
        // path 保存已走过的路径（线性索引 r*W+c），其长度等于已访问的步数。
        if ((int)path.size() == N) { // 若路径长度等于棋盘总格数 N=H*W，说明所有格子都恰好访问一次
            outPath = path;          // 将找到的完整路径拷贝给输出参数 outPath，供外部打印/使用
            return true;             // 返回 true 表示“从该起点找到了一个解”
        }

        Frame &top = st.back();      // 取栈顶帧（引用），表示“当前所处格子”的状态：包含当前坐标、候选走法 moves、下一候选下标 nextX

        if (top.nextX >= (int)top.moves.size()) {
            // 若当前格子的候选 move 已全部尝试完（nextX 越界），说明这条分支走不通，需要回溯到上一步
            // 撤销当前格子的“已访问”标记
            visitedPos[x(top.pos.r, top.pos.c, W)] = 0;  // idx(r,c,W) 将二维坐标转为线性索引（r*W+c），用于访问 visitedPos 数组
            //从路径末尾移除当前格子的索引
            path.pop_back();
            //弹出当前栈帧，退回到上一个栈帧（也就是上一个格子）
            st.pop_back();
            //让“新的栈顶”（上一格）的 nextIdx++，表示“换下一个候选再试”（如果还有候选的话）
            if (!st.empty()) st.back().nextX++;
            continue;                 // 继续下一轮 while，处理回到的上一层状态
        }

        // 尚有候选可试：取出当前要尝试的候选走法（目标格）
        Pos new_p = top.moves[top.nextX]; // new_p 是下一步要去的“新位置”（0基坐标）
        // 保护性判断
        if (visitedPos[x(new_p.r, new_p.c, W)]) {
            top.nextX++;            // 该候选作废，尝试下一个
            continue;
        }
        // 真正“前进一步”：
        // 1) 标记新位置为已访问
        visitedPos[x(new_p.r, new_p.c, W)] = 1;
        // 2) 将新位置的线性索引加入路径（用于最后打印步数矩阵）
        path.push_back(x(new_p.r, new_p.c, W));
        // 3) 为“新位置”创建一个新的栈帧，并计算它的候选走法（genMoves 内部会用 inBounds/visitedPos 过滤）
        Frame new_f{ new_p, 0, {} };
        new_f.moves = genMoves(new_p.r, new_p.c, H, W, visitedPos); // genMoves 会对 8 个“马走日”方向尝试生成新坐标，并用 accessibleTarget 计算出度以排序
        // 4) 将新帧压栈，使之成为新的“当前状态”
        st.push_back(new_f);
    }

    return false; // 若退出循环，说明本起点无解
}

// 打印步数矩阵（第k步显示为k，起点为1）。
static void printBoard(const vector<int>& path, int H, int W) {
    // 说明：path 存的是线性索引（r*W+c）。我们先构建一个 H*W 的整型矩阵 board，
    // 其中 board[idx(r,c,W)] = 第几步到达该格（未走到则为 0）。
    if (path.empty()) return;
    vector<int> board(H * W, 0);
    for (int i = 0; i < (int)path.size(); i++) {
        board[path[i]] = i + 1; // 第 i 个访问到的格子，步数为 i+1（从1开始）
    }
    for (int r = 0; r < H; r++) {
        for (int c = 0; c < W; c++) {
            cout << board[x(r,c,W)] << (c + 1 == W ? '\n' : ' '); // 按行输出，每行 W 个数字
        }
    }
}

int main() {
    // 默认中国象棋棋盘大小：10行×9列
    int H = 10, W = 9;
    cout << "棋盘大小(行 列)，直接回车使用默认(10 9): " << flush;
    string line; getline(cin, line);
    if (!line.empty()) {
        istringstream iss(line);
        int hIn, wIn; if (iss >> hIn >> wIn) { H = hIn; W = wIn; }
    }

    // 起点（1基）
    cout << "请输入起点(行 列，1基)：" << flush;
    string line2; getline(cin, line2);
    while (line2.empty()) { // 若上一步读取了换行，这里再读一次
        getline(cin, line2);
    }
    long long r1 = -1, c1 = -1; {
        istringstream iss(line2);
        iss >> r1 >> c1;
    }
    if (r1 < 1 || r1 > H || c1 < 1 || c1 > W) {
        cout << "起点越界" << '\n';
        return 0;
    }
    Pos s0{ (int)(r1 - 1), (int)(c1 - 1) }; // 转0基

    vector<int> path;
    bool ok = solveOneStart(H, W, s0, path);
    if (ok) {
        cout << "起点(" << r1 << "," << c1 << ")找到解：" << '\n';
        printBoard(path, H, W);
    } else {
        cout << "起点(" << r1 << "," << c1 << ")无解。" << '\n';
    }
    return 0;
}
