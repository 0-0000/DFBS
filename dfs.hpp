#pragma once
// ============================================================================
// dfs.hpp — 矩形背包的精确二维装箱搜索（gridorder）
//
// 对外接口（与 itemorder/dfs.hpp 的 DFBS_DFSSolver 对齐）：
//   设定 bp_row × bp_col 与 item[1..14]，调用 solve()：
//     · 有解：返回 true，bp_placement 记录每件物品的左上角（000rtttt，不含 used/unit）；
//     · 无解：返回 false（可能改动 bp_placement）。
//
// 算法（论文 §3.4）：
//   · 行优先逐格决策。取第一个"未决定"的格 p，在 p 上分支：
//       (a) 把某件物品的左上角锚在 p（枚举规格与旋转）；
//       (b) 把 p 留空（跳过）。
//   · 左上角锚定引理：设 p 是第一个未决定格。任何合法解中覆盖 p 的物品，其左上角
//     不可能落在 p 的左上方向——那些格若已填则重叠，若已跳过则约定为空；故其左上角
//     必为 p。因此只需枚举"左上角在 p"的锚点，不必枚举全部平移。
//   · 空隙预算：留空格总数不得超过 |B| − Σ 物品面积（V 判据的剩余量），否则必然
//     有物品放不下。
//   · 剪枝：剩余面积、死物品、连通块（面积/可容纳/子集和）、强制空隙预算。
//   · 失败状态表：以 (filled, skipped, 计数) 为键，4 路组相联，按三种对称规范化。
//   · 见证快速扩展：先以现有 bp_placement 为种子贪心塞入新增物品，成功则跳过搜索。
// ============================================================================

#include "defs.h"

#include <array>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace DFBS_DFSSolver {

// ===========================================================================
// 1. 对外接口
// ===========================================================================

int item[ITEMTYPE_COUNT + 1];                 // item[t] = 规格 t 的数量，t ∈ [1,14]
int bp_row = 0, bp_col = 0;                   // 背包规格（行 × 列）
Placement bp_placement[MAX_ROW][MAX_COL];     // 摆法记录：仅每件物品的左上角

// 诊断计数（memo.cpp 汇总输出用）
static long long g_solve_calls = 0;
static long long g_fast_ok = 0, g_full_n = 0;
static double g_full_ms = 0;

// ===========================================================================
// 2. 棋盘几何与预计算表
// ===========================================================================

static const int NT = ITEMTYPE_COUNT;         // 14 种规格
static const int DOM = ITEMTYPE_DOM - 1;      // 1×2 在内部数组中的下标

static int TA[NT], TB[NT], AREA[NT];          // 规格的短边、长边、面积
static int R, C, N;                           // 当前棋盘行数、列数、格数
static uint64_t FULL, ROWMASK;                // 全棋盘掩码、单行掩码

static uint64_t ADJ[MAX_ROW * MAX_COL];       // 每格的上下左右邻格掩码（连通块用）

struct Anchor {                               // 一个"左上角锚定"的摆放
    uint64_t mask;                            // 占用的格
    int h, w;                                 // 占用的高、宽（已含旋转）
};
// ANCHOR[t][i]：规格 t 以格 i 为左上角的所有摆放（含旋转；旋转后相同的只留一次）
static std::vector<Anchor> ANCHOR[NT][MAX_ROW * MAX_COL];

static int ORDER[NT];                         // 规格的搜索顺序（面积降序，稳定）
static int SHIFT[NT], WIDTH[NT];              // 把计数压进 64 位键的位移与位宽

// ===========================================================================
// 3. 位运算工具
// ===========================================================================

static inline int popcount(uint64_t x) { return __builtin_popcountll(x); }
static inline int lowest_bit(uint64_t x) { return __builtin_ctzll(x); }

static uint64_t flip_vertical(uint64_t board) {
    uint64_t out = 0;
    for (int r = 0; r < R; ++r)
        out |= ((board >> (C * r)) & ROWMASK) << (C * (R - 1 - r));
    return out;
}

static uint64_t flip_horizontal(uint64_t board) {
    uint64_t out = 0;
    for (int r = 0; r < R; ++r) {
        uint64_t row = (board >> (C * r)) & ROWMASK, rev = 0;
        for (int c = 0; c < C; ++c) rev |= ((row >> c) & 1) << (C - 1 - c);
        out |= rev << (C * r);
    }
    return out;
}

// ===========================================================================
// 4. 失败状态表（置换表）
// ===========================================================================

static const int TT_BITS = 20;                // 槽数 2^20
static const int TT_WAYS = 4;                 // 4 路组相联

struct TTSlot {
    uint64_t filled, skipped, counts;         // counts = pack_counts()
};

static TTSlot* g_tt = nullptr;
static size_t g_tt_size = 0, g_tt_mask = 0;

static inline uint64_t tt_hash(uint64_t filled, uint64_t skipped, uint64_t counts) {
    uint64_t h = filled ^ (skipped * 0x9e3779b97f4a7c15ULL) ^ (counts * 0xbf58476d1ce4e5b9ULL);
    h ^= h >> 30; h *= 0xbf58476d1ce4e5b9ULL;
    h ^= h >> 27; h *= 0x94d049bb133111ebULL; h ^= h >> 31;
    return h;
}

struct TTKey {
    uint64_t filled, skipped, counts;
    bool operator==(const TTKey& o) const {
        return filled == o.filled && skipped == o.skipped && counts == o.counts;
    }
};

static inline bool tt_contains(const TTKey& k) {
    size_t base = (size_t)(tt_hash(k.filled, k.skipped, k.counts) & g_tt_mask) * TT_WAYS;
    for (int w = 0; w < TT_WAYS; ++w) {
        const TTSlot& slot = g_tt[base + w];
        if (slot.counts == k.counts && slot.filled == k.filled && slot.skipped == k.skipped)
            return true;
    }
    return false;
}

static inline void tt_insert(const TTKey& k) {
    uint64_t h = tt_hash(k.filled, k.skipped, k.counts);
    size_t base = (size_t)(h & g_tt_mask) * TT_WAYS;
    for (int w = 0; w < TT_WAYS; ++w) {
        if (g_tt[base + w].counts == 0) {
            g_tt[base + w] = {k.filled, k.skipped, k.counts};
            return;
        }
    }
    g_tt[base + ((h >> 32) & (TT_WAYS - 1))] = {k.filled, k.skipped, k.counts};
}

// ===========================================================================
// 5. 棋盘初始化：规格、锚点表、搜索顺序、置换表
// ===========================================================================

static void init_board(int rows, int cols) {
    for (int t = 0; t < NT; ++t) {
        TA[t] = ITEMTYPE_SIZE[t + 1][0];
        TB[t] = ITEMTYPE_SIZE[t + 1][1];
        AREA[t] = TA[t] * TB[t];
    }

    R = rows; C = cols; N = R * C;
    FULL = (N == 64) ? ~0ULL : ((1ULL << N) - 1);
    ROWMASK = (1ULL << C) - 1;

    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            uint64_t mask = 0;
            static const int dr[4] = {1, -1, 0, 0};
            static const int dc[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k) {
                int nr = r + dr[k], nc = c + dc[k];
                if (nr >= 0 && nr < R && nc >= 0 && nc < C)
                    mask |= 1ULL << (nr * C + nc);
            }
            ADJ[r * C + c] = mask;
        }
    }

    for (int t = 0; t < NT; ++t) {
        for (int i = 0; i < N; ++i) ANCHOR[t][i].clear();
        const int a = TA[t], b = TB[t];
        for (int o = 0; o < 2; ++o) {
            const int h = o ? b : a, w = o ? a : b;
            if (o && a == b) break;               // 正方形旋转后相同
            if (h > R || w > C) continue;
            for (int r = 0; r + h <= R; ++r) {
                for (int c = 0; c + w <= C; ++c) {
                    uint64_t mask = 0;
                    for (int rr = r; rr < r + h; ++rr)
                        mask |= ((1ULL << w) - 1) << (rr * C + c);
                    ANCHOR[t][r * C + c].push_back({mask, h, w});
                }
            }
        }
        int max_count = N / AREA[t], bits = 0;
        while ((1 << bits) <= max_count) ++bits;
        WIDTH[t] = bits;
    }

    int shift = 0;
    for (int t = 0; t < NT; ++t) { SHIFT[t] = shift; shift += WIDTH[t]; }
    for (int t = 0; t < NT; ++t) ORDER[t] = t;
    std::stable_sort(ORDER, ORDER + NT,
                     [](int x, int y) { return AREA[x] > AREA[y]; });

    // 置换表按棋盘规格隔离：位图在不同 R×C 下含义不同，跨规格共享会误判。
    if (!g_tt) {
        g_tt_size = (size_t)1 << TT_BITS;
        g_tt_mask = (g_tt_size / TT_WAYS) - 1;
        g_tt = new TTSlot[g_tt_size]();
    } else {
        memset(g_tt, 0, g_tt_size * sizeof(TTSlot));
    }
}

// ===========================================================================
// 6. 精确求解器
// ===========================================================================

struct SolutionStep { int t, r, c, h, w; };   // 已放物品：规格、左上角、高、宽

struct Solver {
    std::array<int, NT> cnt, init_cnt;
    int total;
    std::vector<SolutionStep> chosen;

    explicit Solver(const std::array<int, NT>& counts)
        : cnt(counts), init_cnt(counts) {
        total = 0;
        for (int t = 0; t < NT; ++t) total += cnt[t] * AREA[t];
    }

    // 把剩余计数压成置换表键的一部分
    inline uint64_t pack_counts() const {
        uint64_t packed = 0;
        for (int t = 0; t < NT; ++t) packed |= (uint64_t)cnt[t] << SHIFT[t];
        return packed;
    }

    // 规格 t 是否还有至少一个不与 decided 相交的锚点
    bool any_anchor_fits(int t, uint64_t decided) const {
        for (int i = 0; i < N; ++i)
            for (const Anchor& a : ANCHOR[t][i])
                if (!(a.mask & decided)) return true;
        return false;
    }

    // 连通块 comp 内是否能放下至少一件剩余物品
    bool component_fits_any_item(uint64_t comp) const {
        uint64_t cells = comp;
        while (cells) {
            int idx = lowest_bit(cells);
            cells &= cells - 1;
            for (int oi = 0; oi < NT; ++oi) {
                int t = ORDER[oi];
                if (!cnt[t]) continue;
                for (const Anchor& a : ANCHOR[t][idx])
                    if ((a.mask & comp) == a.mask) return true;
            }
        }
        return false;
    }

    // 剩余物品的面积能否凑出 target（子集和，位集实现）
    bool subset_sum_possible(int target) const {
        uint64_t reach = 1;
        uint64_t limit = (target >= 63) ? ~0ULL : ((1ULL << (target + 1)) - 1);
        for (int t = 0; t < NT; ++t) {
            for (int k = 0; k < cnt[t]; ++k) {
                reach |= reach << AREA[t];
                reach &= limit;
                if ((reach >> target) & 1) return true;
            }
        }
        return ((reach >> target) & 1) != 0;
    }

    // 把 region 分解为四连通块，返回块数
    int count_components(uint64_t region, uint64_t* comps) const {
        int nc = 0;
        uint64_t unseen = region;
        while (unseen) {
            uint64_t start = unseen & (~unseen + 1);
            unseen ^= start;
            uint64_t comp = 0, frontier = start;
            while (frontier) {
                uint64_t bit = frontier & (~frontier + 1);
                frontier ^= bit;
                comp |= bit;
                uint64_t neighbours = ADJ[lowest_bit(bit)] & unseen;
                unseen ^= neighbours;
                frontier |= neighbours;
            }
            comps[nc++] = comp;
        }
        return nc;
    }

    // 核心搜索：filled 已放、skipped 已留空、rem 剩余面积、skips_left 空隙预算
    bool search(uint64_t filled, uint64_t skipped, int rem, int skips_left) {
        if (rem == 0) return true;

        const uint64_t decided = filled | skipped;
        const uint64_t undecided = FULL ^ decided;
        const int free_cells = popcount(undecided);
        if (rem > free_cells) return false;

        // 置换表键：三种对称（上下、左右、180°）取字典序最小者
        uint64_t key_filled = filled, key_skipped = skipped;
        uint64_t f = flip_vertical(filled), s = flip_vertical(skipped);
        if (f < key_filled || (f == key_filled && s < key_skipped)) { key_filled = f; key_skipped = s; }
        f = flip_horizontal(filled); s = flip_horizontal(skipped);
        if (f < key_filled || (f == key_filled && s < key_skipped)) { key_filled = f; key_skipped = s; }
        f = flip_vertical(f); s = flip_vertical(s);
        if (f < key_filled || (f == key_filled && s < key_skipped)) { key_filled = f; key_skipped = s; }

        const TTKey key = {key_filled, key_skipped, pack_counts()};
        if (tt_contains(key)) return false;

        // 死物品剪枝：每件剩余规格都必须还有落点
        int min_area = 1000;
        for (int oi = 0; oi < NT; ++oi) {
            int t = ORDER[oi];
            if (!cnt[t]) continue;
            if (!any_anchor_fits(t, decided)) { tt_insert(key); return false; }
            if (AREA[t] < min_area) min_area = AREA[t];
        }

        // 连通块剪枝
        const bool exact_fill = (rem == free_cells);
        int forced_gap = 0;
        uint64_t comps[MAX_ROW * MAX_COL];
        const int nc = count_components(undecided, comps);
        for (int i = 0; i < nc; ++i) {
            const uint64_t comp = comps[i];
            const bool fits = component_fits_any_item(comp);
            if (exact_fill) {
                const int comp_area = popcount(comp);
                if (!fits || comp_area < min_area || !subset_sum_possible(comp_area)) {
                    tt_insert(key);
                    return false;
                }
            } else if (!fits) {
                // 放不下任何物品的块只能留空，计入空隙预算
                forced_gap += popcount(comp);
                if (forced_gap > skips_left) { tt_insert(key); return false; }
            }
        }

        // 分支 1：在第一个未决定格上放物品（左上角锚定）
        const int pivot = lowest_bit(undecided);
        const int pr = pivot / C, pc = pivot % C;
        for (int oi = 0; oi < NT; ++oi) {
            const int t = ORDER[oi];
            if (!cnt[t]) continue;
            for (const Anchor& a : ANCHOR[t][pivot]) {
                if (a.mask & decided) continue;
                --cnt[t];
                chosen.push_back({t, pr, pc, a.h, a.w});
                if (search(filled | a.mask, skipped, rem - AREA[t], skips_left)) return true;
                chosen.pop_back();
                ++cnt[t];
            }
        }

        // 分支 2：把该格留空
        if (skips_left > 0 &&
            search(filled, skipped | (1ULL << pivot), rem, skips_left - 1))
            return true;

        tt_insert(key);
        return false;
    }

    // 1 有解；0 无解；-1 面积超限；-2 有物品在任何位置都放不下
    int solve() {
        if (total > N) return -1;
        for (int t = 0; t < NT; ++t) {
            if (!cnt[t]) continue;
            bool any = false;
            for (int i = 0; i < N && !any; ++i) any = !ANCHOR[t][i].empty();
            if (!any) return -2;
        }
        const bool ok = search(0, 0, total, N - total);
        if (ok) verify();
        return ok ? 1 : 0;
    }

    void verify() const {
        int grid[MAX_ROW][MAX_COL];
        memset(grid, -1, sizeof(grid));
        std::array<int, NT> remain = init_cnt;
        for (const SolutionStep& rec : chosen) {
            if (rec.r < 0 || rec.r + rec.h > R || rec.c < 0 || rec.c + rec.w > C) {
                fprintf(stderr, "verify: 越界\n"); exit(3);
            }
            if (remain[rec.t] <= 0) { fprintf(stderr, "verify: 数量不符\n"); exit(3); }
            --remain[rec.t];
            for (int rr = rec.r; rr < rec.r + rec.h; ++rr) {
                for (int cc = rec.c; cc < rec.c + rec.w; ++cc) {
                    if (grid[rr][cc] != -1) { fprintf(stderr, "verify: 重叠\n"); exit(3); }
                    grid[rr][cc] = rec.t;
                }
            }
        }
        for (int t = 0; t < NT; ++t)
            if (remain[t] != 0) { fprintf(stderr, "verify: 有物品未放置\n"); exit(3); }
    }
};

// ===========================================================================
// 7. 见证快速扩展：以现有 bp_placement 为种子塞入新增物品
// ===========================================================================

// 成功：bp_placement 更新为完整摆法并返回 true；失败：不改动，返回 false。
static bool extend_witness(const std::array<int, NT>& counts) {
    uint64_t occupied = 0;
    std::array<int, NT> used{};
    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            Placement p = bp_placement[r][c];
            int type = p & 0x0F;
            if (!type) continue;
            int t = type - 1;
            bool rotated = p & 0x10;
            int h = rotated ? TB[t] : TA[t];
            int w = rotated ? TA[t] : TB[t];
            if (r + h > R || c + w > C) return false;          // 种子非法，放弃快速路径
            uint64_t mask = 0;
            for (int rr = r; rr < r + h; ++rr)
                mask |= ((1ULL << w) - 1) << (rr * C + c);
            if (mask & occupied) return false;                  // 种子重叠，放弃
            occupied |= mask;
            ++used[t];
        }
    }

    std::array<int, NT> extra{};
    bool any = false;
    for (int t = 0; t < NT; ++t) {
        if (used[t] > counts[t]) return false;                  // 种子含多余物品，放弃
        extra[t] = counts[t] - used[t];
        if (extra[t]) any = true;
    }
    if (!any) return true;                                      // 种子已完整

    uint64_t occupied2 = occupied;
    std::vector<SolutionStep> added;
    for (int oi = 0; oi < NT; ++oi) {
        int t = ORDER[oi];
        for (int k = 0; k < extra[t]; ++k) {
            bool placed = false;
            for (int idx = 0; idx < N && !placed; ++idx) {
                for (const Anchor& a : ANCHOR[t][idx]) {
                    if (a.mask & occupied2) continue;
                    occupied2 |= a.mask;
                    added.push_back({t, idx / C, idx % C, a.h, a.w});
                    placed = true;
                    break;
                }
            }
            if (!placed) return false;                          // 贪心塞不下，交完整重解
        }
    }
    for (const SolutionStep& rec : added) {
        bool rotated = (TA[rec.t] != TB[rec.t]) &&
                       (rec.h == TB[rec.t] && rec.w == TA[rec.t]);
        bp_placement[rec.r][rec.c] = (Placement)((rec.t + 1) | (rotated ? 0x10 : 0));
    }
    return true;
}

// ===========================================================================
// 8. dom 贪心填充（供 memo 的 dom 层使用）
// ===========================================================================

// 在 bp_placement 的当前空位上贪心放至多 max_count 个 1×2，返回实际放入数。
// 直接追加锚点；要求 bp_placement 当前是合法摆法。
int greedy_dom(int max_count) {
    if (bp_row != R || bp_col != C) init_board(bp_row, bp_col);

    uint64_t occupied = 0;
    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            Placement p = bp_placement[r][c];
            int type = p & 0x0F;
            if (!type) continue;
            int t = type - 1;
            bool rotated = p & 0x10;
            int h = rotated ? TB[t] : TA[t];
            int w = rotated ? TA[t] : TB[t];
            for (int rr = r; rr < r + h; ++rr)
                occupied |= ((1ULL << w) - 1) << (rr * C + c);
        }
    }

    int placed = 0;
    for (int idx = 0; idx < N && placed < max_count; ++idx) {
        for (const Anchor& a : ANCHOR[DOM][idx]) {
            if (a.mask & occupied) continue;
            occupied |= a.mask;
            bool rotated = (a.h == TB[DOM] && a.w == TA[DOM]);
            bp_placement[idx / C][idx % C] = (Placement)((DOM + 1) | (rotated ? 0x10 : 0));
            ++placed;
            break;
        }
    }
    return placed;
}

// ===========================================================================
// 9. 求解入口
// ===========================================================================

bool solve() {
    if (bp_row != R || bp_col != C) init_board(bp_row, bp_col);
    ++g_solve_calls;

    std::array<int, NT> counts{};
    for (int t = 0; t < NT; ++t) counts[t] = item[t + 1];

    if (extend_witness(counts)) { ++g_fast_ok; return true; }
    ++g_full_n;

    auto start = std::chrono::steady_clock::now();
    Solver solver(counts);
    int verdict = solver.solve();
    g_full_ms += std::chrono::duration<double, std::milli>(
                     std::chrono::steady_clock::now() - start).count();
    if (verdict != 1) return false;

    memset(bp_placement, 0, sizeof(bp_placement));
    for (const SolutionStep& rec : solver.chosen) {
        bool rotated = (TA[rec.t] != TB[rec.t]) &&
                       (rec.h == TB[rec.t] && rec.w == TA[rec.t]);
        bp_placement[rec.r][rec.c] = (Placement)((rec.t + 1) | (rotated ? 0x10 : 0));
    }
    return true;
}

} // namespace DFBS_DFSSolver
