#include <vector>
#include <algorithm>
#include <cstdio>
using namespace std;

#include "memo.hpp"

// 文件头 15 个 int 表示背包规格对应的状态数
#define HEADER_SIZE (RECTTYPE_COUNT*sizeof(int))

namespace DFBS_Query{

int memo_cnt[RECTTYPE_COUNT+1] = {}; // type 矩形背包的总记忆状态数
int memo_total = 0; // 总记忆状态数，等于 memo_cnt 求和
vector<BPData_S> data_s; // 从 DFBS.dat 读取所有序列化的记忆化状态
vector<BPData> data; // 用于查询的记忆化状态

// 读取 MEMO_TARGET 文件将记忆状态加载到内存中，可以重复执行
// 如果遇到错误，返回错误字符串，不要强行修改
// 如果没有问题则返回 nullptr
const char* init(){
	FILE* file = fopen(MEMO_TARGET, "rb");
	if(!file) return "Open memoization file failed.";
	
	fseek(file, 0, SEEK_END);
	size_t file_size = ftell(file);
	rewind(file);
	if(file_size < HEADER_SIZE){ // 文件头检查
		fclose(file);
		return "Memoization file has invalid header(too short).";
	}
	// 文件头读取 RECTTYPE_COUNT 个状态数 
	if(fread(memo_cnt+1, sizeof(int), RECTTYPE_COUNT, file) != RECTTYPE_COUNT){
		fclose(file);
		return "Failed to read header.";
	}
	
	memo_total = 0;
	for(int i = 1; i <= RECTTYPE_COUNT; ++i) memo_total += memo_cnt[i];
	size_t expected_size = HEADER_SIZE + memo_total * sizeof(BPData_S);
	if(file_size < expected_size){
		fclose(file);
		return "File size too small(mismatched header)";
	}else if(file_size > expected_size){
		// return "Warning: File size too huge(mismatched header).";
	}
	
	// 读取所有序列化的记忆化状态
	data_s.resize(memo_total);
	int read_cnt = fread(data_s.data(), sizeof(BPData_S), memo_total, file);
	if(read_cnt != memo_total){
		fclose(file);
		return "Failed to read data(less than expected).";
	}
	fclose(file);
	file = nullptr;
	
	// 转为 BPData，释放 BPData_S
	data.resize(memo_total);
	// 第 i+1 个状态，匹配的背包规格 bp；[1, bp) 的状态总和 pre
	for(int i=0, bp=1, pre=0; i < memo_total; ++i){
		while(i - pre >= memo_cnt[bp]){
			pre += memo_cnt[bp];
			++bp;
		}
		data[i].emplace(bp, data_s[i]);
	}
	data_s.clear();
	return nullptr;
}

// 对给定的矩形背包类型和物品(不含 unit)数量数组，查询可行解
// 调用前需先 init()，否则认为一定无解
// bptype: 矩形背包类型，必须在 [1, RECTTYPE_COUNT] 内
// item: 前 13 类物品数量
//	item[1:12] 应该限制在 0~15，item[13](dom) 应该限制在 0~31
//	只要 item 合规，即使物品总格数超过背包容量也不影响正确性
// return const Placement[45]
//	[i*9+j] 表示左上角在i+1行col+1列的物品属性，含 used 信息
//	如果无解，返回 nullptr
//	强行修改之会影响后续 query
inline const Placement* query(int bptype, const int item[14]){
	if(data.empty()) return nullptr;
	uint64_t target = BPData::GetId(bptype, item);
	auto it = lower_bound(data.begin(), data.end(), BPData(target));
	if(it!= data.end() && (it->id >> 5) == (target >> 5))
		return it->map;
	else
		return nullptr;
}

} // DFBS_Query
