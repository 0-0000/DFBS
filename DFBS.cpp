#include <cstring>

#include <chrono>
using namespace std::chrono;

#include "DFBS.hpp"

inline bool parse_need(const char* buffer) {
	// 跳过所有的空白、'\r'、'\n'，若直接到结尾则认为是空行
	const char* p = buffer;
	while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
	if (*p == '\0') return false;
	
	p = buffer;  // 回到开头重新解析
	while (*p) {
		// 跳过空白和换行
		while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
		if (*p == '\0') break;
		
		int a = 0;
		while (*p >= '0' && *p <= '9') {
			a = a * 10 + (*p - '0');
			++p;
		}
		
		// 跳过空白，期望 '*'
		while (*p == ' ' || *p == '\t') ++p;
		if (*p != '*') {
			// 格式错误：跳过直到下一个空白
			while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') ++p;
			continue;
		}
		++p; // 跳过 '*'
		
		// 跳过空白
		while (*p == ' ' || *p == '\t') ++p;
		int b = 0;
		while (*p >= '0' && *p <= '9') {
			b = b * 10 + (*p - '0');
			++p;
		}
		
		if(a > b) std::swap(a, b);
		if(a < 0 || a > 4 || b < 0 || b > 6) continue;
		int type = SIZE_ITEMTYPE[a][b];
		if(type) ++DFBS_BPSolver::item[type];
	}
	return true;
}

char map[9][5];

bool interact(){
	printf("输入背包类型(输入 0 退出): ");
	int bp = 0;
	while(true){
		scanf("%d", &bp);
		if(bp == 0) return false;
		if(bp < 0 || bp > DFBP_COUNT)
			printf("错误的背包类型，重新输入: ");
		else break;
	}
	
	int bw = DFBP_SIZE[bp][0], bh = DFBP_SIZE[bp][1];
	char buffer[512];
	fgets(buffer, sizeof(buffer), stdin); // 丢弃多余行
	while(true){
		printf("输入物品(a*b a*b c*d)，空行退出:\n"); 
		if(!fgets(buffer, sizeof(buffer), stdin)) break;
		
		auto st = steady_clock::now();
		// Start Timing
		memset(DFBS_BPSolver::item, 0, sizeof(DFBS_BPSolver::item));
		memset(DFBS_BPSolver::bp_placement, 0, sizeof(DFBS_BPSolver::bp_placement));
		
		if(!parse_need(buffer)) break;
		bool res = DFBS_BPSolver::query(bp);
		if(res){
			memset(map, 0, sizeof(map));
			char ch = 'a';
			for(int i = 0; i < bw; ++i){
			for(int j = 0; j < bh; ++j){
				Placement pc = DFBS_BPSolver::bp_placement[i][j];
				if(pc & 0b1111){
				
				for(int i2 = i; i2 < i + ITEMTYPE_SIZE[pc&0b1111][pc&0b10000?1:0]; ++i2){
				for(int j2 = j; j2 < j + ITEMTYPE_SIZE[pc&0b1111][pc&0b10000?0:1]; ++j2){
					map[i2][j2] = ch;
				}
				}
				++ch;
				
				}
			}
			}
		}
		// End Timing
		auto ns = duration_cast<nanoseconds>(steady_clock::now()-st).count();
		if(res){
			printf("有解，花费 %lluns\n", ns);
			for(int i = 0; i < bw; ++i){
				for(int j = 0; j < bh; ++j){
					putchar(map[i][j]?map[i][j]:'.');
				}
				putchar('\n');
			}
		}else{
			printf("无解，花费 %lluns\n", ns);
		}
	}
	return true;
}

int main(){
	system("chcp 65001"); // 设置控制台 UTF-8 编码
	const char* msg = DFBS_Query::init();
	if(msg){
		fprintf(stderr, "Initialization failed. Error Message: %s\n", msg);
		return 100;
	}
	
	for(int i = 1; i <= DFBP_COUNT; ++i){
		printf("背包类型 %2d: %s\n", i, DFBP_NAME[i]);
	}
	printf("有效物品规格 a*b，允许转置：\n");
	for(int i = 1; i <= ITEMTYPE_COUNT; ++i){
		printf("%d*%d ", ITEMTYPE_SIZE[i][0], ITEMTYPE_SIZE[i][1]);
	}
	putchar('\n');
	while(interact());
	return 0;
}
