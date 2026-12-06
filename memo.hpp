#pragma once

#include "defs.h"
#include <cinttypes>

// DFBS 求解所用特殊矩形背包
#define RECTTYPE_COUNT 15
//  1:2*4  2:2*5  3:3*3  4:3*4  5:3*5  6:3*6 7:3*7
//  8:4*4  9:4*5 10:4*6 11:4*7 12:5*5 13:5*6 14:5*7 15:5*9
constexpr int RECTTYPE_SIZE[RECTTYPE_COUNT+1][2] = {
	{0,0},{2,4},{2,5},{3,3},{3,4},{3,5},{3,6},{3,7},
	{4,4},{4,5},{4,6},{4,7},{5,5},{5,6},{5,7},{5,9},
};

// 压缩的记忆状态，作为 DFBS.dat 中记忆存在的形式
// 直接基于数据上界硬编码，不能随 defs.h 中的常量变化自动适配
// 不直接包含所用矩形背包类型
class BPData_S{
public:
	// 12 种物品数量 (4*(2*6) bit)
	// 34 bit 是位独立的下界
	uint8_t item[6];
	// 压位背包位置物品规格(5*(45-1) bit)
	// 1 位: rotate
	// 2~5 位：type
	uint8_t map[28];
	
	// item_[13]: 前 12 类物品数
	// placement: 物品放置记录
	BPData_S(const int item_[15], const Placement placement[45]){
		item[0] = (item_[ 1]<<4) | item_[ 2];
		item[1] = (item_[ 3]<<4) | item_[ 4];
		item[2] = (item_[ 5]<<4) | item_[ 6];
		item[3] = (item_[ 7]<<4) | item_[ 8];
		item[4] = (item_[ 9]<<4) | item_[10];
		item[5] = (item_[11]<<4) | item_[12];
		map[0] = 0;
		
		// map[i] <- flag <- placement[j]
		for(int i=0, j=0, flag=0, bit=0; j < 45; ++j){
			flag = (flag << 5) | placement[j];
			bit += 5;
			if(bit >= 8){
				map[i++] = (flag >> (bit -= 8)) & 0b11111111;
			}
		}
		// 5*45 = 8*28+1，且右下角不会有放置
		// flag 最后剩余 1bit 未写入 map，这来自于右下角的无意义 placement
		
		/*
		// 基于旧结构，当前不可用
		// map[j][b1] <- placement[i][b2]
		for(int i=0,j=0,b1=7; i<45; ++i){
			for(int b2=4; b2>=0; --b2){
				map[j] |= (placement[i]&(1<<b2)?1<<b1:0);
				if(!(b1--)){++j;b1=7;map[j]=0;} // 29*8>5*45，有余量 map[j]=0 不会溢出 
			}
		}
		//*/
	};
	// 空构造
	BPData_S(){};
};

// 记忆状态，作为内存中记忆存在的形式
// 直接基于数据上界硬编码，不能随 defs.h 中的常量变化自动适配
class BPData{
public:
	// 1~4 位: 矩形背包类型
	// 5~52 位: 物品数量(4bit*12) 
	// 60~64 位: dom 物品最大数量
	// 用于二分查找
	uint64_t id;
	// 加载到内存中时，需同时完成 used 部分
	Placement map[45];
	
	BPData(){};
	BPData(uint64_t id){this->id = id;}; // 用于查询比较的临时 BPData
	inline bool operator<(const BPData& o)const{
		return id < o.id;
	};
	// 根据 recttype 和 data 原地初始化
	void emplace(int recttype, const BPData_S& ds){
		// map[i] <- flag <- data.map[j]
		for(int i=0,j=0,flag=0,bit=0; j<28; ++j){
			flag = (flag << 8) | ds.map[j];
			map[i++] = (flag >> (bit+3)) & 0b11111;
			bit += 3;
			if(bit >= 5){
				map[i++] = (flag >> (bit -= 5)) & 0b11111;
			}
		}
		map[44] = 0;
		// 8*28 = 5*44+4，且右下角不会有放置
		// flag 最后剩余 4bit 未写入 map，这来自于右下角的无意义 placement
		
		int dom = 0;
		for(int i=0; i<=43; ++i)
			if(map[i]==0b01101 || map[i]==0b11101) ++dom;
		// 补足 used 部分
		for(int i = 0; i < 5; ++i){
		for(int j = 0; j < 9; ++j){
			Placement pc = map[i*9 + j] & 0b11111;
			if(!pc) continue;
			for(int di = 0; di < ITEMTYPE_SIZE[pc&0b1111][(pc>>4)?1:0]; ++di){
			for(int dj = 0; dj < ITEMTYPE_SIZE[pc&0b1111][(pc>>4)?0:1]; ++dj){
				map[(i+di)*9 + j+dj] |= 0b100000;
			}
			}
		}
		}
		/*
		// 基于旧结构，当前不可用
		// mp[i][t] <- sd.grid[j][b]
		for(int i=0,j=0,b=7; i<45; ++i){
			mp[i] = 0;
			for(int t=4; t>=0; --t){
				mp[i] |= (sd.grid[j]&(1<<b)?1<<t:0);
				if(!(b--)){++j;b=7;}
			}
			if(mp[i]==0b01101 || mp[i]==0b11101) ++grid2;
		}
		//*/
		
		id = ((uint64_t)recttype << 60)
			|((uint64_t)ds.item[0]<<52)|((uint64_t)ds.item[1]<<44)|((uint64_t)ds.item[2]<<36)|((uint64_t)ds.item[3]<<28)|((uint64_t)ds.item[4]<<20)|((uint64_t)ds.item[5]<<12)
			|(uint64_t)dom;
	};
	// 根据 recttype 和 item 中 13 类物品数求对应的 id
	// item[1:12] 应该限制在 0~15，item[13](dom) 限制在 0~31
	static inline uint64_t GetId(int recttype, const int item[14]){
		return ((uint64_t)recttype<<60)
			|((uint64_t)item[1]<<56)|((uint64_t)item[2]<<52)|((uint64_t)item[3]<<48)|((uint64_t)item[4]<<44)|((uint64_t)item[5]<<40)|((uint64_t)item[6]<<36)|((uint64_t)item[7]<<32)|((uint64_t)item[8]<<28)|((uint64_t)item[9]<<24)|((uint64_t)item[10]<<20)|((uint64_t)item[11]<<16)|((uint64_t)item[12]<<12)
			|((uint64_t)item[13]);
	};
};

// 约定的记忆化输出目标文件名
const char* MEMO_TARGET = "DFBS.dat";
