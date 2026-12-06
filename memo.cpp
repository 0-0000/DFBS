// memo.cpp — 枚举全部极大态并生成 DFBS.dat (结构对齐 itemorder/memo.cpp)
// 编译: g++ -O3 -std=c++17 -Wall -o memo.exe memo.cpp
// 用法: memo.exe [输出文件, 默认 DFBS.dat]
//
// 三层结构:
//   defs.h / memo.hpp  公共常量与压缩格式 (BPData_S)
//   dfs.hpp            搜索模块 DFBS_DFSSolver: 给规格+物品数量, solve() 出解
//   memo.cpp (本文件)  用 solve() 枚举极大态, 写 DFBS.dat
//
// 枚举语义与 itemorder 一致:
//   add(type)    = ++item[type]; solve(); 有解 last-=面积, 无解 --item[type]
//   remove(type) = --item[type]; last+=面积
//   enumrate     = 每类先递归 0 个, 再逐个 add, 失败即撤回剪枝 (可解性单调);
//                  dom 层贪心加到放不下, 记录极大态 + 摆放见证。
// 关键不变量: enumrate(type) 退出时把求解器 bp_placement 恢复为进入时的见证,
//   使逐件 add 的快速路径始终拿到正确种子 (保正确, 且省去大量重解)。

#include <cstdio>
#include <cstring>
#include <chrono>
#include <vector>
#include <algorithm>
using namespace std;
using namespace std::chrono;

#include "memo.hpp"
#include "dfs.hpp"

FILE* file;
int last;                       // 矩形背包剩余格数
int recttype;                   // 当前矩形背包类型
int memo_cnt[RECTTYPE_COUNT+1]; // 各类型记忆状态数
vector<uint64_t> dfs_cost;      // 每次 solve 耗时 (us)

// 尝试添加一个 type 物品, 返回是否有解
bool add(int type){
	++DFBS_DFSSolver::item[type];
	auto st = steady_clock::now();
	bool res = DFBS_DFSSolver::solve();
	auto ns = duration_cast<nanoseconds>(steady_clock::now() - st).count();
	dfs_cost.push_back((uint64_t)(ns / 1000));
	if(res){
		last -= ITEMTYPE_SIZE[type][0] * ITEMTYPE_SIZE[type][1];
		return true;
	}else{
		--DFBS_DFSSolver::item[type];
		return false;
	}
}
// 移除一个 type 物品 (须保证存在)
inline void remove(int type){
	--DFBS_DFSSolver::item[type];
	last += ITEMTYPE_SIZE[type][0] * ITEMTYPE_SIZE[type][1];
}

// 记录用摆放见证 (与求解器工作缓冲分离, 同 itemorder)
Placement bp_placement[MAX_ROW][MAX_COL];

// 缓冲一条极大态记录, 写出前按 id 排序 (面积降序枚举 != id 序, 二分查找要求 id 升序)
struct Rec34 { uint64_t id; BPData_S ds; };
static vector<Rec34> g_recs;
static void emit_record(){
	uint64_t id = (uint64_t)recttype << 60;
	for(int t = 1; t <= 12; ++t) id |= (uint64_t)DFBS_DFSSolver::item[t] << (56 - 4*(t-1));
	id |= (uint64_t)DFBS_DFSSolver::item[ITEMTYPE_DOM];
	BPData_S ds(DFBS_DFSSolver::item, (Placement*)bp_placement);
	g_recs.push_back({id, ds});
	++memo_cnt[recttype];
}
static void flush_records(){
	sort(g_recs.begin(), g_recs.end(), [](const Rec34& a, const Rec34& b){ return a.id < b.id; });
	for(const Rec34& r : g_recs) fwrite(&r.ds, sizeof(BPData_S), 1, file);
	g_recs.clear();
}

// 枚举顺序: defs.h 已按面积降序 (搜索最优序) 编号, 故 1..12 恒等序即最优。
// 此时枚举序 = id 序, 记录天然升序 (flush 仍排序作保险)。
static const int ORD[12] = {1,2,3,4,5,6,7,8,9,10,11,12};

// 枚举当前矩形背包下前 12 类物品数量, 最后极大化 dom, 写一条极大态
// pos: ORD 中的位置 (0..11); pos==12 进入 dom 层
void enumrate(int pos){
	if(pos == 12){
		// dom 层: 极大化 1*2。贪心一次性填到面积上界 maxc; 若未达上界,
		// 自上而下重解探测真实极大 k* (单调性保证 = 自下而上), 避免逐件碎片化重解。
		Placement save[MAX_ROW][MAX_COL];
		memcpy(save, DFBS_DFSSolver::bp_placement, sizeof(save));
		int maxc = last/2;
		int kff = DFBS_DFSSolver::greedy_dom(maxc);   // 贪心可达下界, 改 bp_placement
		int k = kff;
		if(kff < maxc){
			for(k = maxc; k >= kff+1; --k){
				DFBS_DFSSolver::item[ITEMTYPE_DOM] = k;
				if(DFBS_DFSSolver::solve()) break;     // 有解, bp_placement 为 k 个 dom 见证
			}
			// 全失败 => k==kff, 真实极大即贪心值; 失败 solve 不改 bp_placement,
			// 故 bp_placement 仍是贪心 kff 见证, 无需额外恢复。
		}
		DFBS_DFSSolver::item[ITEMTYPE_DOM] = k;
		memcpy(bp_placement, DFBS_DFSSolver::bp_placement, sizeof(bp_placement));
		emit_record();
		DFBS_DFSSolver::item[ITEMTYPE_DOM] = 0;
		memcpy(DFBS_DFSSolver::bp_placement, save, sizeof(save));
		return;
	}
	int type = ORD[pos];
	Placement save[MAX_ROW][MAX_COL];
	memcpy(save, DFBS_DFSSolver::bp_placement, sizeof(save));
	enumrate(pos + 1);                  // type 类放 0 个 (退出时已恢复见证)
	int w = ITEMTYPE_SIZE[type][0], h = ITEMTYPE_SIZE[type][1];
	int max_cnt = last / (w*h);
	for(int i = 1; i <= max_cnt; ++i){
		if(add(type)){
			enumrate(pos + 1);          // type 类放 i 个 (退出时恢复到 add i 后见证)
		}else{
			while(--i) remove(type);    // 放不下 max_cnt 个, 撤回所有 type
			memcpy(DFBS_DFSSolver::bp_placement, save, sizeof(save));
			return;
		}
	}
	for(int i = 1; i <= max_cnt; ++i) remove(type);
	memcpy(DFBS_DFSSolver::bp_placement, save, sizeof(save));
}

int main(int argc, char** argv){
	const char* target = (argc > 1) ? argv[1] : MEMO_TARGET;
	file = fopen(target, "wb+");
	if(!file){ perror("Open output target file failed."); return 1; }

	// header 预留 15 个 int
	for(recttype = 1; recttype <= RECTTYPE_COUNT; ++recttype)
		fwrite(memo_cnt, sizeof(int), 1, file);

	auto t_all = steady_clock::now();
	int memo_total = 0;
	printf("recttype  规格   状态数   墙钟s\n");
	for(recttype = 1; recttype <= RECTTYPE_COUNT; ++recttype){
		int bp_row = RECTTYPE_SIZE[recttype][0];
		int bp_col = RECTTYPE_SIZE[recttype][1];
		DFBS_DFSSolver::bp_row = bp_row;
		DFBS_DFSSolver::bp_col = bp_col;
		memset(DFBS_DFSSolver::item, 0, sizeof(DFBS_DFSSolver::item));
		memset(DFBS_DFSSolver::bp_placement, 0, sizeof(DFBS_DFSSolver::bp_placement));
		last = bp_row * bp_col;
		memo_cnt[recttype] = 0;
		auto t0 = steady_clock::now();
		enumrate(0);
		flush_records();              // 按 id 排序后写出本包记录
		double wall = duration<double>(steady_clock::now() - t0).count();
		// 回写该背包状态数
		fseek(file, (recttype-1) * sizeof(int), SEEK_SET);
		fwrite(memo_cnt + recttype, sizeof(int), 1, file);
		fseek(file, 0, SEEK_END);
		printf("%2d      %d*%d  %7d  %7.3f\n", recttype, bp_row, bp_col, memo_cnt[recttype], wall);
		fflush(stdout);
		memo_total += memo_cnt[recttype];
	}
	fclose(file);
	double wall_all = duration<double>(steady_clock::now() - t_all).count();

	printf("\n总状态数 %d, 文件 %s 应为 %lld 字节\n",
	       memo_total, target, 60 + (long long)memo_total * 34);
	printf("solve 调用 %lld 次, 总墙钟 %.3fs\n", DFBS_DFSSolver::g_solve_calls, wall_all);
	printf("快速命中 %lld, 完整重解 %lld 次 %.3fs\n",
	       DFBS_DFSSolver::g_fast_ok, DFBS_DFSSolver::g_full_n, DFBS_DFSSolver::g_full_ms/1000);
	// total = 所有 solve 耗时之和; 附 top10
	uint64_t sum = 0;
	for(uint64_t v : dfs_cost) sum += v;
	sort(dfs_cost.begin(), dfs_cost.end());
	size_t n = dfs_cost.size();
	printf("total %.3fs  中位 %.3fms  最大 %.3fms\n",
	       sum/1e6, n ? dfs_cost[n/2]/1000.0 : 0, n ? dfs_cost[n-1]/1000.0 : 0);
	printf("Top10 (ms):");
	for(size_t i = n - min<size_t>(10, n); i < n; i++) printf(" %.3f", dfs_cost[i]/1000.0);
	printf("\n");
	return 0;
}