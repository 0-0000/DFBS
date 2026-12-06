#include <cstdio>
#include <vector>
#include <cstring>
#include <algorithm>
#include <chrono>
#include "DFBS.h"
using namespace std;
using namespace std::chrono;

// 15 种背包规格的记忆化状态数；总状态数
int dat_cnt[16], tot;
// 文件头 15 个 int 表示背包规格对应的状态数
constexpr int header_size = 15*sizeof(int);
vector<SerializedData> sdat; // 从 DFBS.dat 读取所有序列化的记忆化状态
vector<Data> dat; // 用于查询的记忆化状态
int icnt[15]; // 14 种物品的数量
// 用于输出解，同一字符表示同一物品，'\0' 输出为 ' '
char mp[5][9];

extern const char* bpdetail[27];
extern const int bpsize[27][2];
using SolveFunc = bool (*)(void);
extern const SolveFunc bpsolve[27];

inline int parse_need(const char* buffer) {
	// 跳过所有的空白、'\r'、'\n'，若直接到结尾则认为是空行
	const char* p = buffer;
	while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
	if (*p == '\0') return -1;

	int need = 0;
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

		if (a > b) { int t = a; a = b; b = t; }

		int type = get_itemtype(a, b);
		if (type) {
			++icnt[type];
			need += a * b;
		}
	}
	return need;
}

int main(){
	system("chcp 65001");
	FILE* file = fopen("DFBS.dat", "rb");
	if(!file){perror("Open DFBS.dat failed.\n"); return 1;}
	fseek(file, 0, SEEK_END);
	size_t file_size = ftell(file);
	rewind(file);
	if(file_size < header_size){ // 文件头检查
		fprintf(stderr, "DFBS.dat has invalid header(too short).\n");
		fclose(file);
		return 2;
	}
	// 文件头读取 15 个状态数 
	if(fread(dat_cnt+1, sizeof(int), 15, file)!=15){
		fprintf(stderr, "Failed to read header.\n");
		fclose(file);
		return 3;
	}
	for(int i=1; i<16; ++i) tot += dat_cnt[i];
	size_t expected_size = header_size + tot*sizeof(SerializedData);
	if(file_size < expected_size){
		fprintf(stderr, "File size too small(mismatched header).\n");
		fclose(file);
		return 4;
	}else if(file_size > expected_size){
		fprintf(stderr, "Warning: File size too huge(mismatched header).\n");
	}
	
	// 读取所有序列化的记忆化状态
	sdat.resize(tot);
	int read_cnt = fread(sdat.data(), sizeof(SerializedData), tot, file);
	if(read_cnt != tot){
		fprintf(stderr, "Failed to read data(%d expected, %d actual).\n", tot, read_cnt);
		fclose(file);
		return 5;
	}
	fclose(file);
	file = nullptr;
	
	// 转为 Data，释放 SerializedData
	dat.resize(tot);
	// 第 i+1 个状态，匹配的背包规格 bp；[1, bp) 的状态总和 pre
	for(int i=0,bp=1,pre=0; i<tot; ++i){
		while(i-pre>=dat_cnt[bp]){
			pre += dat_cnt[bp];
			++bp;
		}
		dat[i].placement(bp, sdat[i]);
	}
	sdat.clear(); 
	
	for(int i=1; i<=26; ++i){
		printf("背包类型 %2d:%s\n", i, bpdetail[i]);
	}
	printf("输入背包类型:");
	int bp = 0;
	scanf("%d", &bp);
	if(bp<=0 || bp>=27){
		fprintf(stderr, "错误的背包类型，应该介于 1 到 26，读取到 %d。\n", bp);
		return 6;
	}
	auto solve = bpsolve[bp];
	int bw = bpsize[bp][0], bh = bpsize[bp][1];
	int capacity = bw * bh;
	char buffer[512];
	fgets(buffer, sizeof(buffer), stdin); // 丢弃多余行
	while(true){
		printf("输入物品(a*b a*b c*d)，空行退出:\n"); 
		if(!fgets(buffer, sizeof(buffer), stdin)) break;
		auto st = steady_clock::now();
		memset(icnt, 0, sizeof(icnt));
		memset(mp, 0, sizeof(mp));
		int need = parse_need(buffer);
		if(need == -1) break;
		if(need > capacity){
			puts("无解。");
			continue;
		}
		bool res = solve();
		auto us = duration_cast<nanoseconds>(steady_clock::now()-st).count();
		printf("Duration: %llu\n", us);
		if(res){
			for(int i=0; i<bw; ++i){
				for(int j=0; j<bh; ++j){
					putchar(mp[j][i]?mp[j][i]:'.');
				}
				putchar('\n');
			}
		}else{
			printf("无解。\n");
		}
	}
	return 0;
}

// 列*行
const char* bpdetail[27] = {
	"",
	"斜挎包 2*3",
	"运动背包 2*4",
	"旅行背包 2*5",
	"帆布背囊 5*2",
	"DG运动背包 4*3",
	"轻型户外背包 3*4",
	"露营背包 5*3",
	"战术快拆背包 3*5",
	"突袭战术背包 3*5",
	"大型登山背包 2+2+4*3",
	"3H战术背包 3*6",
	"DASH战术背包 4+4+4*3",
	"GA野战背包 5*4",
	"雨林猎手背包 3*7",
	"MAP侦查背包 4*4+4+4",
	"野战徒步背包 4*5+2+2",
	"D2战术登山背包 4*6",
	"GT1户外登山包 5*5",
	"生存战术背包 6+6+4+4",
	"ALS背负系统 4*5+2+2+2+2",
	"HLS-2重型背包 3+6+3+4*4",
	"D3战术登山包 4*7",
	"GT5野战背包 5*6",
	"D7战术背包 5*7",
	"重型登山包 2+6+2+5*6",
	"GT0重型战术包 5*9",
};
const int bpsize[27][2] = {
	{0,0},{3,2},{4,2},{5,2},{2,5},{3,4},{4,3},{3,5},{5,3},
	{5,3},{4,4},{6,3},{5,4},{4,5},{7,3},{6,4},{6,4},{6,4},
	{5,5},{7,4},{7,4},{7,4},{7,4},{6,5},{7,5},{8,5},{9,5},
};

// solve() 求解前均需保证物品总格数不超出背包
// solve() 前需对 mp 清 0，即使无解，solve() 也可能修改 mp
// solve() 可能修改 icnt

inline bool solve0(){return true;}
// 斜挎包 2*3
bool solve1(){
	// 1*6, 1*5, 1*4
	if(icnt[9] || icnt[10] || icnt[11]) return false;
	char ch = 'a';
	if(icnt[8]){ // 2*3
		mp[0][0]=mp[0][1]=mp[0][2]=mp[1][0]=mp[1][1]=mp[1][2] = ch++;
		return true;
	}
	if(icnt[12]){ // 1*3
		mp[0][0]=mp[0][1]=mp[0][2] = ch++;
		if(icnt[12]==2){ // +1*3
			mp[1][0]=mp[1][1]=mp[1][2] = ch++;
			return true;
		}
		// +1*2
		if(icnt[13]) mp[1][0]=mp[1][1] = ch++;
		// +1*1
		if(icnt[14]) mp[1][2] = ch++;
		return true;
	}
	for(int i=0; i<icnt[13]; ++i) mp[0][i]=mp[1][i] = ch++;
	for(int i=0; i<icnt[14]; ++i) mp[i&1][2-i/2]=ch++;
	return true;
}
// 运动背包 2*4
bool solve2(){
	uint64_t target = Data::GetCnt(1, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<2; ++i){
			for(int j=0; j<4; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 旅行背包 2*5
bool solve3(){ // 2
	uint64_t target = Data::GetCnt(2, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<2; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 帆布背囊 5*2
bool solve4(){ // 2+3
	uint64_t target = Data::GetCnt(2, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<2; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[j][i]){
					if(need1){
						mp[j][i] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[j][i] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[j+j2][i+i2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// DG运动背包 4*3
bool solve5(){ // 4
	uint64_t target = Data::GetCnt(4, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<3; ++i){
			for(int j=0; j<4; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[j][i]){
					if(need1){
						mp[j][i] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[j][i] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[j+j2][i+i2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 轻型户外背包 3*4
bool solve6(){ // 2+4
	uint64_t target = Data::GetCnt(4, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<3; ++i){
			for(int j=0; j<4; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 露营背包 5*3
bool solve7(){ // 4
	uint64_t target = Data::GetCnt(5, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<3; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[j][i]){
					if(need1){
						mp[j][i] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[j][i] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[j+j2][i+i2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 战术快拆背包 3*5
bool solve8(){ // 2+7
	uint64_t target = Data::GetCnt(5, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<3; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 突袭战术背包 3*5
bool solve9(){ // 8
	uint64_t target = Data::GetCnt(5, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<3; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 大型登山背包 2+2+4*3
bool solve10(){ // 5
	char ch = 'a';
	if(icnt[13]){
		mp[0][0]=mp[1][0] = ch++;
		if(--icnt[13]){
			mp[2][0]=mp[3][0] = ch++;
			--icnt[13];
		}else if(icnt[14]){
			mp[2][0] = ch++;
			if(--icnt[14]){
				mp[3][0] = ch++;
				--icnt[14];
			}
		}
	}else{
		for(int i=0; i<4 && icnt[14]; ++i,--icnt[14])
			mp[i][0] = ch++;
	}
	uint64_t target = Data::GetCnt(4, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		for(int i=0; i<3; ++i){
			for(int j=0; j<4; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[j][i+1]){
					if(need1){
						mp[j][i+1] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[j][i+1] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[j+j2][i+i2+1] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 3H战术背包 3*6
bool solve11(){ // 2
	uint64_t target = Data::GetCnt(6, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<3; ++i){
			for(int j=0; j<6; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// DASH战术背包 4+4+4*3
bool solve12(){ // 5+10
	char ch = 'a';
	int last = 8;
	if(icnt[6]){ // 2*2
		mp[0][0]=mp[1][0]=mp[0][1]=mp[1][1] = ch++; last -= 4;
		if(--icnt[6]){ // +2*2
			mp[2][0]=mp[3][0]=mp[2][1]=mp[3][1] = ch++; last -= 4;
			--icnt[6];
		}else if(icnt[13]){ // +1*2
			mp[2][0]=mp[3][0] = ch++; last -= 2;
			if(--icnt[13]){ // +1*2
				mp[2][1]=mp[3][1] = ch++; last -= 2;
				--icnt[13];
			}
		}
	}else{
		switch(min(4, icnt[13])){
			case 4:{mp[2][1]=mp[3][1] = ch++; --icnt[13]; last-=2;}
			case 3:{mp[2][0]=mp[3][0] = ch++; --icnt[13]; last-=2;}
			case 2:{mp[0][1]=mp[1][1] = ch++; --icnt[13]; last-=2;}
			case 1:{mp[0][0]=mp[1][0] = ch++; --icnt[13]; last-=2;}
		}
	}
	switch(min(last, icnt[14])){
		case 8: {mp[0][0]=ch++; --icnt[14];}
		case 7: {mp[1][0]=ch++; --icnt[14];}
		case 6: {mp[0][1]=ch++; --icnt[14];}
		case 5: {mp[1][1]=ch++; --icnt[14];}
		case 4: {mp[2][0]=ch++; --icnt[14];}
		case 3: {mp[3][0]=ch++; --icnt[14];}
		case 2: {mp[2][1]=ch++; --icnt[14];}
		case 1: {mp[3][1]=ch++; --icnt[14];}
	}
	uint64_t target = Data::GetCnt(4, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		for(int i=0; i<3; ++i){
			for(int j=0; j<4; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[j][i+2]){
					if(need1){
						mp[j][i+2] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[j][i+2] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[j+j2][i+i2+2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// GA野战背包 5*4
bool solve13(){ // 4
	uint64_t target = Data::GetCnt(9, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<4; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[j][i]){
					if(need1){
						mp[j][i] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[j][i] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[j+j2][i+i2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 雨林猎手背包 3*7
bool solve14(){ // 2
	uint64_t target = Data::GetCnt(7, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<3; ++i){
			for(int j=0; j<7; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// MAP侦查背包 4*4+4+4
bool solve15(){ // 12
	char ch = 'a';
	int last = 8;
	if(icnt[6]){ // 2*2
		mp[0][4]=mp[1][4]=mp[0][5]=mp[1][5] = ch++; last -= 4;
		if(--icnt[6]){ // +2*2
			mp[2][4]=mp[3][4]=mp[2][5]=mp[3][5] = ch++; last -= 4;
			--icnt[6];
		}else if(icnt[13]){ // +1*2
			mp[2][4]=mp[3][4] = ch++; last -= 2;
			if(--icnt[13]){ // +1*2
				mp[2][5]=mp[3][5] = ch++; last -= 2;
				--icnt[13];
			}
		}
	}else{
		switch(min(4, icnt[13])){
			case 4:{mp[2][5]=mp[3][5] = ch++; --icnt[13]; last-=2;}
			case 3:{mp[2][4]=mp[3][4] = ch++; --icnt[13]; last-=2;}
			case 2:{mp[0][5]=mp[1][5] = ch++; --icnt[13]; last-=2;}
			case 1:{mp[0][4]=mp[1][4] = ch++; --icnt[13]; last-=2;}
		}
	}
	switch(min(last, icnt[14])){
		case 8: {mp[0][4]=ch++; --icnt[14];}
		case 7: {mp[1][4]=ch++; --icnt[14];}
		case 6: {mp[0][5]=ch++; --icnt[14];}
		case 5: {mp[1][5]=ch++; --icnt[14];}
		case 4: {mp[2][4]=ch++; --icnt[14];}
		case 3: {mp[3][4]=ch++; --icnt[14];}
		case 2: {mp[2][5]=ch++; --icnt[14];}
		case 1: {mp[3][5]=ch++; --icnt[14];}
	}
	uint64_t target = Data::GetCnt(8, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		for(int i=0; i<4; ++i){
			for(int j=0; j<4; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 野战徒步背包 4*5+2+2
bool solve16(){ // 10
	char ch = 'a';
	if(icnt[13]){
		mp[0][5]=mp[1][5] = ch++;
		if(--icnt[13]){
			mp[2][5]=mp[3][5] = ch++;
			--icnt[13];
		}else if(icnt[14]){
			mp[2][5] = ch++;
			if(--icnt[14]){
				mp[3][5] = ch++;
				--icnt[14];
			}
		}
	}else{
		for(int i=0; i<4 && icnt[14]; ++i,--icnt[14])
			mp[i][5] = ch++;
	}
	uint64_t target = Data::GetCnt(9, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		for(int i=0; i<4; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// D2战术登山背包 4*6
bool solve17(){ // 2
	uint64_t target = Data::GetCnt(10, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<4; ++i){
			for(int j=0; j<6; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// GT1户外登山包 5*5
bool solve18(){ // 2
	uint64_t target = Data::GetCnt(12, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<5; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 生存战术背包 6+6+4+4
bool solve19(){
	char ch = 'a';
	// 4 个 2*2 分格
	for(int i=0; i<4; ++i){
		int i_ = (i/2)*2, j_ = 4+((i&1)*2);
		if(icnt[6]){ // 2*2
			mp[i_][j_]=mp[i_+1][j_]=mp[i_][j_+1]=mp[i_+1][j_+1] = ch++;
			--icnt[6];
		}else{
			int last = 4;
			if(icnt[13]){ // 1*2
				mp[i_][j_]=mp[i_][j_+1] = ch++; last -= 2;
				if(--icnt[13]){ // +1*2
					mp[i_+1][j_]=mp[i_+1][j_+1] = ch++; last -= 2;
				}
			}
			switch(min(last, icnt[14])){
				case 4: {mp[i_][j_] = ch++; --icnt[14];}
				case 3: {mp[i_][j_+1] = ch++; --icnt[14];}
				case 2: {mp[i_+1][j_] = ch++; --icnt[14];}
				case 1: {mp[i_+1][j_+1] = ch++; --icnt[14];}
			}
		}
	}
	// 2 个 2*3 分格
	for(int i=0; i<2; ++i){
		if(icnt[8]){ // 2*3
			mp[i*2][0]=mp[i*2][1]=mp[i*2][2]=mp[i*2+1][0]=mp[i*2+1][1]=mp[i*2+1][2] = ch++;
			--icnt[8];
		// 对于这个包的 2*3 分格只能有什么装什么，没有额外的分支
		}else if(icnt[6]){ // 2*2
			mp[i*2][0]=mp[i*2][1]=mp[i*2+1][0]=mp[i*2+1][1] = ch++;
			--icnt[6];
			if(icnt[13]){ // +1*2
				mp[i*2][3]=mp[i*2+1][3] = ch++;
				--icnt[13];
			}else if(icnt[14]){ // +1*1
				mp[i*2][3] = ch++;
				if(--icnt[14]){ // +1*1
					mp[i*2+1][3] = ch++;
					--icnt[14];
				}
			}
		}else if(icnt[12]){ // 1*3
			mp[i*2][0]=mp[i*2][1]=mp[i*2][2] = ch++;
			if(--icnt[12]){ // +1*3
				mp[i*2+1][0]=mp[i*2+1][1]=mp[i*2+1][2] = ch++;
				--icnt[12];
			}else if(icnt[13]){ // +1*2
				mp[i*2+1][0]=mp[i*2+1][1] = ch++;
				--icnt[13];
				if(icnt[14]){ // +1*1
					mp[i*2+1][2] = ch++;
					--icnt[14];
				}
			}else{
				for(int i=min(3, icnt[14]); i; --i){
					mp[i*2+1][i-1] = ch++;
					--icnt[14];
				}
			}
		}else{
			int last = 6;
			for(int i=min(3, icnt[13]); i; --i){
				mp[i*2][i-1]=mp[i*2+1][i-1] = ch++;
				last -= 2;
				--icnt[13];
			}
			switch(min(last, icnt[14])){
				case 6: {mp[i*2+1][2] = ch++; --icnt[14];}
				case 5: {mp[i*2][2] = ch++; --icnt[14];}
				case 4: {mp[i*2+1][1] = ch++; --icnt[14];}
				case 3: {mp[i*2][1] = ch++; --icnt[14];}
				case 2: {mp[i*2+1][0] = ch++; --icnt[14];}
				case 1: {mp[i*2][0] = ch++; --icnt[14];}
			}
		}
	}
	for(int i=1; i<=14; ++i){
		if(icnt[i]) return false;
	}
	return true;
}
// ALS背负系统 4*5+2+2+2+2
bool solve20(){ // 12+16
	char ch = 'a';
	int last = 8;
	switch(min(4, icnt[13])){
		case 4: {mp[2][6]=mp[3][6] = ch++; --icnt[13]; last-=2;}
		case 3: {mp[0][6]=mp[1][6] = ch++; --icnt[13]; last-=2;}
		case 2: {mp[2][5]=mp[3][5] = ch++; --icnt[13]; last-=2;}
		case 1: {mp[0][5]=mp[1][5] = ch++; --icnt[13]; last-=2;}
	}
	switch(min(last, icnt[14])){
		case 8: {mp[0][5] = ch++; --icnt[14];}
		case 7: {mp[1][5] = ch++; --icnt[14];}
		case 6: {mp[2][5] = ch++; --icnt[14];}
		case 5: {mp[3][5] = ch++; --icnt[14];}
		case 4: {mp[0][6] = ch++; --icnt[14];}
		case 3: {mp[1][6] = ch++; --icnt[14];}
		case 2: {mp[2][6] = ch++; --icnt[14];}
		case 1: {mp[3][6] = ch++; --icnt[14];}
	}
	uint64_t target = Data::GetCnt(9, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		for(int i=0; i<4; ++i){
			for(int j=0; j<5; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// HLS-2重型背包 3+6+3+4*4
bool solve21(){ // 25
	char ch = 'a';
	// 处理 1*3 隔间
	if(icnt[12]){ // 1*3
		mp[0][0]=mp[0][1]=mp[0][2] = ch++;
		if(--icnt[12]){ // +1*3
			mp[3][0]=mp[3][1]=mp[3][2] = ch++;
			--icnt[12];
		}else if(icnt[13]){ // +1*2
			mp[3][0]=mp[3][1] = ch++;
			--icnt[13];
			if(icnt[14]){
				mp[3][2] = ch++;
				--icnt[14];
			}
		}else{
			for(int i=min(3, icnt[14]); i; --i){
				mp[3][i-1] = ch++;
				--icnt[14];
			}
		}
	}else{
		int last = 6;
		if(icnt[13]){ // 1*2
			mp[0][0]=mp[0][1] = ch++;
			if(--icnt[13]){ // +1*2
				mp[3][0]=mp[3][1] = ch++;
				--icnt[13];
			}
		}
		switch(min(last, icnt[14])){
			case 6: {mp[0][0] = ch++; --icnt[14];}
			case 5: {mp[0][1] = ch++; --icnt[14];}
			case 4: {mp[3][0] = ch++; --icnt[14];}
			case 3: {mp[3][1] = ch++; --icnt[14];}
			case 2: {mp[0][0] = ch++; --icnt[14];}
			case 1: {mp[0][1] = ch++; --icnt[14];}
		}
	}
	// 处理 2*3 隔间
	uint64_t target;
	vector<Data>::iterator it;
	if(icnt[8]){ // 2*3
		mp[1][0]=mp[1][1]=mp[1][2]=mp[2][0]=mp[2][1]=mp[2][2] = ch++;
		--icnt[8];
		target = Data::GetCnt(13, icnt);
		it = lower_bound(dat.begin(), dat.end(), Data(target));
	}else if(icnt[12]){ // 1*3
		mp[1][0]=mp[1][1]=mp[1][2] = ch++; --icnt[12];
		int item3 = 1, item2 = 0, item1 = 0;
		if(icnt[12]){ // +1*3
			item3 = 2;
			mp[2][0]=mp[2][1]=mp[2][2] = ch++; --icnt[12];
		}else if(icnt[13]){ // +1*2
			item2 = 1;
			mp[2][0]=mp[2][1] = ch++; --icnt[13];
			if(icnt[14]){ // +1*1
				item1 = 1;
				mp[2][2] = ch++; --icnt[14];
			}
		}else{ // +1*1(+1*1(+1*1))
			item1 = min(3, icnt[14]);
			for(int i=1; i<=item1; ++i) mp[i][1] = ch++;
			icnt[14] -= item1;
		}
		
		target = Data::GetCnt(8, icnt);
		it = lower_bound(dat.begin(), dat.end(), Data(target));
		if(it== dat.end() || (it->cnt>>5)!=(target>>5)){
			icnt[12] += item3; icnt[13] += item2; icnt[14] += item1;
			ch -= item1+item2+item3;
			if(icnt[6]){ // 尝试 2*2
				mp[1][0]=mp[1][1]=mp[2][0]=mp[2][1] = ch++;
				--icnt[6];
				if(icnt[13]){ // +1*2
					mp[1][2] = mp[2][2] = ch++;
					--icnt[13];
					target = Data::GetCnt(8, icnt);
					it = lower_bound(dat.begin(), dat.end(), Data(target));
					if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
				}else{ // 2*2(+1*1(+1*1))
					int item1 = min(2, icnt[14]);
					mp[1][2]=mp[2][2] = 0;
					for(int i=1; i<=item1; ++i) mp[i][2] = ch++;
					icnt[14] -= item1;
					target = Data::GetCnt(8, icnt);
					it = lower_bound(dat.begin(), dat.end(), Data(target));
					if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
				}
			}else if(icnt[13]>=3){ // 只放 2 个 1*2 必劣上面含 1*3 的摆法或含 2*2 的摆法
				mp[0][0]=mp[1][0] = ch++;
				mp[0][1]=mp[1][1] = ch++;
				mp[0][2]=mp[1][2] = ch++;
				icnt[13] -= 3;
				target = Data::GetCnt(8, icnt);
				it = lower_bound(dat.begin(), dat.end(), Data(target));
				if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
			}else return false;
		}
	}else{
		if(icnt[6]){ // 尝试 2*2
			mp[1][0]=mp[1][1]=mp[2][0]=mp[2][1] = ch++;
			--icnt[6];
			if(icnt[13]){ // +1*2
				mp[1][2] = mp[2][2] = ch++;
				--icnt[13];
				target = Data::GetCnt(8, icnt);
				it = lower_bound(dat.begin(), dat.end(), Data(target));
				if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
			}else{ // 2*2(+1*1(+1*1))
				int item1 = min(2, icnt[14]);
				for(int i=1; i<=item1; ++i) mp[i][2] = ch++;
				icnt[14] -= item1;
				target = Data::GetCnt(8, icnt);
				it = lower_bound(dat.begin(), dat.end(), Data(target));
				if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
			}
		// 有 2*2 但不选一定劣
		}else{
			int last = 6;
			for(int i=min(3, icnt[13]); i; --i){
				mp[0][i-1]=mp[1][i-1] = ch++;
				last -= 2;
				--icnt[13];
			}
			switch(min(last, icnt[14])){
				case 6: {mp[1][0] = ch++; --icnt[14];}
				case 5: {mp[0][0] = ch++; --icnt[14];}
				case 4: {mp[1][1] = ch++; --icnt[14];}
				case 3: {mp[0][1] = ch++; --icnt[14];}
				case 2: {mp[1][2] = ch++; --icnt[14];}
				case 1: {mp[0][2] = ch++; --icnt[14];}
			}
			target = Data::GetCnt(8, icnt);
			it = lower_bound(dat.begin(), dat.end(), Data(target));
			if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
		}
	}
	int need2 = icnt[13], need1 = icnt[14];
	for(int i=0; i<4; ++i){
		for(int j=0; j<4; ++j){
			uint8_t state = it->mp[i*9+j];
			if(!state && !mp[i][j+3]){
				if(need1){
					mp[i][j+3] = ch++;
					--need1;
				}
				continue;
			}
			if(!state) continue;
			if(state == 0b01101 || state == 0b11101){
				if(!need2) {if(need1){mp[i][j+3] = ch++;--need1;}continue;}
				--need2;
			}
			bool rotate = state>>4;
			int type = state & 0b1111;
			for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
				for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
					mp[i+i2][j+j2+3] = ch;
				}
			}
			++ch;
		}
	}
	return true;
}
// D3战术登山包 4*7
bool solve22(){ // 2
	uint64_t target = Data::GetCnt(11, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<4; ++i){
			for(int j=0; j<7; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// GT5野战背包 5*6
bool solve23(){ // 2
	uint64_t target = Data::GetCnt(13, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<5; ++i){
			for(int j=0; j<6; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// D7战术背包 5*7
bool solve24(){ // 2
	uint64_t target = Data::GetCnt(14, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<5; ++i){
			for(int j=0; j<7; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
// 重型登山包 2+6+2+5*6
bool solve25(){ // 16+19
	char ch = 'a';
	// 处理 1*2 隔间
	if(icnt[13]){ // 1*2
		mp[0][0]=mp[0][1] = ch++;
		if(--icnt[13]){ // +1*2
			mp[4][0]=mp[4][1] = ch++;
			--icnt[13];
		}else if(icnt[14]){ // +1*1
			mp[4][0] = ch++;
			if(--icnt[14]){
				mp[4][1] = ch++;
				--icnt[14];
			}
		}
	}else{
		switch(min(4,icnt[14])){
			case 4: {mp[0][0] = ch++; --icnt[14];}
			case 3: {mp[0][1] = ch++; --icnt[14];}
			case 2: {mp[4][0] = ch++; --icnt[14];}
			case 1: {mp[4][1] = ch++; --icnt[14];}
		}
	}
	// 处理 2*3 隔间
	uint64_t target;
	vector<Data>::iterator it;
	if(icnt[8]){ // 2*3
		mp[1][0]=mp[1][1]=mp[2][0]=mp[2][1]=mp[3][0]=mp[3][1] = ch++;
		--icnt[8];
		target = Data::GetCnt(13, icnt);
		it = lower_bound(dat.begin(), dat.end(), Data(target));
	}else if(icnt[12]){ // 1*3
		mp[1][0]=mp[2][0]=mp[3][0] = ch++; --icnt[12];
		int item3 = 1, item2 = 0, item1 = 0;
		if(icnt[12]){ // +1*3
			item3 = 2;
			mp[1][1]=mp[2][1]=mp[3][1] = ch++; --icnt[12];
		}else if(icnt[13]){ // +1*2
			item2 = 1;
			mp[1][1]=mp[2][2] = ch++; --icnt[13];
			if(icnt[14]){ // +1*1
				item1 = 1;
				mp[3][1] = ch++; --icnt[14];
			}
		}else{ // +1*1(+1*1(+1*1))
			item1 = min(3, icnt[14]);
			for(int i=1; i<=item1; ++i) mp[i][1] = ch++;
			icnt[14] -= item1;
		}
		
		target = Data::GetCnt(13, icnt);
		it = lower_bound(dat.begin(), dat.end(), Data(target));
		if(it== dat.end() || (it->cnt>>5)!=(target>>5)){
			icnt[12] += item3; icnt[13] += item2; icnt[14] += item1;
			ch -= item1+item2+item3;
			if(icnt[6]){ // 尝试 2*2
				mp[1][0]=mp[1][1]=mp[2][0]=mp[2][1] = ch++;
				--icnt[6];
				if(icnt[13]){ // +1*2
					mp[3][0] = mp[3][1] = ch++;
					--icnt[13];
					target = Data::GetCnt(13, icnt);
					it = lower_bound(dat.begin(), dat.end(), Data(target));
					if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
				}else{ // 2*2(+1*1(+1*1))
					int item1 = min(2, icnt[14]);
					mp[3][0]=mp[3][1] = 0;
					for(int i=0; i<item1; ++i) mp[3][i] = ch++;
					icnt[14] -= item1;
					target = Data::GetCnt(13, icnt);
					it = lower_bound(dat.begin(), dat.end(), Data(target));
					if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
				}
			}else if(icnt[13]>=3){ // 只放 2 个 1*2 必劣上面含 1*3 的摆法或含 2*2 的摆法
				mp[1][0]=mp[1][1] = ch++;
				mp[2][0]=mp[2][1] = ch++;
				mp[3][0]=mp[3][1] = ch++;
				icnt[13] -= 3;
				target = Data::GetCnt(13, icnt);
				it = lower_bound(dat.begin(), dat.end(), Data(target));
				if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
			}else return false;
		}
	}else{
		if(icnt[6]){ // 尝试 2*2
			mp[1][0]=mp[1][1]=mp[2][0]=mp[2][1] = ch++;
			--icnt[6];
			if(icnt[13]){ // +1*2
				mp[3][0] = mp[3][1] = ch++;
				--icnt[13];
				target = Data::GetCnt(13, icnt);
				it = lower_bound(dat.begin(), dat.end(), Data(target));
				if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
			}else{ // 2*2(+1*1(+1*1))
				int item1 = min(2, icnt[14]);
				for(int i=0; i<item1; ++i) mp[3][i] = ch++;
				icnt[14] -= item1;
				target = Data::GetCnt(13, icnt);
				it = lower_bound(dat.begin(), dat.end(), Data(target));
				if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
			}
		// 有 2*2 但不选一定劣
		}else{
			int last = 6;
			for(int i=min(3, icnt[13]); i; --i){
				mp[i][0]=mp[i][1] = ch++;
				last -= 2;
				--icnt[13];
			}
			switch(min(last, icnt[14])){
				case 6: {mp[1][1] = ch++; --icnt[14];}
				case 5: {mp[1][0] = ch++; --icnt[14];}
				case 4: {mp[2][1] = ch++; --icnt[14];}
				case 3: {mp[2][0] = ch++; --icnt[14];}
				case 2: {mp[3][1] = ch++; --icnt[14];}
				case 1: {mp[3][0] = ch++; --icnt[14];}
			}
			target = Data::GetCnt(13, icnt);
			it = lower_bound(dat.begin(), dat.end(), Data(target));
			if(it== dat.end() || (it->cnt>>5)!=(target>>5)) return false;
		}
	}
	int need2 = icnt[13], need1 = icnt[14];
	for(int i=0; i<5; ++i){
		for(int j=0; j<6; ++j){
			uint8_t state = it->mp[i*9+j];
			if(!state && !mp[i][j+2]){
				if(need1){
					mp[i][j+2] = ch++;
					--need1;
				}
				continue;
			}
			if(!state) continue;
			if(state == 0b01101 || state == 0b11101){
				if(!need2) {if(need1){mp[i][j+2] = ch++;--need1;}continue;}
				--need2;
			}
			bool rotate = state>>4;
			int type = state & 0b1111;
			for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
				for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
					mp[i+i2][j+j2+2] = ch;
				}
			}
			++ch;
		}
	}
	return true;
}
// GT0重型战术包 5*9
bool solve26(){ // 2
	uint64_t target = Data::GetCnt(15, icnt);
	auto it = lower_bound(dat.begin(), dat.end(), Data(target));
	if(it!= dat.end() && (it->cnt>>5)==(target>>5)){
		int need2 = icnt[13], need1 = icnt[14];
		char ch = 'a';
		for(int i=0; i<5; ++i){
			for(int j=0; j<9; ++j){
				uint8_t state = it->mp[i*9+j];
				if(!state && !mp[i][j]){
					if(need1){
						mp[i][j] = ch++;
						--need1;
					}
					continue;
				}
				if(!state) continue;
				if(state == 0b01101 || state == 0b11101){
					if(!need2) {if(need1){mp[i][j] = ch++;--need1;}continue;}
					--need2;
				}
				bool rotate = state>>4;
				int type = state & 0b1111;
				for(int i2=0; i2<itemtype_size[type][rotate?1:0]; ++i2){
					for(int j2=0; j2<itemtype_size[type][rotate?0:1]; ++j2){
						mp[i+i2][j+j2] = ch;
					}
				}
				++ch;
			}
		}
		return true;
	}else return false;
}
const SolveFunc bpsolve[27] = {
	 solve0, solve1, solve2, solve3, solve4, solve5, solve6, solve7, solve8,
	 solve9,solve10,solve11,solve12,solve13,solve14,solve15,solve16,solve17,
	solve18,solve19,solve20,solve21,solve22,solve23,solve24,solve25,solve26,
};
