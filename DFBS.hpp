#include "query.hpp"

#define DFBP_COUNT 26

const char* DFBP_NAME[DFBP_COUNT+1] = {
	"",
	"斜挎包",
	"运动背包",
	"旅行背包",
	"帆布背囊",
	"DG运动背包",
	"轻型户外背包",
	"露营背包",
	"战术快拆背包",
	"突袭战术背包",
	"大型登山背包",
	"3H战术背包",
	"DASH战术背包",
	"GA野战背包",
	"雨林猎手背包",
	"MAP侦查背包",
	"野战徒步背包",
	"D2战术登山背包",
	"GT1户外登山包",
	"生存战术背包",
	"ALS背负系统",
	"HLS-2重型背包",
	"D3战术登山包",
	"GT5野战背包",
	"D7战术背包",
	"重型登山包",
	"GT0重型战术包",
};
// 背包的包络矩形大小
extern const int DFBP_SIZE[DFBP_COUNT+1][2] = {
	{0,0},{3,2},{4,2},{5,2},{2,5},{3,4},{4,3},{3,5},{5,3},
	{5,3},{4,4},{6,3},{5,4},{4,5},{7,3},{6,4},{6,4},{6,4},
	{5,5},{7,4},{7,4},{7,4},{7,4},{6,5},{7,5},{8,5},{9,5},
};


namespace DFBS_BPSolver{

int item[ITEMTYPE_COUNT+1]; // 物品数量
// DF 背包的完整放置情况(含 dom, unit)，不含 used 信息
Placement bp_placement[9][5];

/*
将 ans 中特定矩形背包的求解结果，应用到 bp_placement 对应分格区上
ans: 矩形背包的求解结果，需含 used 信息
row, col: 矩形背包的大小
drow, dcol: DF 背包结果区的偏移
transport: 是否将矩形背包转置，对于 DF 背包通常是 true
会使用全局 item[] 中的 dom, unit 数量确定如何放置 dom, unit 物品

例:
重型登山包
12223
12223
44444
44444
44444
44444
44444
44444
需要将 ans 结果(5*7)移动到 4 指向的分格区上
应传参 (...,row=5,7,2,0,true)
*/
inline void apply_solution
	(const Placement ans[5][9],
	int row, int col,
	int drow, int dcol, bool transport)
{
	if(transport){
		for(int i = 0; i < row; ++i){
		for(int j = 0; j < col; ++j){
			// 转置使 rotate 需取反
			bp_placement[j+drow][i+dcol] = ans[i][j]^0b10000;
		}
		}
	}else{
		for(int i = 0; i < row; ++i){
		for(int j = 0; j < col; ++j){
			bp_placement[i+drow][j+dcol] = ans[i][j];
		}
		}
	}
	int& dom = item[ITEMTYPE_DOM];
	int& unit = item[ITEMTYPE_UNIT];
	for(int i = drow; i < (transport?col:row)+drow; ++i){
	for(int j = dcol; j < (transport?row:col)+dcol; ++j){
		Placement& pc = bp_placement[i][j];
		// 移除多余 dom 物品
		if((pc & 0b1111) == ITEMTYPE_DOM){
			if(dom) --dom;
			else{
// 由于不能放置超出边界的 dom，这里不会越界
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"
				if(pc & 0b10000) bp_placement[i+1][j] = 0;
				else bp_placement[i][j+1] = 0;
#pragma GCC diagnostic pop
				// 本格仍需尝试放置 unit!
				if(unit){
					pc = ITEMTYPE_UNIT|0b100000;
					--unit;
				}else pc = 0;
			}
		// 放置 unit 物品
		}else if(unit && !(pc & 0b100000)){
			pc = ITEMTYPE_UNIT|0b100000;
			--unit;
		}
	}
	}
}

// 在 bp_placement 上放置 type 物品
// 此函数假设不会出现越界和覆盖问题
inline void place(uint8_t type, bool rotate, int row, int col){
	for(int i = row; i < row+ITEMTYPE_SIZE[type][rotate?1:0]; ++i){
	for(int j = col; j < col+ITEMTYPE_SIZE[type][rotate?0:1]; ++j){
		bp_placement[i][j] = 0b100000;
	}
	}
	bp_placement[row][col] |= type | (rotate?0b10000:0);
}

using SolveFunc = bool (*)(void);
extern const SolveFunc bpsolve[DFBP_COUNT+1];

/*
solve() 求解前需保证物品总格数不超出背包
同时 item 需合规 0<=item[1:12]<=15, 0<=item[13]<=31
solve() 前需对 bp_placement 清 0，即使无解，solve() 也可能修改 bp_placement
solve() 可能修改 item
用单数字符图表示背包分格情况，数字顺序表示分区处理顺序
该字符图是 DF 实际情况
小分格可能没有充分利用导致 query 接受的物品总格数超过矩形背包容量
但 query 接受这样的数据，但仍需 item 合规
*/

inline bool solve0(){return false;}
/* 斜挎包
11
11
11
*/
bool solve1(){
	// 1*6, 1*5, 1*4
	if(item[8] || item[9] || item[11]) return false;
	if(item[7]){ // 2*3
		place(7, true, 0, 0);
		return true;
	}
	if(item[12]){ // 1*3
		place(12, true, 0, 0);
		if(item[12] == 2){ // +1*3
			place(12, true, 0, 1);
			return true;
		}else{
			// +1*2（竖放，占 (0,1)(1,1)）
			if(item[13]) place(13, true, 0, 1);
			// +1*1
			if(item[14]) place(14, false, 2, 1);
		}
	}else if(item[10]){ // 2*2
		place(10, false, 0, 0);
		if(item[13]){ // 1*2
			place(13, false, 2, 0);
		}else if(item[14]){ // 1*1
			place(14, false, 2, 0);
			if(--item[14]){
				place(14, false, 2, 1);
			}
		}
	}else{
		switch(item[13]){
		case 3:
			place(13, false, 2, 0);
		case 2:
			place(13, false, 1, 0);
		case 1:
			place(13, false, 0, 0);
		}
		switch(item[14]){
		case 6:
			place(14, false, 0, 1);
		case 5:
			place(14, false, 0, 0);
		case 4:
			place(14, false, 1, 1);
		case 3:
			place(14, false, 1, 0);
		case 2:
			place(14, false, 2, 1);
		case 1:
			place(14, false, 2, 0);
		}
	}
	return true;
}
/* 运动背包
11
11
11
11
*/
bool solve2(){
	const Placement* map = DFBS_Query::query(1, item); // 2*4
	if(map){
		apply_solution((Placement(*)[9])map, 2, 4, 0, 0, true);
		return true;
	}else return false;
}
/* 旅行背包
11
11
11
11
11
*/
bool solve3(){
	const uint8_t* map = DFBS_Query::query(2, item); // 2*5
	if(map){
		apply_solution((Placement(*)[9])map, 2, 5, 0, 0, true);
		return true;
	}else return false;
}
/* 帆布背囊
11111
11111
*/
bool solve4(){
	const uint8_t* map = DFBS_Query::query(2, item); // 2*5
	if(map){
		apply_solution((Placement(*)[9])map, 2, 5, 0, 0, false);
		return true;
	}else return false;
}
/* DG运动背包
1111
1111
1111
*/
bool solve5(){
	const uint8_t* map = DFBS_Query::query(4, item); // 3*4
	if(map){
		apply_solution((Placement(*)[9])map, 3, 4, 0, 0, false);
		return true;
	}else return false;
}
/* 轻型户外背包
111
111
111
111
*/
bool solve6(){
	const uint8_t* map = DFBS_Query::query(4, item); // 3*4
	if(map){
		apply_solution((Placement(*)[9])map, 3, 4, 0, 0, true);
		return true;
	}else return false;
}
/* 露营背包
11111
11111
11111
*/
bool solve7(){
	const uint8_t* map = DFBS_Query::query(5, item); // 3*5
	if(map){
		apply_solution((Placement(*)[9])map, 3, 5, 0, 0, false);
		return true;
	}else return false;
}
/* 战术快拆背包
111
111
111
111
111
*/
bool solve8(){
	const uint8_t* map = DFBS_Query::query(5, item); // 3*5
	if(map){
		apply_solution((Placement(*)[9])map, 3, 5, 0, 0, true);
		return true;
	}else return false;
}
/* 突袭战术背包
111
111
111
111
111
*/
bool solve9(){
	const uint8_t* map = DFBS_Query::query(5, item); // 3*5
	if(map){
		apply_solution((Placement(*)[9])map, 3, 5, 0, 0, true);
		return true;
	}else return false;
}
/* 大型登山背包
1122
3333
3333
3333
*/
bool solve10(){
	if(item[13]){
		place(13, false, 0, 0);
		if(--item[13]){
			place(13, false, 0, 2);
			--item[13];
		}else if(item[14]){
			place(14, false, 0, 2);
			if(--item[14]){
				place(14, false, 0, 3);
				--item[14];
			}
		}
	}else{
		int unit = item[14];
		if(unit > 4){unit = 4; item[14] -= 4;}
		else{item[14] = 0;}
		
		switch(unit){
		case 4:
			place(14, false, 0, 3);
		case 3:
			place(14, false, 0, 2);
		case 2:
			place(14, false, 0, 1);
		case 1:
			place(14, false, 0, 0);
		}
	}
	const uint8_t* map = DFBS_Query::query(4, item); // 3*4
	if(map){
		apply_solution((Placement(*)[9])map, 3, 4, 1, 0, false);
		return true;
	}else return false;
}
/* 3H战术背包
111
111
111
111
111
111
*/
bool solve11(){
	const uint8_t* map = DFBS_Query::query(6, item); // 3*6
	if(map){
		apply_solution((Placement(*)[9])map, 3, 6, 0, 0, true);
		return true;
	}else return false;
}
/* DASH战术背包
1122
1122
3333
3333
3333
*/
bool solve12(){
	// 对两个 2*2 分区各做一次
	int grid_col = 0;
	SubGrid:;
	{
		if(item[10]){ // 2*2
			place(10, false, 0, grid_col);
			--item[10];
		}else if(item[13]){ // 1*2
			place(13, false, 0, grid_col);
			if(--item[13]){
				place(13, false, 1, grid_col);
				--item[13];
			}else if(item[14]){ // 1*1
				place(14, false, 1, grid_col);
				if(--item[14]){
					place(14, false, 1, grid_col+1);
					--item[14];
				}
			}
		}else{ // only 1*1
			int unit = item[14];
			if(unit > 4){unit = 4; item[14] -= 4;}
			else{item[14] = 0;}
			
			switch(unit){
			case 4:
				place(14, false, 1, grid_col+1);
			case 3:
				place(14, false, 1, grid_col);
			case 2:
				place(14, false, 0, grid_col+1);
			case 1:
				place(14, false, 0, grid_col);
			}
		}
		if(grid_col == 0){
			grid_col = 2;
			// 转到右边的小分格处理
			goto SubGrid;
		}
	}
	const uint8_t* map = DFBS_Query::query(4, item); // 3*4
	if(map){
		apply_solution((Placement(*)[9])map, 3, 4, 2, 0, false);
		return true;
	}else return false;
}
/* GA野战背包
11111
11111
11111
11111
*/
bool solve13(){
	const uint8_t* map = DFBS_Query::query(9, item); // 4*5
	if(map){
		apply_solution((Placement(*)[9])map, 4, 5, 0, 0, false);
		return true;
	}else return false;
}
/* 雨林猎手背包
111
111
111
111
111
111
111
*/
bool solve14(){
	const uint8_t* map = DFBS_Query::query(7, item); // 3*7
	if(map){
		apply_solution((Placement(*)[9])map, 3, 7, 0, 0, true);
		return true;
	}else return false;
}
/* MAP侦查背包
3333
3333
3333
3333
1122
1122
*/
bool solve15(){ // see solve12
	// 对两个 2*2 分区各做一次
	int grid_col = 0;
	SubGrid:;
	{
		if(item[10]){ // 2*2
			place(10, false, 4, grid_col);
			--item[10];
		}else if(item[13]){ // 1*2
			place(13, false, 4, grid_col);
			if(--item[13]){
				place(13, false, 5, grid_col);
				--item[13];
			}else if(item[14]){ // 1*1
				place(14, false, 5, grid_col);
				if(--item[14]){
					place(14, false, 5, grid_col+1);
					--item[14];
				}
			}
		}else{ // only 1*1
			int unit = item[14];
			if(unit > 4){unit = 4; item[14] -= 4;}
			else{item[14] = 0;}
			
			switch(unit){
			case 4:
				place(14, false, 5, grid_col+1);
			case 3:
				place(14, false, 5, grid_col);
			case 2:
				place(14, false, 4, grid_col+1);
			case 1:
				place(14, false, 4, grid_col);
			}
		}
		if(grid_col == 0){
			grid_col = 2;
			// 转到右边的小分格处理
			goto SubGrid;
		}
	}
	const uint8_t* map = DFBS_Query::query(8, item); // 4*4
	if(map){
		apply_solution((Placement(*)[9])map, 4, 4, 0, 0, false);
		return true;
	}else return false;
}
/* 野战徒步背包
3333
3333
3333
3333
3333
1122
*/
bool solve16(){ // see solve10
	if(item[13]){
		place(13, false, 5, 0);
		if(--item[13]){
			place(13, false, 5, 2);
			--item[13];
		}else if(item[14]){
			place(14, false, 5, 2);
			if(--item[14]){
				place(14, false, 5, 3);
				--item[14];
			}
		}
	}else{
		int unit = item[14];
		if(unit > 4){unit = 4; item[14] -= 4;}
		else{item[14] = 0;}
		
		switch(unit){
		case 4:
			place(14, false, 5, 3);
		case 3:
			place(14, false, 5, 2);
		case 2:
			place(14, false, 5, 1);
		case 1:
			place(14, false, 5, 0);
		}
	}
	const uint8_t* map = DFBS_Query::query(9, item); // 4*5
	if(map){
		apply_solution((Placement(*)[9])map, 4, 5, 0, 0, true);
		return true;
	}else return false;
}
/* D2战术登山背包
1111
1111
1111
1111
1111
1111
*/
bool solve17(){
	const uint8_t* map = DFBS_Query::query(10, item); // 4*6
	if(map){
		apply_solution((Placement(*)[9])map, 4, 6, 0, 0, true);
		return true;
	}else return false;
}
/* GT1户外登山包
11111
11111
11111
11111
11111
*/
bool solve18(){
	const uint8_t* map = DFBS_Query::query(12, item); // 5*5
	if(map){
		apply_solution((Placement(*)[9])map, 5, 5, 0, 0, false);
		return true;
	}else return false;
}
/* 生存战术背包
3344
3344
3344
1122
1122
3344
3344
*/
bool solve19(){ // see solve12
	// 对四个 2*2 分区各做一次
	int grid_row = 3, grid_col = 0;
	SubGrid:;
	{
		if(item[10]){ // 2*2
			place(10, false, grid_row, grid_col);
			--item[10];
		}else if(item[13]){ // 1*2
			place(13, false, grid_row, grid_col);
			if(--item[13]){
				place(13, false, grid_row + 1, grid_col);
				--item[13];
			}else if(item[14]){ // 1*1
				place(14, false, grid_row + 1, grid_col);
				if(--item[14]){
					place(14, false, grid_row + 1, grid_col+1);
					--item[14];
				}
			}
		}else{ // only 1*1
			int unit = item[14];
			if(unit > 4){unit = 4; item[14] -= 4;}
			else{item[14] = 0;}
			
			switch(unit){
			case 4:
				place(14, false, grid_row+1, grid_col+1);
			case 3:
				place(14, false, grid_row+1, grid_col);
			case 2:
				place(14, false, grid_row, grid_col+1);
			case 1:
				place(14, false, grid_row, grid_col);
			}
		}
		if(grid_col == 0){
			grid_col = 2;
			// 左上->右上 左下->右下
			goto SubGrid;
		}else if(grid_row == 3){
			grid_row = 5;
			grid_col = 0;
			// 右上->左下
			goto SubGrid;
		}
	}
	
	// 对两个 3*2 分区各做一次
	grid_col = 0;
	SubGrid2:;
	{
		if(item[7]){ // 2*3
			place(7, true, 0, grid_col);
			--item[7];
		// 此包的 3*2 分格只能有什么装什么
		// 抉择 2*2/1*3 的分支不会带来新解
		}else if(item[10]){ // 2*2（3x2 分区：占 rows0-1，剩 row2 给 dom/unit）
			place(10, false, 0, grid_col);
			--item[10];
			if(item[13]){ // 1*2
				place(13, false, 2, grid_col);
				--item[13];
			}else if(item[14]){ // 1*1
				place(14, false, 2, grid_col);
				if(--item[14]){
					place(14, false, 2, grid_col+1);
					--item[14];
				}
			}
		}else if(item[12]){ // 1*3
			place(12, true, 0, grid_col);
			if(--item[12]){
				place(12, true, 0, grid_col+1);
				--item[12];
			}else if(item[13]){ // 1*2
				place(13, true, 0, grid_col+1);
				--item[13];
				if(item[14]){ // 1*1
					place(14, false, 2, grid_col+1);
					--item[14];
				}
			}else{
				switch(item[14]){
				case 3:
					place(14, false, 2, grid_col+1);
				case 2:
					place(14, false, 1, grid_col+1);
				case 1:
					place(14, false, 0, grid_col+1);
				}
			}
		}else{ // 1*2 & 1*1
			// 从上往下放 dom，从下往上放 unit
			int dom = item[13];
			if(dom > 3){dom = 3; item[13] -= 3;}
			else{item[13] = 0;}
			
			switch(dom){
			case 3:
				place(13, false, 0, grid_col);
			case 2:
				place(13, false, 1, grid_col);
			case 1:
				place(13, false, 2, grid_col);
			}
			
			int unit = 6-2*dom;
			if(unit > item[14]){unit = item[14]; item[14] = 0;}
			else{item[14] -= unit;}
			
			switch(unit){
			case 6:
				place(14, false, 2, grid_col+1);
			case 5:
				place(14, false, 2, grid_col);
			case 4:
				place(14, false, 1, grid_col+1);
			case 3:
				place(14, false, 1, grid_col);
			case 2:
				place(14, false, 0, grid_col+1);
			case 1:
				place(14, false, 0, grid_col);
			}
		}
		
		if(grid_col == 0){
			grid_col = 2;
			// 转到右边的小分格处理
			goto SubGrid2;
		}
	}
	
	// 还需检查剩余，dom, unit 可无需检查
	for(int i = 1; i <= 12; ++i){
		if(item[i]) return false;
	}
	return true;
}
/* ALS背负系统
5555
5555
5555
5555
5555
1122
3344
*/
bool solve20(){ // see solve19
	// 正序 dom，逆序放 unit
	int dom = item[13];
	if(dom > 4){dom = 4; item[13] -= 4;}
	else{item[13] = 0;}
	
	switch(dom){
	case 4:
		place(13, false, 6, 2);
	case 3:
		place(13, false, 6, 0);
	case 2:
		place(13, false, 5, 2);
	case 1:
		place(13, false, 5, 0);
	}
	
	int unit = 8-2*dom;
	if(unit > item[14]){unit = item[14]; item[14] = 0;}
	else{item[14] -= unit;}
	
	switch(unit){
	case 8:
		place(14, false, 5, 0);
	case 7:
		place(14, false, 5, 1);
	case 6:
		place(14, false, 5, 2);
	case 5:
		place(14, false, 5, 3);
	case 4:
		place(14, false, 6, 0);
	case 3:
		place(14, false, 6, 1);
	case 2:
		place(14, false, 6, 2);
	case 1:
		place(14, false, 6, 3);
	}
	
	const uint8_t* map = DFBS_Query::query(9, item); // 4*5
	if(map){
		apply_solution((Placement(*)[9])map, 4, 5, 0, 0, true);
		return true;
	}else return false;
}
/* HLS-2重型背包
1332
1332
1332
4444
4444
4444
4444
*/
bool solve21(){ // see solve19
	// 对两个 3*1 分区各做一次
	int grid_col = 0;
	SubGrid:;
	{
		if(item[12]){ // 1*3
			place(12, true, 0, grid_col);
			--item[12];
		}else if(item[13]){ // 1*2
			place(13, true, 0, grid_col);
			--item[13];
			if(item[14]){ // 1*1
				place(14, false, 2, grid_col);
				--item[14];
			}
		}else{ // 1*1 only
			int unit = item[14];
			if(unit > 3){unit = 3; item[14] -= 3;}
			else{item[14] = 0;}
			
			switch(unit){
			case 3:
				place(14, false, 2, grid_col);
			case 2:
				place(14, false, 1, grid_col);
			case 1:
				place(14, false, 0, grid_col);
			}
		}
		if(grid_col == 0){
			grid_col = 3;
			// 转到右边的 3*1 分区处理
			goto SubGrid;
		}
	}
	
	// 处理 3*2 隔间
	const uint8_t* map = nullptr;
	if(item[7]){ // 2*3
		place(7, true, 0, 1);
		--item[7];
		map = DFBS_Query::query(8, item); // 4*4
	}else if(item[12]){ // 1*3
		place(12, true, 0, 1);
		// 需要回溯，记录回溯前尝试的物品
		int item3 = 1, item2 = 0, item1 = 0;
		if(--item[12]){ // +1*3
			place(12, true, 0, 2);
			--item[12];
			item3 = 2;
		}else if(item[13]){ // +1*2
			place(13, true, 0, 2);
			--item[13];
			item2 = 1;
			if(item[14]){
				place(14, false, 2, 2);
				--item[14];
				item1 = 1;
			}
		}else{ // +1*1
			item1 = min(3, item[14]);
			switch(item1){
			case 3:
				place(14, false, 2, 2);
			case 2:
				place(14, false, 1, 2);
			case 1:
				place(14, false, 0, 2);
			}
			item[14] -= item1;
		}
		map = DFBS_Query::query(8, item); // 4*4
		if(!map){
			// 失败，回溯到另一个分支
			item[12] += item3; item[13] += item2; item[14] += item1;
			bp_placement[0][1]=bp_placement[0][2]=bp_placement[1][1]=bp_placement[1][2]=bp_placement[2][1]=bp_placement[2][2]=0;
			goto Branch2;
		}
	}else{ // no 2*3, 1*3
		Branch2:;
		if(item[10]){ // 2*2
			place(10, false, 0, 1);
			--item[10];
			if(item[13]){ // +1*2
				place(13, false, 2, 1);
				--item[13];
			}else if(item[14]){ // +1*1
				place(14, false, 2, 1);
				if(--item[14]){ // +1*1
					place(14, false, 2, 2);
				}
			}
		}else{ // 1*2 & 1*1
			// 从上往下放 dom，从下往上放 unit
			int dom = item[13];
			if(dom > 3){dom = 3; item[13] -= 3;}
			else{item[13] = 0;}
			
			switch(dom){
			case 3:
				place(13, false, 2, 1);
			case 2:
				place(13, false, 1, 1);
			case 1:
				place(13, false, 0, 1);
			}
			
			int unit = 6-2*dom;
			if(unit > item[14]){unit = item[14]; item[14] = 0;}
			else{item[14] -= unit;}
			
			switch(unit){
			case 6:
				place(14, false, 0, 1);
			case 5:
				place(14, false, 0, 2);
			case 4:
				place(14, false, 1, 1);
			case 3:
				place(14, false, 1, 2);
			case 2:
				place(14, false, 2, 1);
			case 1:
				place(14, false, 2, 2);
			}
		}
		map = DFBS_Query::query(8, item); // 4*4
	}
	if(map){
		apply_solution((Placement(*)[9])map, 4, 4, 3, 0, false);
		return true;
	}else return false;
}
/* D3战术登山包
1111
1111
1111
1111
1111
1111
1111
*/
bool solve22(){
	const uint8_t* map = DFBS_Query::query(11, item); // 4*7
	if(map){
		apply_solution((Placement(*)[9])map, 4, 7, 0, 0, true);
		return true;
	}else return false;
}
/* GT5野战背包
11111
11111
11111
11111
11111
11111
*/
bool solve23(){
	const uint8_t* map = DFBS_Query::query(13, item); // 5*6
	if(map){
		apply_solution((Placement(*)[9])map, 5, 6, 0, 0, true);
		return true;
	}else return false;
}
/* D7战术背包
11111
11111
11111
11111
11111
11111
11111
*/
bool solve24(){
	const uint8_t* map = DFBS_Query::query(14, item); // 5*7
	if(map){
		apply_solution((Placement(*)[9])map, 5, 7, 0, 0, true);
		return true;
	}else return false;
}
/* 重型登山包
13332
13332
44444
44444
44444
44444
44444
44444
*/
bool solve25(){ // see solve10, solve21
	if(item[13]){
		place(13, true, 0, 0);
		if(--item[13]){
			place(13, true, 0, 4);
			--item[13];
		}else if(item[14]){
			place(14, false, 0, 4);
			if(--item[14]){
				place(14, false, 1, 4);
				--item[14];
			}
		}
	}else{
		int unit = item[14];
		if(unit > 4){unit = 4; item[14] -= 4;}
		else{item[14] = 0;}
		
		switch(unit){
		case 4:
			place(14, false, 1, 4);
		case 3:
			place(14, false, 0, 4);
		case 2:
			place(14, false, 1, 0);
		case 1:
			place(14, false, 0, 0);
		}
	}
	// 处理 2*3 隔间
	const uint8_t* map = nullptr;
	if(item[7]){ // 2*3
		place(7, false, 0, 1);
		--item[7];
		map = DFBS_Query::query(13, item); // 5*6
	}else if(item[12]){ // 1*3
		place(12, false, 0, 1);
		// 需要回溯，记录回溯前尝试的物品
		int item3 = 1, item2 = 0, item1 = 0;
		if(--item[12]){ // +1*3
			place(12, false, 1, 1);
			--item[12];
			item3 = 2;
		}else if(item[13]){ // +1*2
			place(13, false, 1, 1);
			--item[13];
			item2 = 1;
			if(item[14]){
				place(14, false, 1, 3);
				--item[14];
				item1 = 1;
			}
		}else{ // +1*1
			item1 = min(3, item[14]);
			switch(item1){
			case 3:
				place(14, false, 1, 3);
			case 2:
				place(14, false, 1, 2);
			case 1:
				place(14, false, 1, 1);
			}
			item[14] -= item1;
		}
		map = DFBS_Query::query(13, item); // 5*6
		if(!map){
			// 失败，回溯到另一个分支
			item[12] += item3; item[13] += item2; item[14] += item1;
			bp_placement[0][1]=bp_placement[1][1]=bp_placement[0][2]=bp_placement[1][2]=bp_placement[0][3]=bp_placement[1][3]=0;
			goto Branch2;
		}
	}else{ // no 2*3, 1*3
		Branch2:;
		if(item[10]){ // 2*2
			place(10, false, 0, 1);
			--item[10];
			if(item[13]){ // +1*2（2x3 分格剩余 col3）
				place(13, true, 0, 3);
				--item[13];
			}else if(item[14]){ // +1*1
				place(14, false, 0, 3);
				if(--item[14]){ // +1*1
					place(14, false, 1, 3);
				}
			}
		}else{ // 1*2 & 1*1
			// 从左往右放 dom，从右往左放 unit
			int dom = item[13];
			if(dom > 3){dom = 3; item[13] -= 3;}
			else{item[13] = 0;}
			
			switch(dom){
			case 3:
				place(13, true, 0, 3);
			case 2:
				place(13, true, 0, 2);
			case 1:
				place(13, true, 0, 1);
			}
			
			int unit = 6-2*dom;
			if(unit > item[14]){unit = item[14]; item[14] = 0;}
			else{item[14] -= unit;}
			
			switch(unit){
			case 6:
				place(14, false, 0, 1);
			case 5:
				place(14, false, 1, 1);
			case 4:
				place(14, false, 0, 2);
			case 3:
				place(14, false, 1, 2);
			case 2:
				place(14, false, 0, 3);
			case 1:
				place(14, false, 1, 3);
			}
		}
		map = DFBS_Query::query(13, item); // 5*6
	}
	if(map){
		apply_solution((Placement(*)[9])map, 5, 6, 2, 0, true);
		return true;
	}else return false;
}
/* GT0重型战术包
11111
11111
11111
11111
11111
11111
11111
11111
11111
*/
bool solve26(){
	const uint8_t* map = DFBS_Query::query(15, item); // 5*9
	if(map){
		apply_solution((Placement(*)[9])map, 5, 9, 0, 0, true);
		return true;
	}else return false;
}
const SolveFunc bpsolve[27] = {
	 solve0, solve1, solve2, solve3, solve4, solve5, solve6, solve7, solve8,
	 solve9,solve10,solve11,solve12,solve13,solve14,solve15,solve16,solve17,
	solve18,solve19,solve20,solve21,solve22,solve23,solve24,solve25,solve26,
};

/* 
事先修改本命名域下的 item，判断 item 指定物品能否放在 bptype 背包内
成功时还会将 bp_placement 更新为一种可行摆法
如果 bptype 或 item 不合规，直接认定无解
会自行判定输入物品总格数是否超限
*/
bool query(int bptype){
	if(bptype <= 0 || bptype > DFBP_COUNT) return false;
	int vol = DFBP_SIZE[bptype][0] * DFBP_SIZE[bptype][1];
	for(int i = 1; i < ITEMTYPE_DOM; ++i){
		if(item[i] < 0 || item[i] > 15) return false;
		vol -= ITEMTYPE_SIZE[i][0] * ITEMTYPE_SIZE[i][1] * item[i];
	}
	// dom 部分
	if(item[ITEMTYPE_DOM] < 0 || item[ITEMTYPE_DOM] > 22) return false;
	vol -= 2 * item[ITEMTYPE_DOM];
	// unit 部分
	if(item[ITEMTYPE_UNIT] < 0 || item[ITEMTYPE_UNIT] > 45) return false;
	vol -= item[ITEMTYPE_UNIT];
	if(vol < 0) return false;
	else return bpsolve[bptype]();
}

} // DFBS_BPSolver

