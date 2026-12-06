# 《三角洲行动》 背包装填问题求解器

给《三角洲行动》的全部 26 种背包做装箱求解：**给定《三角洲行动》背包类型和《三角洲行动》物品规格清单，判断能否装下，并给出一种摆法**。
配套一个离线**记忆化表生成器**：把 15 种矩形子背包在所有物品数量组合下的解预先算好，存成 `DFBS.dat`，供交互程序二分查询。

> 由于当前基于物品优先的搜索被基于背包格优先的搜索完爆，因此停止进一步维护，本项目的 `defs.h`, `memo.hpp`, `query.h`, `DFBS.hpp`, `DFBS.cpp` 则转移到那个项目中继续维护。

## 组成

| 文件                  | 作用                                                                       |
| ------------------- | ------------------------------------------------------------------------ |
| `defs.h`            | 14 种物品的尺寸表 `ITEMTYPE_SIZE`（type 1..12 可调顺序，13=1\*2(dom)、14=1\*1(unit)）   |
| `dfs.hpp`           | 矩形背包的 DFS 搜索（`DFBS_DFSSolver::solve()`），可选 `DFBS_TAB` 宏走硬编码表             |
| `memo.cpp`          | 生成器主程序：枚举 15 种矩形背包的所有状态，写 `DFBS.dat`（调试模式下同时写 `DFBS.log`）                |
| `memo.hpp`          | 矩形背包规格 `RECTTYPE_SIZE`、磁盘记录 `BPData_S`、内存记录 `BPData`、输出文件名 `MEMO_TARGET` |
| `query.hpp`         | 读 `DFBS.dat` 到内存（`DFBS_Query::init()`）并按 (背包, 物品数量) 二分查询                 |
| `DFBS.hpp`          | 26 种 DF 背包：分格图、每种包的 `solveN()`、把子包解贴到分格上的 `apply_solution()`             |
| `DFBS.cpp`          | 交互主程序：读背包编号 + 物品行，打印"有解/无解"和字符图                                          |
| `gen_hard_table.py` | 由 `DFBS.dat` + `DFBS.log` 生成 `hard_table.hpp`（仅用于加速重新生成表）                |
| `test_dfbs.py`      | 黑盒测试：内置困难用例，检验判定与摆法                                                      |
| `ITEM_ORDER_TEST/`  | itemtype 顺序的性能实验（见 [ITEMTYPE_ORDER.md](ITEMTYPE_ORDER.md)）               |

## 快速开始

编译统一用 `g++ -O3 -std=c++17`（不开优化会慢一个数量级）。

### 1. 生成记忆化表

```bat
g++ -O3 -std=c++17 -o memo.exe memo.cpp
memo.exe                    :: 只写 DFBS.dat（约 1.4 MB，41935 条）
memo.exe dbg.txt 200        :: 另写调试信息，并产生 DFBS.log（供打表用）
```

产物 `DFBS.dat` 必须和 `DFBS.exe` 放在同一目录（程序按当前目录找文件）。

### 2. 交互查询

```bat
g++ -O3 -std=c++17 -o DFBS.exe DFBS.cpp
DFBS.exe
```

```
输入背包类型(输入 0 退出): 26
输入物品(a*b a*b c*d)，空行退出:
4*4 4*4 1*6 1*5 1*2
<空行>
有解，花费 900ns
aaaab
aaaab
aaaab
aaaab
ccccb
ccccb
ccccd
ccccd
eeeee
输入背包类型(输入 0 退出): 0
```

- 背包编号 1..26，对应 `DFBS.hpp` 里的 `DFBP_NAME`；
- 物品写成 `行*列`（可转置），多个物品用空格分隔，空行结束本组；
- 输出是"背包分格图"本身：行数 = `DFBP_SIZE[bp][0]`，列数 = `[1]`，字母表示物品，`.` 表示空。

### 3. 测试

```bat
python test_dfbs.py      :: 23 个内置用例，约 0.1 s
```

更细的说明见 [TESTING.md](TESTING.md)。

## 数据文件

| 文件               | 格式                | 说明                                                                 |
| ---------------- | ----------------- | ------------------------------------------------------------------ |
| `DFBS.dat`       | 60 B 头 + 34 B × N | 头 = 15 个 int（每种矩形背包的状态数），记录 = 12 个物品计数（4 bit×12）+ 44 格摆法（5 bit×44） |
| `DFBS.log`       | 73 B/条            | 调试模式下记录的单次 ≥10 µs 的求解（行、列、物品、结果、耗时、摆法），供 `gen_hard_table.py` 用     |
| `hard_table.hpp` | 生成                | 困难题目的答案表，仅在编译 memo 时加 `-DDFBS_TAB` 才会用到                            |

## 文档

- [ARCHITECTURE.md](ARCHITECTURE.md)：程序/模块关系、数据流、关键流程图
- [TESTING.md](TESTING.md)：测试入口与覆盖范围
- [ITEMTYPE_ORDER.md](ITEMTYPE_ORDER.md)：itemtype 顺序对搜索效率的影响与推荐顺序

## 注意

- 两类坐标：`memo`/`query` 内部用矩形背包的 `[5][9]`（行×列）；`DFBS.hpp` 起改用 DF 背包分格图的 `[9][5]`（图行×图列）。改代码时不要混用。
- `DFBS.hpp` 里 `place(type, ...)` 的 type 是按 `defs.h` 编号写死的；如果调整 `ITEMTYPE_SIZE` 顺序，需要同步改这些调用。
