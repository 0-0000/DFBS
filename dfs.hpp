#pragma once
// dfs.hpp — DFBS 矩形背包精确搜索模块 (grid 求解器, gen_dfbs 优化版重构)
//
// 接口与 itemorder/dfs.cpp 的 DFBS_DFSSolver 对齐:
//   告诉它背包规格 bp_row*bp_col 与物品数量 item[1..14], 调用 solve():
//   有解 return true 并在 bp_placement[MAX_ROW][MAX_COL] 记录一种摆法(仅左上角,
//   编码 000rtttt, 不含 used/unit); 无解 return false。
//
// 算法: 行优先逐格决策 + 左上角锚定引理 + 空隙分支(预算=容量-总面积)
//   + 面积/死物品/连通块/子集和剪枝 + 失败态记忆化(4 对称态规范化)。
// 三项保正确加速:
//   1) solve() 先以现有 bp_placement 为见证做 first-fit 扩展(塞下新增物品即返回),
//      塞不下才完整重解(允许重排) —— 只加速"有解"判定, 不改变可解性结论。
//   2) 全局失败态置换表(4 路组相联, 精确匹配), 跨同一背包的所有 solve 共享无解证明;
//      **换背包规格时清空**(位图在不同 R*C 下含义不同, 跨规格共享会假阴性)。
//   3) 上下/左右翻转/180° 四对称态规范化记忆键, 提升命中。
// 每次成功求解自带 verify(越界/重叠/数量), 失败即退出。

#include "defs.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <array>
#include <vector>
#include <algorithm>
#include <unordered_set>
#include <chrono>

namespace DFBS_DFSSolver {

// ===== 对外接口 (与 itemorder 一致) =====
int item[ITEMTYPE_COUNT+1];                 // 物品数量, 下标 = type (1..14)
int bp_row = 0, bp_col = 0;                 // 背包规格
Placement bp_placement[MAX_ROW][MAX_COL];   // 摆法记录 (仅左上角)

// ===== 内部常量 (由 defs.h 派生) =====
static const int NT = ITEMTYPE_COUNT;       // 14, 内部下标 t = type-1
static const int DOM = ITEMTYPE_DOM - 1;    // 1*2 内部下标
static int TA[NT], TB[NT], AREA[NT];

static int R, C, N;
static uint64_t FULL, ROWMASK;
static uint64_t ADJ[MAX_ROW*MAX_COL];
struct Pl { uint64_t mask; int h, w; };
static std::vector<Pl> ANCHOR[NT][MAX_ROW*MAX_COL];
static std::vector<uint64_t> CMASK[NT][MAX_ROW*MAX_COL];
static int ORDER[NT], SHIFT[NT], WIDTH[NT];

static inline int pc(uint64_t x) { return __builtin_popcountll(x); }
static inline int ctz(uint64_t x) { return __builtin_ctzll(x); }

static uint64_t flipb(uint64_t b) {
    uint64_t o = 0;
    for (int r = 0; r < R; r++) o |= ((b >> (C*r)) & ROWMASK) << (C*(R-1-r));
    return o;
}
static uint64_t hflipb(uint64_t b) {
    uint64_t o = 0;
    for (int r = 0; r < R; r++) {
        uint64_t row = (b >> (C*r)) & ROWMASK, rev = 0;
        for (int c = 0; c < C; c++) rev |= ((row >> c) & 1) << (C-1-c);
        o |= rev << (C*r);
    }
    return o;
}

// ===== 全局失败态置换表 (4 路组相联) =====
static const int TT_BITS = 20, TT_WAYS = 4;
struct TTSlot { uint64_t f, s, cp; };
static TTSlot* g_tt = nullptr;
static size_t g_tt_mask = 0, g_tt_size = 0;
static long long g_tt_lookup = 0, g_tt_hit = 0;

static inline uint64_t tt_hash(uint64_t f, uint64_t s, uint64_t cp) {
    uint64_t h = f ^ (s * 0x9e3779b97f4a7c15ULL) ^ (cp * 0xbf58476d1ce4e5b9ULL);
    h ^= h >> 30; h *= 0xbf58476d1ce4e5b9ULL;
    h ^= h >> 27; h *= 0x94d049bb133111ebULL; h ^= h >> 31;
    return h;
}
struct Key {
    uint64_t filled, skipped, cp;
    bool operator==(const Key& o) const {
        return filled == o.filled && skipped == o.skipped && cp == o.cp;
    }
};
static inline bool tt_has(const Key& k) {
    g_tt_lookup++;
    size_t base = (size_t)(tt_hash(k.filled, k.skipped, k.cp) & g_tt_mask) * TT_WAYS;
    for (int w = 0; w < TT_WAYS; w++) {
        const TTSlot& sl = g_tt[base + w];
        if (sl.cp == k.cp && sl.f == k.filled && sl.s == k.skipped) { g_tt_hit++; return true; }
    }
    return false;
}
static inline void tt_put(const Key& k) {
    uint64_t h = tt_hash(k.filled, k.skipped, k.cp);
    size_t base = (size_t)(h & g_tt_mask) * TT_WAYS;
    for (int w = 0; w < TT_WAYS; w++)
        if (g_tt[base + w].cp == 0) { g_tt[base + w] = {k.filled, k.skipped, k.cp}; return; }
    g_tt[base + ((h >> 32) & (TT_WAYS - 1))] = {k.filled, k.skipped, k.cp};
}

// ===== 棋盘初始化 (规格变化时重建并清空置换表) =====
static void board_init(int rows, int cols) {
    for (int t = 0; t < NT; t++) {
        TA[t] = ITEMTYPE_SIZE[t+1][0]; TB[t] = ITEMTYPE_SIZE[t+1][1];
        AREA[t] = TA[t] * TB[t];
    }
    R = rows; C = cols; N = R*C;
    FULL = (N == 64) ? ~0ULL : ((1ULL << N) - 1);
    ROWMASK = (1ULL << C) - 1;
    for (int r = 0; r < R; r++) for (int c = 0; c < C; c++) {
        uint64_t m = 0;
        const int dr[4] = {1,-1,0,0}, dc[4] = {0,0,1,-1};
        for (int k = 0; k < 4; k++) {
            int nr = r+dr[k], nc = c+dc[k];
            if (nr >= 0 && nr < R && nc >= 0 && nc < C) m |= 1ULL << (nr*C+nc);
        }
        ADJ[r*C+c] = m;
    }
    for (int t = 0; t < NT; t++) {
        for (int i = 0; i < N; i++) { ANCHOR[t][i].clear(); CMASK[t][i].clear(); }
        int a = TA[t], b = TB[t];
        for (int o = 0; o < 2; o++) {
            int h = o ? b : a, w = o ? a : b;
            if (o && a == b) break;
            if (h > R || w > C) continue;
            for (int r = 0; r + h <= R; r++) for (int c = 0; c + w <= C; c++) {
                uint64_t mask = 0;
                for (int rr = r; rr < r+h; rr++) mask |= ((1ULL << w) - 1) << (rr*C+c);
                ANCHOR[t][r*C+c].push_back({mask, h, w});
                CMASK[t][r*C+c].push_back(mask);
            }
        }
        int maxc = N / AREA[t], w = 0;
        while ((1 << w) <= maxc) w++;
        WIDTH[t] = w;
    }
    int sh = 0;
    for (int t = 0; t < NT; t++) { SHIFT[t] = sh; sh += WIDTH[t]; }
    for (int t = 0; t < NT; t++) ORDER[t] = t;
    std::stable_sort(ORDER, ORDER+NT, [](int x, int y){ return AREA[x] > AREA[y]; });
    // 置换表: 首次分配, 换规格清空 (键位图跨规格不可共享)
    if (!g_tt) {
        g_tt_size = (size_t)1 << TT_BITS;
        g_tt_mask = (g_tt_size / TT_WAYS) - 1;
        g_tt = new TTSlot[g_tt_size]();
    } else {
        memset(g_tt, 0, g_tt_size * sizeof(TTSlot));
    }
}

// ===== 精确求解器 =====
struct Rec { int t, r, c, h, w; };

struct Solver {
    std::array<int, NT> cnt, cnt0;
    int total;
    long long nodes = 0;
    std::vector<Rec> chosen;

    explicit Solver(const std::array<int, NT>& counts) : cnt(counts), cnt0(counts) {
        total = 0;
        for (int t = 0; t < NT; t++) total += cnt[t] * AREA[t];
    }
    inline uint64_t pack() const {
        uint64_t cp = 0;
        for (int t = 0; t < NT; t++) cp |= (uint64_t)cnt[t] << SHIFT[t];
        return cp;
    }
    bool type_fits(int t, uint64_t decided) const {
        for (int i = 0; i < N; i++)
            for (uint64_t m : CMASK[t][i])
                if (!(m & decided)) return true;
        return false;
    }
    bool comp_fits(uint64_t comp) const {
        uint64_t cells = comp;
        while (cells) {
            int idx = ctz(cells); cells &= cells - 1;
            for (int oi = 0; oi < NT; oi++) {
                int t = ORDER[oi];
                if (!cnt[t]) continue;
                for (uint64_t m : CMASK[t][idx])
                    if ((m & comp) == m) return true;
            }
        }
        return false;
    }
    bool subset_sum_ok(int target) const {
        uint64_t reach = 1;
        uint64_t limit = (target >= 63) ? ~0ULL : ((1ULL << (target+1)) - 1);
        for (int t = 0; t < NT; t++) {
            int a = AREA[t];
            for (int k = 0; k < cnt[t]; k++) {
                reach |= reach << a; reach &= limit;
                if ((reach >> target) & 1) return true;
            }
        }
        return ((reach >> target) & 1) != 0;
    }
    int components(uint64_t region, uint64_t* comps) const {
        int nc = 0;
        uint64_t unseen = region;
        while (unseen) {
            uint64_t start = unseen & (~unseen + 1);
            unseen ^= start;
            uint64_t comp = 0, frontier = start;
            while (frontier) {
                uint64_t b = frontier & (~frontier + 1);
                frontier ^= b; comp |= b;
                uint64_t nb = ADJ[ctz(b)] & unseen;
                unseen ^= nb; frontier |= nb;
            }
            comps[nc++] = comp;
        }
        return nc;
    }
    bool dfs(uint64_t filled, uint64_t skipped, int rem, int skipsLeft) {
        nodes++;
        if (rem == 0) return true;
        uint64_t decided = filled | skipped;
        uint64_t undecided = FULL ^ decided;
        int free = pc(undecided);
        if (rem > free) return false;
        uint64_t bf = filled, bs = skipped;
        uint64_t f1 = flipb(filled), s1 = flipb(skipped);
        if (f1 < bf || (f1 == bf && s1 < bs)) { bf = f1; bs = s1; }
        uint64_t f2 = hflipb(filled), s2 = hflipb(skipped);
        if (f2 < bf || (f2 == bf && s2 < bs)) { bf = f2; bs = s2; }
        uint64_t f3 = flipb(f2), s3 = flipb(s2);
        if (f3 < bf || (f3 == bf && s3 < bs)) { bf = f3; bs = s3; }
        Key key = {bf, bs, pack()};
        if (tt_has(key)) return false;

        int minArea = 1000;
        for (int oi = 0; oi < NT; oi++) {
            int t = ORDER[oi];
            if (!cnt[t]) continue;
            if (!type_fits(t, decided)) { tt_put(key); return false; }
            if (AREA[t] < minArea) minArea = AREA[t];
        }
        bool exact = (rem == free);
        int forcedGap = 0;
        uint64_t comps[MAX_ROW*MAX_COL];
        int nc = components(undecided, comps);
        for (int i = 0; i < nc; i++) {
            uint64_t comp = comps[i];
            bool fits = comp_fits(comp);
            if (exact) {
                int ca = pc(comp);
                if (!fits || ca < minArea || !subset_sum_ok(ca)) { tt_put(key); return false; }
            } else if (!fits) {
                forcedGap += pc(comp);
                if (forcedGap > skipsLeft) { tt_put(key); return false; }
            }
        }
        int idx = ctz(undecided);
        int r0 = idx / C, c0 = idx % C;
        for (int oi = 0; oi < NT; oi++) {
            int t = ORDER[oi];
            if (!cnt[t]) continue;
            for (const Pl& p : ANCHOR[t][idx]) {
                if (p.mask & decided) continue;
                cnt[t]--;
                chosen.push_back({t, r0, c0, p.h, p.w});
                if (dfs(filled | p.mask, skipped, rem - AREA[t], skipsLeft)) return true;
                chosen.pop_back();
                cnt[t]++;
            }
        }
        if (skipsLeft > 0)
            if (dfs(filled, skipped | (1ULL << idx), rem, skipsLeft - 1)) return true;
        tt_put(key);
        return false;
    }
    // 1 有解, 0 无解, -1 面积超限, -2 有物品放不进
    int solve() {
        if (total > N) return -1;
        for (int t = 0; t < NT; t++) {
            if (!cnt[t]) continue;
            bool any = false;
            for (int i = 0; i < N && !any; i++) any = !ANCHOR[t][i].empty();
            if (!any) return -2;
        }
        bool ok = dfs(0, 0, total, N - total);
        if (ok) verify();
        return ok ? 1 : 0;
    }
    void verify() const {
        int grid[MAX_ROW][MAX_COL];
        memset(grid, -1, sizeof(grid));
        std::array<int, NT> remain = cnt0;
        for (const Rec& rec : chosen) {
            if (rec.r < 0 || rec.r + rec.h > R || rec.c < 0 || rec.c + rec.w > C) {
                fprintf(stderr, "verify: 越界\n"); exit(3);
            }
            if (remain[rec.t] <= 0) { fprintf(stderr, "verify: 数量不符\n"); exit(3); }
            remain[rec.t]--;
            for (int rr = rec.r; rr < rec.r + rec.h; rr++)
                for (int cc = rec.c; cc < rec.c + rec.w; cc++) {
                    if (grid[rr][cc] != -1) { fprintf(stderr, "verify: 重叠\n"); exit(3); }
                    grid[rr][cc] = rec.t;
                }
        }
        for (int t = 0; t < NT; t++)
            if (remain[t] != 0) { fprintf(stderr, "verify: 有物品未放置\n"); exit(3); }
    }
};

// ===== 见证快速扩展: 以现有 bp_placement 为种子塞入新增物品 =====
// 成功 => 拿到 item 的合法摆法(改 bp_placement), return true;
// 失败 => 不改动 bp_placement, return false (交由完整重解)。
static bool fast_extend(const std::array<int, NT>& cnt) {
    uint64_t occ = 0;
    std::array<int, NT> used{};
    for (int r = 0; r < R; r++) for (int c = 0; c < C; c++) {
        Placement p = bp_placement[r][c];
        int type = p & 0x0F;
        if (!type) continue;
        int t = type - 1;
        bool rot = p & 0x10;
        int h = rot ? TB[t] : TA[t], w = rot ? TA[t] : TB[t];
        if (r + h > R || c + w > C) return false;   // 见证非法, 放弃快速路径
        uint64_t m = 0;
        for (int rr = r; rr < r+h; rr++) m |= ((1ULL << w) - 1) << (rr*C+c);
        if (m & occ) return false;                  // 见证重叠, 放弃
        occ |= m; used[t]++;
    }
    std::array<int, NT> def{};
    bool any = false;
    for (int t = 0; t < NT; t++) {
        if (used[t] > cnt[t]) return false;         // 见证含多余物品, 放弃
        def[t] = cnt[t] - used[t];
        if (def[t]) any = true;
    }
    if (!any) return true;                          // 已完整
    uint64_t o2 = occ;
    std::vector<Rec> added;
    for (int oi = 0; oi < NT; oi++) {
        int t = ORDER[oi];
        for (int k = 0; k < def[t]; k++) {
            bool placed = false;
            for (int idx = 0; idx < N && !placed; idx++)
                for (const Pl& p : ANCHOR[t][idx])
                    if (!(p.mask & o2)) {
                        o2 |= p.mask;
                        added.push_back({t, idx / C, idx % C, p.h, p.w});
                        placed = true; break;
                    }
            if (!placed) return false;              // 贪心塞不下, 交完整重解
        }
    }
    for (const Rec& rec : added) {
        bool rot = (TA[rec.t] != TB[rec.t]) && (rec.h == TB[rec.t] && rec.w == TA[rec.t]);
        bp_placement[rec.r][rec.c] = (Placement)((rec.t + 1) | (rot ? 0x10 : 0));
    }
    return true;
}

// ===== 对外求解入口 =====
// 调用前设好 bp_row, bp_col, item[1..14]; 有解填 bp_placement 返回 true。
// 即使无解也可能改动 bp_placement (与 itemorder 约定一致)。
static long long g_solve_calls = 0;
static long long g_fast_ok = 0, g_full_n = 0;   // 诊断: 快速命中 / 完整重解次数
static double g_full_ms = 0;

// 贪心把 dom(1*2) 填入当前 bp_placement 的空位, 至多 maxc 个, 返回实际填入数。
// 直接改 bp_placement (追加 dom 锚点)。供 dom 层一次性填到面积上界, 避免逐件
// first-fit 碎片化导致的反复重解。须保证 bp_placement 当前是合法摆法。
int greedy_dom(int maxc) {
    if (bp_row != R || bp_col != C) board_init(bp_row, bp_col);
    uint64_t occ = 0;
    for (int r = 0; r < R; r++) for (int c = 0; c < C; c++) {
        Placement p = bp_placement[r][c];
        int type = p & 0x0F;
        if (!type) continue;
        int t = type - 1; bool rot = p & 0x10;
        int h = rot ? TB[t] : TA[t], w = rot ? TA[t] : TB[t];
        for (int rr = r; rr < r+h; rr++) occ |= ((1ULL << w) - 1) << (rr*C+c);
    }
    int k = 0;
    for (int idx = 0; idx < N && k < maxc; idx++)
        for (const Pl& p : ANCHOR[DOM][idx])
            if (!(p.mask & occ)) {
                occ |= p.mask;
                bool rot = (p.h == TB[DOM] && p.w == TA[DOM]);
                bp_placement[idx / C][idx % C] = (Placement)((DOM + 1) | (rot ? 0x10 : 0));
                k++;
                break;
            }
    return k;
}

bool solve() {
    if (bp_row != R || bp_col != C) board_init(bp_row, bp_col);
    g_solve_calls++;
    std::array<int, NT> cnt{};
    for (int t = 0; t < NT; t++) cnt[t] = item[t+1];
    if (fast_extend(cnt)) { g_fast_ok++; return true; }
    g_full_n++;
    auto t0 = std::chrono::steady_clock::now();
    Solver s(cnt);
    int v = s.solve();
    g_full_ms += std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - t0).count();
    if (v != 1) return false;
    memset(bp_placement, 0, sizeof(bp_placement));
    for (const Rec& rec : s.chosen) {
        bool rot = (TA[rec.t] != TB[rec.t]) && (rec.h == TB[rec.t] && rec.w == TA[rec.t]);
        bp_placement[rec.r][rec.c] = (Placement)((rec.t + 1) | (rot ? 0x10 : 0));
    }
    return true;
}

} // namespace DFBS_DFSSolver