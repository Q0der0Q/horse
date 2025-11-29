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
    vector<Pos> moves;       // 候选走法列表
};

// 马走日的8个方向增量
static const int DR[8] = { 2, 2, 1, 1, -1, -1, -2, -2 };
static const int DC[8] = { 1, -1, 2, -2, 2, -2, 1, -1 };

static bool inBounds(int r, int c, int H, int W) {
    return r >= 0 && r < H && c >= 0 && c < W;
}

// 线性化坐标
static int x(int r, int c, int W) { return r * W + c; }

// 字符串处理和输入校验工具，限制输入为正整数且无多余字符，防止奇怪字符
static inline std::string trimStr(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) ++a;
    while (b > a && isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

static bool isDigitsOnly(const std::string& s) {
    if (s.empty()) return false;
    for (char ch : s) {
        if (ch < '0' || ch > '9') return false; // 只接受数字
    }
    return true;
}

static bool parseTwoPositiveInts(const std::string& line, int& a, int& b, int maxLimit = 100) {
    std::string t = trimStr(line);
    std::istringstream iss(t);
    std::string s1, s2, extra;
    if (!(iss >> s1 >> s2)) return false; // 必须有且只有两个 token
    if (iss >> extra) return false;       // 不能有多余内容
    if (!isDigitsOnly(s1) || !isDigitsOnly(s2)) return false; // 含有奇怪字符或负号、小数点等
    try {
        long long aa = std::stoll(s1);
        long long bb = std::stoll(s2);
        if (aa < 1 || bb < 1 || aa > maxLimit || bb > maxLimit) return false;
        a = (int)aa; b = (int)bb;
        return true;
    } catch (...) {
        return false;
    }
}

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

// 生成当前位置的候选走法：可选目标少优先
static vector<Pos> genMoves(int r, int c, int H, int W, const vector<int>& vis) {
    struct Cand { Pos p; int d; };
    vector<Cand> candidates; candidates.reserve(8);//因为一个位置最多有八个目标点，所以这里预设容量为8
    for (int k = 0; k < 8; k++) {
        int new_r = r + DR[k], new_c = c + DC[k];
        if (inBounds(new_r, new_c, H, W) && !vis[x(new_r, new_c, W)]) {
            candidates.push_back({ Pos{new_r, new_c}, accessibleTarget(new_r, new_c, H, W, vis) });//将新的候选走法加入到候选列表
        }
    }
    sort(candidates.begin(), candidates.end(), [](const Cand& a, const Cand& b){ return a.d < b.d; });//根据可选目标从少到多排序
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
    vector<int> visitedPos(N, 0);      // 走过标记：0未走过，1已走过
    vector<int> path; path.reserve(N); // 路径（保存线性索引 r*W+c）
    vector<Frame> st; st.reserve(N);   // 显式“栈”

    // 压入起点
    visitedPos[x(s0.r, s0.c, W)] = 1;
    path.push_back(x(s0.r, s0.c, W));
    Frame f{ s0, 0, {} };//为“新位置”创建一个新的栈帧，并计算它的候选走法（genMoves 内部会用 inBounds/visitedPos 过滤）
    f.moves = genMoves(s0.r, s0.c, H, W, visitedPos); // genMoves 会对 8 个“马走日”方向尝试生成新坐标，并用 accessibleTarget 计算可选目标以排序
    st.push_back(f);

    while (!st.empty()) {
        if ((int)path.size() == N) { // 若路径长度等于棋盘总格数 N=H*W，说明所有格子都恰好访问一次
            outPath = path;          // 将找到的完整路径拷贝给输出参数 outPath，供外部打印/使用
            return true;             // 返回 true 表示“从该起点找到了一个解”
        }

        Frame &top = st.back();      // 取栈顶帧（引用），表示“当前所处格子”的状态：包含当前坐标、候选走法 moves、下一候选下标 nextX

        if (top.nextX >= (int)top.moves.size()) {
            //回溯到上一步
            // 撤销当前格子的“已走过”标记
            visitedPos[x(top.pos.r, top.pos.c, W)] = 0;  // x(r,c,W) 将二维坐标转为线性索引（r*W+c），用于访问 visitedPos 数组
            //从路径末尾移除当前格子的索引
            path.pop_back();
            //弹出当前栈帧，退回到上一个栈帧（也就是上一个格子）
            st.pop_back();
            //让“新的栈顶”（上一格）的 nextX++，表示“换下一个候选再试”（如果还有候选的话）
            if (!st.empty()) st.back().nextX++;
            continue;                 // 继续下一轮 while，处理回到的上一层状态
        }

        // 取出当前要尝试的候选走法
        Pos new_p = top.moves[top.nextX]; // new_p 是下一步要去的“新位置”（0基坐标）
        // 如果被走过了
        if (visitedPos[x(new_p.r, new_p.c, W)]) {
            top.nextX++;            // 该候选作废，尝试下一个
            continue;
        }
        // 成功“前进一步”：
        visitedPos[x(new_p.r, new_p.c, W)] = 1;//标记新位置为已走过
        path.push_back(x(new_p.r, new_p.c, W));//将新位置的线性索引加入路径
        Frame new_f{ new_p, 0, {} };//为“新位置”创建一个新的栈帧，并计算它的候选走法（genMoves 内部会用 inBounds/visitedPos 过滤）
        new_f.moves = genMoves(new_p.r, new_p.c, H, W, visitedPos); // genMoves 会对 8 个“马走日”方向尝试生成新坐标，并用 accessibleTarget 计算可选目标以排序
        st.push_back(new_f);// 新帧压栈
    }

    return false; // 若退出循环，说明本起点无解
}

// 打印步数矩阵。
static void printBoard(const vector<int>& path, int H, int W) {
    if (path.empty()) return;
    vector<int> board(H * W, 0);
    for (int i = 0; i < (int)path.size(); i++) {
        board[path[i]] = i + 1;
    }
    //右对齐打印
    // 计算最大步数宽度
    int maxStep = H * W;
    int width = 1;
    for (int t = maxStep; t; t /= 10) width++;
    width--; // width为数字宽度
    for (int r = 0; r < H; r++) {
        for (int c = 0; c < W; c++) {
            int val = board[x(r,c,W)];
            int len = 0, tmp = val;
            if (tmp == 0) len = 1;
            else while (tmp) { len++; tmp /= 10; }
            for (int k = 0; k < width - len; k++) cout << ' ';
            cout << val << (c + 1 == W ? '\n' : ' ');
        }
    }
}
int main() {
    // 默认中国象棋棋盘大小：10行×9列
    int H = 10, W = 9;
    const int MAX_HW = 50; // 限制最大行列，防止输入过大导致计算不可控
    cout << "棋盘大小(行 列)，直接回车使用默认(10 9): " << flush;
    string line;
    while (true) {
        if (!getline(cin, line)) return 0; // 输入流异常
        if (line.empty()) { // 直接回车使用默认
            H = 10; W = 9; break;
        }
        int h, w;
        if (parseTwoPositiveInts(line, h, w, MAX_HW)) {
            H = h; W = w; break;
        } else {
            cout << "输入格式错误；请输入两个正整数（范围1.." << MAX_HW << "），或直接回车使用默认(10 9): " << flush;
        }
    }

    // 起点（1基）
    cout << "请输入起点(行 列，1基): " << flush;
    string line2;
    int r1 = -1, c1 = -1;
    while (true) {
        if (!getline(cin, line2)) return 0;
        if (line2.empty()) { // 允许空行但要求重新输入
            cout << "请输入起点(行 列，1基): " << flush;
            continue;
        }
        int rr, cc;
        if (!parseTwoPositiveInts(line2, rr, cc, max(H, W))) {
            cout << "输入格式错误；请输入两个正整数(行 列，1基)，范围 1.." << max(H, W) << ": " << flush;
            continue;
        }
        if (rr < 1 || rr > H || cc < 1 || cc > W) {
            cout << "起点越界，请在 1.." << H << " 和 1.." << W << " 范围内输入: " << flush;
            continue;
        }
        r1 = rr; c1 = cc; break;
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
