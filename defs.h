#ifndef DFBS_defs
#define DFBS_defs

#include <cinttypes>

#define MAX_ROW 5
#define MAX_COL 9

// 有意义 type 从 1 开始，DFS 先尝试 type 小的物品
// 有旋转意义的物品，令第一维长度小于第二维
// 1*2, 1*1 物品必须先后使用最后两个 type
// 类型按面积降序排列 (搜索最优序: 先大后小, 1*N 长条靠后), 同面积按原编号稳定排序
// 1:4*4  2:2*6  3:3*4  4:2*5  5:3*3  6:2*4  7:2*3
// 8:1*6  9:1*5 10:2*2 11:1*4 12:1*3 13:1*2 14:1*1
#define ITEMTYPE_COUNT 14
// 1*1 物品，称作 unit
#define ITEMTYPE_UNIT (ITEMTYPE_COUNT)
// 1*2 物品，称作 dom
#define ITEMTYPE_DOM (ITEMTYPE_COUNT-1)

// 物品最大宽高
#define ITEMTYPE_MAXW 4
#define ITEMTYPE_MAXH 6
constexpr int ITEMTYPE_SIZE[ITEMTYPE_COUNT+1][2] = {
	{0,0},
	{4,4},{2,6},{3,4},{2,5},{3,3},{2,4},
	{2,3},{1,6},{1,5},{2,2},{1,4},{1,3},
	{1,2},{1,1},
};

// 反解 type，必须按严格 [w][h] 顺序
// 定义需与 ITEMTYPE_SIZE 一致
constexpr int SIZE_ITEMTYPE[ITEMTYPE_MAXW+1][ITEMTYPE_MAXH+1] = {
	 0, 0, 0, 0, 0, 0, 0,
	//h:1  2  3  4  5  6   w
	 0,14,13,12,11, 9, 8,//1
	 0, 0,10, 7, 6, 4, 2,//2
	 0, 0, 0, 5, 3, 0, 0,//3
	 0, 0, 0, 0, 1, 0, 0,//4
};

// 在物品左上角位置记录放置物品状态
// 00urtttt
// u: used (可选)对应的位置是否被任何物品占用
// r: rotate 是否旋转
// t: type 物品 type
// used 在 DFBS 程序中被使用，搜索和存储在 DFBS.dat 中时不使用
typedef uint8_t Placement;

// TODO: better order? document reasons

#endif