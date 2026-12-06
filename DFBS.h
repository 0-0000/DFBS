#pragma once
#include <cinttypes>

//  1:4*4  2:2*6  3:3*3  4:2*5  5:3*4  6:2*2  7:2*4 
//  8:2*3  9:1*6 10:1*5 11:1*4 12:1*3 13:1*2 14:1*1
constexpr int itemtype_size[15][2] = {
	{0,0},{4,4},{2,6},{3,3},{2,5},{3,4},{2,2},
	{2,4},{2,3},{1,6},{1,5},{1,4},{1,3},{1,2},{1,1},
};
constexpr int get_itemtype(int a, int b){
	switch(a){
		case 1:{
			switch(b){
				case 1: return 14;
				case 2: return 13;
				case 3: return 12;
				case 4: return 11;
				case 5: return 10;
				case 6: return 9;
			}
			break;
		}
		case 2:{
			switch(b){
				case 2: return 6;
				case 3: return 8;
				case 4: return 7;
				case 5: return 4;
				case 6: return 2;
			}
			break;
		}
		case 3:{
			switch(b){
				case 3: return 3;
				case 4: return 5;
			}
			break;
		}
		case 4:{
			switch(b){
				case 4: return 1;
			}
			break;
		}
	}
	return 0;
}

//  1:2*4  2:2*5  3:3*3  4:3*4  5:3*5  6:3*6 7:3*7
//  8:4*4  9:4*5 10:4*6 11:4*7 12:5*5 13:5*6 14:5*7 15:5*9
constexpr int backpacktype_size[16][2] = {
	{0,0},{2,4},{2,5},{3,3},{3,4},{3,5},{3,6},{3,7},
	{4,4},{4,5},{4,6},{4,7},{5,5},{5,6},{5,7},{5,9},
};


// 序列化的记忆状态，用于与 DFBS.dat 交互
class SerializedData{
public:
	// 12 种物品数量(4*(2*6)bit) 
	uint8_t cnt[6];
	// 压位背包位置物品规格(5*45bit)
	// 1 位: 是否旋转
	// 2~5 位：物品 type 
	uint8_t grid[29];
	
	// cnt_itemtype[13]: 前 12 类物品数
	// placement[45]: 放置记录，仅存左上角的物品属性 <rotate,type>
	SerializedData(int* cnt_itemtype, int* placement){
		cnt[0] = (cnt_itemtype[1]<<4)|cnt_itemtype[2];
		cnt[1] = (cnt_itemtype[3]<<4)|cnt_itemtype[4];
		cnt[2] = (cnt_itemtype[5]<<4)|cnt_itemtype[6];
		cnt[3] = (cnt_itemtype[7]<<4)|cnt_itemtype[8];
		cnt[4] = (cnt_itemtype[9]<<4)|cnt_itemtype[10];
		cnt[5] = (cnt_itemtype[11]<<4)|cnt_itemtype[12];
		grid[0] = 0;
		// grid[j][b] <- placement[i][t]
		for(int i=0,j=0,b=7; i<45; ++i){
			for(int t=4; t>=0; --t){
				grid[j] |= (placement[i]&(1<<t)?1<<b:0);
				if(!(b--)){++j;b=7;grid[j]=0;} // 29*8>5*45，有余量 grid[j]=0 不会溢出 
			}
		}
	};
	SerializedData(){};
};

// 在内存中便于使用的记忆化状态，用于查询
class Data{
public:
	// 1~4 位：背包规格 
	// 5~52 位: type 物品数量(4*12) 
	// 60~64 位: 1*2 物品极大数量
	// 方便二分查找
	uint64_t cnt;
	// 4 位: 是否旋转
	// 5~8 位：物品 type 
	uint8_t mp[45];
	
	Data(){};
	Data(uint64_t cnt){this->cnt = cnt;}; // 用于查询的临时 Data
	inline bool operator<(const Data& o)const{
		return cnt < o.cnt;
	};
	// 根据 bp 背包规格和 sd 原地初始化
	void placement(int bp, const SerializedData& sd){
		int grid2 = 0;
		// mp[i][t] <- sd.grid[j][b]
		for(int i=0,j=0,b=7; i<45; ++i){
			mp[i] = 0;
			for(int t=4; t>=0; --t){
				mp[i] |= (sd.grid[j]&(1<<b)?1<<t:0);
				if(!(b--)){++j;b=7;}
			}
			if(mp[i]==0b01101 || mp[i]==0b11101) ++grid2;
		}
		cnt = ((uint64_t)bp<<60)|((uint64_t)sd.cnt[0]<<52)|((uint64_t)sd.cnt[1]<<44)|((uint64_t)sd.cnt[2]<<36)|((uint64_t)sd.cnt[3]<<28)|((uint64_t)sd.cnt[4]<<20)|((uint64_t)sd.cnt[5]<<12)|(uint64_t)grid2;
	};
	// 根据 bp 背包规格和 icnt[14] 13 类物品数求对应的 cnt
	static inline uint64_t GetCnt(int bp, int* icnt){
		return ((uint64_t)bp<<60)|((uint64_t)icnt[1]<<56)|((uint64_t)icnt[2]<<52)|((uint64_t)icnt[3]<<48)|((uint64_t)icnt[4]<<44)|((uint64_t)icnt[5]<<40)|((uint64_t)icnt[6]<<36)|((uint64_t)icnt[7]<<32)|((uint64_t)icnt[8]<<28)|((uint64_t)icnt[9]<<24)|((uint64_t)icnt[10]<<20)|((uint64_t)icnt[11]<<16)|((uint64_t)icnt[12]<<12)|((uint64_t)icnt[13]);
	};
};

