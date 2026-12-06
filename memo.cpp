// 本代码根据是否指定宏 DFBS_TAB 有两种不同行为
// DFBS_TAB: 需要 include hard_table.hpp，solve 会查表加速
// else: 不需要 hard_table.hpp，solve 完全使用 DFS
//	调试启用时向 DFBS.log 输出遇到的困难问题，用于硬编码问题表

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <chrono>
#include <algorithm>
using namespace std;
using namespace std::chrono;

#include "memo.hpp"
#include "dfs.hpp"

// 记忆化输出目标文件 MEMO_TARGET
FILE* file;
// 调试信息输出目标文件
FILE* debug;

int last; // 矩形背包剩余格数
int recttype; // 当前处理的矩形背包类型
int memo_cnt[RECTTYPE_COUNT+1]; // type 矩形背包的总记忆状态数
// 统计 dfs 花费的时间(us)，仅调试启用时记录
vector<uint64_t> dfs_cost;

// 向 DFBS2.log 输出慢困难问题相关答案用于生成打表
#ifndef DFBS_TAB
// 打表用：只记录较慢的调用，供 gen_hard_table.py 生成查表
const char* TAB_TARGET = "DFBS.log";
// 困难问题的时间阈值
const long long HARDLOG_NS = 10000;   // 10 us
static FILE* g_tablog = nullptr;
static void log_tab(bool res, long long ns){
	if(!g_tablog) return;
	if(ns < HARDLOG_NS) return;
	int32_t row = DFBS_DFSSolver::bp_row, col = DFBS_DFSSolver::bp_col;
	fwrite(&row, 4, 1, g_tablog);
	fwrite(&col, 4, 1, g_tablog);
	int8_t it[15];
	for(int i = 0; i < 15; ++i) it[i] = (int8_t)DFBS_DFSSolver::item[i];
	fwrite(it, 1, 15, g_tablog);
	int8_t r = res ? 1 : 0;
	fwrite(&r, 1, 1, g_tablog);
	uint32_t ns32 = (uint32_t)ns;
	fwrite(&ns32, 4, 1, g_tablog);
	uint8_t pl[45];
	for(int i = 0; i < 5; ++i)
		for(int j = 0; j < 9; ++j)
			pl[i*9+j] = DFBS_DFSSolver::bp_placement[i][j];
	fwrite(pl, 1, 45, g_tablog);
}
#endif

// 尝试添加一个 type 物品，输出是否有解
// 有解则将 last, item, bp_map, bp_placement 更新
// 无解则保持 last, item 不变，但不保证 bp_map, bp_placement 状态
// 调用前必须保证新物品不会超出 last 限制
bool add(int type){
	++DFBS_DFSSolver::item[type];
	auto st = steady_clock::now();
	bool res = DFBS_DFSSolver::solve();
	auto ns = duration_cast<nanoseconds>(steady_clock::now() - st).count();
	if(debug) dfs_cost.push_back((uint64_t)(ns / 1000));
#ifndef DFBS_TAB
	log_tab(res, ns);
#endif
	if(res){
		last -= ITEMTYPE_SIZE[type][0] * ITEMTYPE_SIZE[type][1];
		return true;
	}else{
		--DFBS_DFSSolver::item[type];
		return false;
	}
}
// 移除一个 type 物品，必须保证该 type 物品存在
inline void remove(int type){
	--DFBS_DFSSolver::item[type];
	last += ITEMTYPE_SIZE[type][0] * ITEMTYPE_SIZE[type][1];
}

// 枚举当前矩形背包规格下前 12 种物品的可能数量，最后极大化 dom 数量
// 并向 DFBS.dat 末尾添加这个状态
// 回溯时，撤回所有 type 物品的放置

Placement bp_placement[MAX_ROW][MAX_COL];
 // 摆法的复制，回溯时使用最优摆法
void enumrate(int type){
	if(type == ITEMTYPE_DOM){
		int max_cnt = last/2, i;
		memcpy(bp_placement, DFBS_DFSSolver::bp_placement, sizeof(bp_placement));
		for(i = 1; i <= max_cnt; ++i){
			// 不能直接求最大 dom 
			// 当前摆法可能无法达到最大 dom，可能需要调整现有物品摆放
			/*
			修改 DFS 实现以直接寻找最大 dom 的可能效率提升些微
			大部分困难问题不含 dom 块
			*/
			if(!add(ITEMTYPE_DOM)) break;
			memcpy(bp_placement, DFBS_DFSSolver::bp_placement, sizeof(bp_placement));
		}
		// 应该记忆的极大状态
		++memo_cnt[recttype];
		BPData_S ds(DFBS_DFSSolver::item, (Placement*)bp_placement);
		fwrite(&ds, sizeof(BPData_S), 1, file);
		// 撤回所有 dom
		while(--i) remove(ITEMTYPE_DOM);
		return;
	}
	enumrate(type + 1); // type 类物品放 0 个
	int w = ITEMTYPE_SIZE[type][0], h = ITEMTYPE_SIZE[type][1];
	int max_cnt = last / (w*h); // 只处理 last 允许的数量范围
	for(int i = 1; i <= max_cnt; ++i){
		bool res = add(type);
		if(res){
			enumrate(type+1); // type 类物品放置 i 个
		}else{
			// 不能真的放下 max_cnt 个，撤回所有 type
			while(--i) remove(type);
			return;
		}
	}
	// 能放下 max_cnt 个，撤回这些放置
	for(int i = 1; i <= max_cnt; ++i) remove(type);
}

// 如果向程序传递参数，则启用调试
// 第一个参数将作为调试信息输出目标文件，特别的单个 '/' 将使用标准输出流
// 第二个参数表示需要输出耗时前多少名 dfs 耗时，不指定或输入非法默认 100
int main(int argc, char** argv){
	// 测试，先用 2
	file = fopen(MEMO_TARGET, "wb+");
	if(!file){
		perror("Open output target file failed.\n");
		return 1;
	}
	
	// debug 支持
	int rank = 100;
	if(argc >= 2){
		if(argv[1][0] == '/' && argv[1][1] == '\0'){
			debug = stdout;
		}else{
			debug = fopen(argv[1], "w+");
			if(!debug){
				perror("Open debug output file failed.\n");
				return 2;
			}
		}
		if(argc >= 3){
			rank = atoi(argv[2]);
			if(rank <= 0) rank = 100;
		}
#ifndef DFBS_TAB
		g_tablog = fopen(TAB_TARGET, "wb");
		if(!g_tablog){
			perror("Open tabulation target file failed.\n");
			return 3;
		}
#endif
	}
	
	// header 预留数个 int 表示每种矩形背包的记忆化状态数
	for(recttype = 1; recttype <= RECTTYPE_COUNT; ++recttype)
		fwrite(memo_cnt, sizeof(int), 1, file);
	int memo_total = 0; // 总记忆状态数，等于 memo_cnt 求和
	for(recttype = 1; recttype <= RECTTYPE_COUNT; ++recttype){
		int bp_row = RECTTYPE_SIZE[recttype][0];
		int bp_col = RECTTYPE_SIZE[recttype][1];
		DFBS_DFSSolver::bp_row = bp_row;
		DFBS_DFSSolver::bp_col = bp_col;
		last = bp_row * bp_col;
		memo_cnt[recttype] = 0;
		// 枚举极大记忆状态
		enumrate(1);
		// 跳转到开头写下记忆化状态数，再回到结尾
		fseek(file, (recttype-1) * sizeof(int), SEEK_SET);
		fwrite(memo_cnt + recttype, sizeof(int), 1, file);
		fseek(file, 0, SEEK_END);
		
		if(debug){
			memo_total += memo_cnt[recttype];
			fprintf(debug, "BP %d*%d memo: %5d\n",
				bp_row, bp_col, memo_cnt[recttype]);
		}
	}
	fclose(file); file = nullptr;
#ifndef DFBS_TAB
	if(g_tablog){ fclose(g_tablog); g_tablog = nullptr; }
#endif
	if(debug){
		fprintf(debug, " total memo: %d\n", memo_total);
		fprintf(debug, "total dfs: %llu\n", dfs_cost.size());
		sort(dfs_cost.begin(), dfs_cost.end());
		reverse(dfs_cost.begin(), dfs_cost.end());
		int sup = min(rank, static_cast<int>(dfs_cost.size()));
		int dfs_total = 0;
		for(int i = 0; i != sup; ++i){
			fprintf(debug, "%d %llu\n", i+1, dfs_cost[i]);
		}
		sup = static_cast<int>(dfs_cost.size()); 
		for(int i = 0; i != sup; ++i){
			dfs_total += dfs_cost[i];
		}
		fprintf(debug, "total %d\n", dfs_total);
	}
	return 0;
}
