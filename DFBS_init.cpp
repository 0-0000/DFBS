#include <cstring>
#include <cstdio>
#include <cctype>
#include <vector>
#include <tuple>
#include <unordered_map>
#include <cstdlib>
#include "DFBS.h"
using namespace std;
FILE* file;

int icnt[15]; // 物品数量
int m, n; // 背包规格
int mp[5]; // 压位的背包占用图
int last; // 背包剩余格数
int pc[5][9], pc_tmp[5][9]; // 放置记录，仅存左上角的物品属性 <rotate,type>

// 判断能否以 (row,col) 为左上角放置 <rotate,type> 的物品
// 如果可以，在 mp 上覆盖，并在 pc 上记录放置
inline bool place(int type, bool rotate, int row, int col){
	int flag = 0;
	int mask = ((1<<(itemtype_size[type][rotate?0:1]))-1)<<col;
	for(int i=0; i<itemtype_size[type][rotate?1:0]; ++i)
		flag |= mp[row+i]&mask;
	if(flag) return false;
	pc[row][col] = type|(rotate?1<<4:0);
	for(int i=0; i<itemtype_size[type][rotate?1:0]; ++i)
		mp[row+i] |= mask;
	return true;
}
// 以 (row,col) 为左上角清除 <rotate,type> 的物品覆盖的位置，并移除 (row,col) 上的放置记录
inline void clear(int type, bool rotate, int row, int col){
	pc[row][col] = 0;
	int mask = ~(((1<<(itemtype_size[type][rotate?0:1]))-1)<<col);
	for(int i=0; i<itemtype_size[type][rotate?1:0]; ++i)
		mp[row+i] &= mask;
}

// 匈牙利算法尝试在背包剩余系中完成 1*2 物品的摆放
namespace Hungarian{
	struct OneX2Cache {
		int max_cnt;
		vector<tuple<int,int,bool>> placements; // (行, 列, 是否旋转)
	};
	static unordered_map<uint64_t, OneX2Cache> memo_1x2;
	// 构建缓存键：基于 (m, n, mp 位图)
	static uint64_t build_key() {
		uint64_t key = 0;
		for (int i = 0; i < 5; ++i) {
			key |= (uint64_t)(mp[i] & 0x1FF) << (9 * i);
		}
		uint64_t size_code = ((uint64_t)(m - 2) << 2) | (n - 2);
		key |= size_code << 45;
		return key;
	}
	// 清除所有已放置的 1*2（根据 pc 记录）
	static void clear_all_1x2() {
		for (int i = 0; i < m; ++i) {
			for (int j = 0; j < n; ++j) {
				int val = pc[i][j];
				if ((val & 0x1F) == 13) { // 类型 13 表示 1×2
					bool rotate = (val & (1 << 5)) != 0;
					clear(13, rotate, i, j);
				}
			}
		}
	}
	// 检查能否放置 need 个 1*2，若能，则实际放置 need 个（从最大匹配中取前 need 个），更新 mp 和 pc
	// 若不能，则从 mp 和 pc 中撤回 1*2 物品的的放置
	bool check_only_1x2(int need) {
		if (need == 0) return true;
		uint64_t key = build_key();
		auto it = memo_1x2.find(key);
		int max_cnt;
		vector<tuple<int,int,bool>> placements;
		if (it != memo_1x2.end()) {
			max_cnt = it->second.max_cnt;
			placements = it->second.placements;
		} else {
			// ---- 计算最大匹配（匈牙利算法） ----
			// 收集空格
			int id[5][9];
			memset(id, -1, sizeof(id));
			vector<pair<int,int>> nodes;
			for (int i = 0; i < m; ++i) {
				for (int j = 0; j < n; ++j) {
					if (!(mp[i] & (1 << j))) {
						id[i][j] = nodes.size();
						nodes.push_back({i, j});
					}
				}
			}
			int V = nodes.size();
	
			// 建二分图（左部：偶数格，右部：奇数格）
			vector<vector<int>> adj(V);
			int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
			for (auto [r, c] : nodes) {
				if ((r + c) % 2 == 0) {
					for (auto [dr, dc] : dirs) {
						int nr = r + dr, nc = c + dc;
						if (nr >= 0 && nr < m && nc >= 0 && nc < n && id[nr][nc] != -1) {
							adj[id[r][c]].push_back(id[nr][nc]);
						}
					}
				}
			}
	
			// 匈牙利算法求最大匹配
			vector<int> match(V, -1);
			auto dfs_hungary = [&](auto&& self, int u, vector<int>& vis) -> bool {
				for (int v : adj[u]) {
					if (vis[v]) continue;
					vis[v] = 1;
					if (match[v] == -1 || self(self, match[v], vis)) {
						match[v] = u;
						return true;
					}
				}
				return false;
			};
	
			for (int u = 0; u < V; ++u) {
				if ((nodes[u].first + nodes[u].second) % 2 == 0) {
					vector<int> vis(V, 0);
					dfs_hungary(dfs_hungary, u, vis);
				}
			}
	
			// 提取匹配边，转为 1×2 摆放信息
			for (int v = 0; v < V; ++v) {
				if (match[v] != -1) {
					int u = match[v];
					int r1 = nodes[u].first, c1 = nodes[u].second;
					int r2 = nodes[v].first, c2 = nodes[v].second;
					if (abs(r1 - r2) + abs(c1 - c2) != 1) continue;
					bool rotate;
					int r, c;
					if (r1 == r2) {          // 水平
						rotate = false;
						r = r1;
						c = min(c1, c2);
					} else {                 // 垂直
						rotate = true;
						r = min(r1, r2);
						c = c1;
					}
					placements.push_back({r, c, rotate});
				}
			}
			max_cnt = placements.size();
	
			// 存入缓存
			memo_1x2[key] = {max_cnt, placements};
		}
	
		// 判断需求是否满足
		if (need > max_cnt) {
			return false;
		}
	
		// ---- 实际放置 need 个 1×2 ----
		// 先清除所有已有的 1×2（避免残留）
		clear_all_1x2();
	
		// 放置前 need 个匹配的 1×2
		for (int i = 0; i < need; ++i) {
			auto [r, c, rot] = placements[i];
			place(13, rot, r, c);
		}
	
		return true;
	}
}

// 使用 DFS 搜索一种摆法
// 调用前需保证物品总格数不超过背包
// 如果成果找到结果，除 1*1 物品，所有物品放置需在 mp, pc 中记录
// 如果没有找到成果，则 mp, pc 会被清 0
namespace DFS{
	// type: 当前处理的物品形状 type
	// cnt: 这是该 type 的第几个物品 
	// rotate: 是否开始尝试旋转当前 type 
	// row: 当前 type+旋转 的起始行
	// col: ……起始列
	// 同 type 物品在 dfs 中严格按 (rotate,row,col) 字典序先后放置
	bool dfs(int type, int cnt, bool rotate, int row, int col){
		if(type>=14) return true; // 总格数已验证，到 1*1 物品直接判断有解
		if(type==13 && cnt==1 && icnt[13]>=3) // 至少有 3 个 1*2 物品时尝试匈牙利算法
			return Hungarian::check_only_1x2(icnt[13]);
		if(cnt>icnt[type]) return dfs(type+1, 1, false, 0, -1); // 到下一个 type 物品
		int w = itemtype_size[type][0], h = itemtype_size[type][1];
		// 尝试未旋转
		if(!rotate){ // rotate 按严格字典序
			int i_max = m-w, j_max = n-h; // 根据背包规格的放置边界
			for(int i=row; i<=i_max; ++i) // 按严格字典序从 (row, col) 开始
				for(int j=(i==row?col+1:0); j<=j_max; ++j)
					if(place(type, false, i, j)){ // 尝试放置
						// 放置成功，进一步 dfs 搜索
						if(dfs(type, cnt+1, false, i, j)) return true;
						clear(type, false, i, j); // 失败则撤回这次放置
					}
			row = 0; col = -1;// 重置旋转态起始位
		}
		// 尝试旋转
		if(w!=h){ // w=h 时无需旋转，默认它们无旋转
			int i_max = m-h, j_max = n-w;
			for(int i=row; i<=i_max; ++i)
				for(int j=(i==row?col+1:0); j<=j_max; ++j)
					if(place(type, true, i, j)){
						if(dfs(type, cnt+1, true, i, j)) return true;
						clear(type, true, i, j);
					}
		}
		// 待加入物品的所有摆法都搜索不到解，无解
		return false;
	}
	// 应用旋转对称性减少搜索状态数
	// 需保证至少存在一个物品
	bool dfs(){
		memset(mp, 0, sizeof(mp));
		memset(pc, 0, sizeof(pc));
		int type = 1;
		while(!icnt[type]) ++type;
		if(type>=14) return true; // 仅 1*1 物品，直接判断有解
		int w = itemtype_size[type][0], h = itemtype_size[type][1];
		// 理论表明应该保留严格同类物品 DFS 顺序 
		if(m>=w && n>=h){ // 避免负数遇到向 0 取整问题，下同
			int i_max = (m-w)/2, j_max = (n-h)/2;
			for(int i=0; i<=i_max; ++i)
				for(int j=0; j<=j_max; ++j){
					place(type, false, i, j);
					if(dfs(type, 2, false, i, j)) return true; // 同类保序 
					clear(type, false, i, j);
				}
		}
		// 旋转 
		if(w!=h && m>=h && n>=w){
			int i_max = (m-h)/2, j_max = (n-w)/2;
			for(int i=0; i<=i_max; ++i)
				for(int j=0; j<=j_max; ++j){
					place(type, true, i, j);
					if(dfs(type, 2, true, i, j)) return true; // 同类保序 
					clear(type, true, i, j);
				}
		}
		return false;
	}
}

// 尝试对于当前物品数目，再添加一个 a*b 的物品，输出是否有解
// 如果成功，mp, pc 应该是一种有效解的状态，否则应该撤回影响(mp 除外)
bool add(int a, int b){
	if(a*b>last) return false; // 保证物品总格数不超过背包
	int type = get_itemtype(a, b);
	++icnt[type];
	last -= a*b;
	memcpy(pc_tmp, pc, sizeof(pc));
	if(DFS::dfs()){
		return true;
	}else{ // 撤回影响(mp 除外)
		--icnt[type];
		last += a*b;
		memcpy(pc, pc_tmp, sizeof(pc));
		return false;
	} 
}
// 移除一个 a*b 的物品，如果不存在这样的1个物品则忽略
void remove(int a, int b){
	int type = get_itemtype(a, b);
	if(icnt[type]){
		last += a*b;
		--icnt[type];
	}
}

int dcnt; // 当前背包规格的记忆化总状态数
// 枚举当前背包规格下前 12 种物品的可能数量，最后极大化 1*2 物品数量
// 并向 DFBS.dat 末尾添加这个状态
// 回溯时，撤回所有 type 物品的放置
void enumrate(int type){
	if(type==13){
		int max_cnt = last/2, i;
		for(i=1; i<=max_cnt; ++i){
			// 不能直接匈牙利算法求最大匹配 
			// 最大的 1*2 摆放不一定是当前摆法贡献的，可能需要调整之前物品的摆放 
			if(!add(1,2)) break;
		}
		// 一个应该记录的状态
		++dcnt;
		SerializedData sd(icnt, (int*)pc);
		fwrite(&sd, sizeof(SerializedData), 1, file);
		// 撤回本步放置的所有 1*2 物品
		while(--i) remove(1,2);
		return;
	}
	enumrate(type+1); // type 类物品放 0 个
	int w = itemtype_size[type][0], h = itemtype_size[type][1];
	int max_cnt = last/(w*h); // 提前总格数剪枝
	for(int i=1; i<=max_cnt; ++i){
		bool res = add(w, h);
		if(res){
			enumrate(type+1); // type 类物品放置 i 个
		}else{
			while(--i) remove(w,h); // 不能真的放下 max_cnt 个，撤回 type 的所有放置
			return;
		}
	}
	// 能放下 max_cnt 个，撤回这些放置
	for(int i=1; i<=max_cnt; ++i) remove(w, h);
}

int main(){
	file = fopen("DFBS.dat", "wb+");
	if(!file){perror("Open DFBS.dat failed.\n"); return 1;}
	// 文件头预留 15 个 int 表示 15 种背包的记忆化状态数
	for(int i=1; i<16; ++i) fwrite(&dcnt, sizeof(int), 1, file);
	for(int i=1; i<16; ++i){
		m = backpacktype_size[i][0];
		n = backpacktype_size[i][1];
		last = m*n;
		dcnt = 0;
		enumrate(1);
		// 跳转到开头写下记忆化状态数，然后回到结尾
		fseek(file, (i-1)*sizeof(uint32_t), SEEK_SET);
		fwrite(&dcnt, sizeof(int), 1, file);
		fseek(file, 0, SEEK_END);
		
		printf("%d*%d-cnt:%d\n",m,n,dcnt);
	}
	fclose(file);
	return 0;
}
