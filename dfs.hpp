// 本代码根据是否指定宏 DFBS_TAB 有两种不同行为
// DFBS_TAB: 需要 include hard_table.hpp，solve 会查表加速
// else: 不需要 hard_table.hpp，solve 完全使用 DFS

#include <cstring>
#include <cinttypes>
#include <cstdlib>
#include <algorithm>

#include <vector>
#include <tuple>
#include <unordered_map>
using namespace std;

#include "defs.h"
#ifdef DFBS_TAB
#include "hard_table.hpp"
#endif

namespace DFBS_DFSSolver{

int item[15]; // 物品数量
// 背包规格，应严格在 MAX_ROW, MAX_COL 约束内
int bp_row, bp_col;
// LE 压 col 维的背包填充状态图
int bp_map[MAX_ROW];
// 物品放置记录
Placement bp_placement[MAX_ROW][MAX_COL];

// 以 (row, col) 为左上角放置 <rotate, type> 的物品
// 如果成功，return true，在 bp_map, bp_placement 上进行对应改动
// 如果失败，return false，不改动 bp_map, bp_placement
inline bool place(int type, bool rotate, int row, int col){
	// 扫描占用情况
	int flag = 0;
	int mask = ((1 << (ITEMTYPE_SIZE[type][rotate?0:1])) - 1) << col;
	for(int i = 0; i < ITEMTYPE_SIZE[type][rotate?1:0]; ++i)
		flag |= bp_map[row+i] & mask;
	if(flag) return false;
	// 放置
	bp_placement[row][col] = type | (rotate ? 0b10000 : 0);
	for(int i = 0; i < ITEMTYPE_SIZE[type][rotate?1:0]; ++i)
		bp_map[row+i] |= mask;
	return true;
}
// 以 (row, col) 为左上角清除 <rotate, type> 的物品
// 参数应当保证这个物品确实存在
inline void clear(int type, bool rotate, int row, int col){
	bp_placement[row][col] = 0;
	int mask = ~(((1 << (ITEMTYPE_SIZE[type][rotate?0:1])) - 1) << col);
	for(int i = 0; i < ITEMTYPE_SIZE[type][rotate?1:0]; ++i)
		bp_map[row+i] &= mask;
}

// 此部分(DomFast) 由 DeepSeek-V4.1-Flash 生成
// ===== 特化 dom(1×2) 求解：替换原来的 Hungarian 二分图匹配 =====
// 与替换前的二分图匹配语义一致：相同的节点编号（行优先）、相同的邻接顺序（下/上/右/左）、
// 相同的增广顺序、相同的摆法提取顺序，因此匹配结果与摆法逐项相同。
// 实现上只用定长数组 + 位掩码，零动态分配。
namespace DomFast {

// 一个区域的最大匹配结果；45 格最多放 22 个 dom
struct Entry {
	uint8_t n;
	uint8_t r[23], c[23], rot[23];
};

static unordered_map<uint64_t, Entry> cache;

// 与原实现一致的邻接枚举顺序
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

struct Ctx {
	int V;
	int nr[45], nc[45];
	int id[MAX_ROW][MAX_COL];
	int match[45];
	uint64_t vis;
};

// 清除所有已放置的 dom（根据 bp_placement 记录）
static void clear_all_dom() {
	for (int i = 0; i < bp_row; ++i) {
		for (int j = 0; j < bp_col; ++j) {
			Placement pc = bp_placement[i][j];
			if ((pc & 0x1F) == ITEMTYPE_DOM) {
				clear(ITEMTYPE_DOM, pc & 0b10000, i, j);
			}
		}
	}
}

// 增广：邻接按 DIRS 顺序现场枚举，不再建邻接表
static bool augment(Ctx& x, int u) {
	const int r = x.nr[u], c = x.nc[u];
	for (int d = 0; d < 4; ++d) {
		const int rr = r + DIRS[d][0], cc = c + DIRS[d][1];
		if (rr < 0 || rr >= bp_row || cc < 0 || cc >= bp_col) continue;
		const int v = x.id[rr][cc];
		if (v < 0) continue;
		if ((x.vis >> v) & 1) continue;
		x.vis |= (uint64_t)1 << v;
		if (x.match[v] < 0 || augment(x, x.match[v])) {
			x.match[v] = u;
			return true;
		}
	}
	return false;
}

// need 个 dom 能否放下；能则清掉旧 dom 并放下 need 个
inline bool check(int need) {
	if (need == 0) return true;

	uint64_t key = 0;
	for (int i = 0; i < MAX_ROW; ++i)
		key |= (uint64_t)(bp_map[i] & 0x1FF) << (MAX_COL * i);
	uint64_t size_code = ((uint64_t)(bp_row - 2) << 2) | (uint64_t)(bp_col - 2);
	key |= size_code << (MAX_ROW * MAX_COL);

	auto it = cache.find(key);
	if (it == cache.end()) {
		Ctx x;
		x.V = 0;
		for (int i = 0; i < MAX_ROW; ++i)
			for (int j = 0; j < MAX_COL; ++j) x.id[i][j] = -1;
		for (int i = 0; i < bp_row; ++i)
			for (int j = 0; j < bp_col; ++j)
				if (!(bp_map[i] & (1 << j))) {
					x.id[i][j] = x.V;
					x.nr[x.V] = i;
					x.nc[x.V] = j;
					++x.V;
				}
		for (int i = 0; i < x.V; ++i) x.match[i] = -1;
		// 只从偶校验格出发增广，顺序与原实现相同
		for (int u = 0; u < x.V; ++u) {
			if (((x.nr[u] + x.nc[u]) & 1) == 0) {
				x.vis = 0;
				augment(x, u);
			}
		}
		Entry e;
		e.n = 0;
		for (int v = 0; v < x.V; ++v) {
			if (x.match[v] < 0) continue;
			const int u = x.match[v];
			const int r1 = x.nr[u], c1 = x.nc[u];
			const int r2 = x.nr[v], c2 = x.nc[v];
			if (std::abs(r1 - r2) + std::abs(c1 - c2) != 1) continue;
			int r, c;
			bool rot;
			if (r1 == r2) { rot = false; r = r1; c = std::min(c1, c2); }
			else          { rot = true;  r = std::min(r1, r2); c = c1; }
			e.r[e.n] = (uint8_t)r;
			e.c[e.n] = (uint8_t)c;
			e.rot[e.n] = (uint8_t)rot;
			++e.n;
		}
		it = cache.emplace(key, e).first;
	}

	const Entry& e = it->second;
	if (need > (int)e.n) return false;

	clear_all_dom();
	for (int i = 0; i < need; ++i)
		place(ITEMTYPE_DOM, e.rot[i] != 0, e.r[i], e.c[i]);
	return true;
}

} // namespace DomFast


// DFS 搜索可行摆法
// 调用前应保证物品总格数不超过背包总容量
// 有解，return true，bp_map, bp_placement 会记录一种可行摆法，但不包括 unit
// 无解，return false

// type: 当前处理的物品类型
// cnt: 放置 type 的第 cnt 个 
// rotate: 是否开始尝试旋转当前 type 
// row: 开始搜索的起始行
// col: 开始搜索的起始列
// 无解时 bp_map, bp_placement 保持调用前状态
/*
同 type 物品严格按 (rotate, row, col) 字典序先后放置
从所给摆放的字典序"后继"开始尝试
新类型应传入 (false,0,-1)，同类型传入应上次放置
可以预先改动 bp_map 以让该函数在部分格固定占用条件下求解
*/
bool dfs(int type, int cnt, bool rotate, int row, int col){
	// 总格数允许，则 unit 直接放置在剩余空位即可
	if(type == ITEMTYPE_UNIT) return true;
	
	// 至少有 3 个 dom 时用 Hungarian 求解
	// 可以保证不会 dom 不会混合 DFS 和 Hungarian 求解
	if(type == ITEMTYPE_DOM && cnt==1 && item[ITEMTYPE_DOM] >= 3)
		return DomFast::check(item[ITEMTYPE_DOM]);
	
	// 进入下一个 type
	if(cnt > item[type])
		return dfs(type + 1, 1, false, 0, -1);
	
	// 物品宽/高
	// 未旋转: 宽占 row 维，高占 col 维
	int w = ITEMTYPE_SIZE[type][0], h = ITEMTYPE_SIZE[type][1];
	// 尝试未旋转
	if(!rotate){
		// 按严格字典序从 (row, col) 开始
		// 只循环不超出背包边界的部分
		for(int i = row; i <= bp_row - w; ++i)
			for(int j = (i==row ? col+1 : 0); j <= bp_col - h; ++j)
				// 尝试放置，递归/回溯
				if(place(type, false, i, j)){
					if(dfs(type, cnt+1, false, i, j)) return true;
					clear(type, false, i, j);
				}
		// 尝试旋转，row, col 应回到极小字典序
		row = 0; col = -1;
	}
	// 尝试旋转(w == h 时无需旋转)
	if(w != h){
		for(int i = row; i <= bp_row - h; ++i)
			for(int j = (i==row ? col+1 : 0); j <= bp_col - w; ++j)
				if(place(type, true, i, j)){
					if(dfs(type, cnt+1, true, i, j)) return true;
					clear(type, true, i, j);
				}
	}
	// 待放置物品的所有摆法都无解
	return false;
}

// 应用旋转对称性优化搜索，在空背包中装入 item 物品集
// 需保证至少存在一个物品
// 会先清空 bp_map, bp_placement
bool dfs(){
	memset(bp_map, 0, sizeof(bp_map));
	memset(bp_placement, 0, sizeof(bp_placement));
	int type = 1;
	while(!item[type]) ++type;
	// 仅有 unit 物品，显然有解
	if(type >= ITEMTYPE_UNIT) return true;
	
	int w = ITEMTYPE_SIZE[type][0], h = ITEMTYPE_SIZE[type][1];
	// 理论表明应该保留严格同类物品 DFS 顺序(效率提升，正确性 TODO)
	if(w <= bp_row && h <= bp_col){ // 避免负数遇到向 0 取整问题，下同
		// 由对称性只需尝试左上角的放置
		for(int i = 0; i <= ((bp_row-w)>>1); ++i)
			for(int j = 0; j <= ((bp_col-h)>>1); ++j){
				place(type, false, i, j);
				if(dfs(type, 2, false, i, j)) return true; // 同类保序 
				clear(type, false, i, j);
			}
	}
	// 旋转
	if(w != h && w <= bp_row && h <= bp_col){
		for(int i = 0; i <= ((bp_row-h)>>1); ++i)
			for(int j = 0; j <= ((bp_col-w)>>1); ++j){
				place(type, true, i, j);
				if(dfs(type, 2, true, i, j)) return true; // 同类保序 
				clear(type, true, i, j);
			}
	}
	return false;
}

// 由
// ===== 对外求解入口 =====
// 外部一律调用本函数，不要直接调 dfs()
// 常规编译：等价于 dfs()
// 定义 DFBS_TAB：先查硬编码答案表，命中直接返回，未命中再走 dfs()
#ifdef DFBS_TAB
// 应用硬编码答案：0=无解，否则按下标取摆法
static inline bool apply_hard(int idx){
	memset(bp_map, 0, sizeof(bp_map));
	memset(bp_placement, 0, sizeof(bp_placement));
	const unsigned a = HardTable::ANS[idx];
	if(a == 0) return false;
	const uint8_t* p = HardTable::PLACE + (size_t)(a - 1) * 45;
	for(int i = 0; i < bp_row; ++i){
		for(int j = 0; j < bp_col; ++j){
			const uint8_t v = p[i * 9 + j];
			if(!v) continue;
			bp_placement[i][j] = v;
			const int t = v & 0b1111;
			const bool rot = v & 0b10000;
			const int h = ITEMTYPE_SIZE[t][rot?1:0];
			const int w = ITEMTYPE_SIZE[t][rot?0:1];
			for(int dr = 0; dr < h; ++dr)
				for(int dc = 0; dc < w; ++dc)
					bp_map[i + dr] |= 1 << (j + dc);
		}
	}
	return true;
}
#endif

bool solve(){
#ifdef DFBS_TAB
	const int idx = HardTable::find(HardTable::make_key(bp_row, bp_col, item));
	if(idx >= 0) return apply_hard(idx);
#endif
	return dfs();
}

} // Close DFBS_DFSSolver
