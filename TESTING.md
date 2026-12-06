# TESTING —— 测试入口

| 脚本                              | 测什么                                           | 典型耗时      |
| ------------------------------- | --------------------------------------------- | --------- |
| `test_dfbs.py`                  | DFBS 交互程序的黑盒测试：判定 + 摆法合法性                     | 0.1 s     |
| `ITEM_ORDER_TEST/run_orders.py` | itemtype 顺序对搜索性能的影响                           | 数分钟（含超时组） |
| `gen_hard_table.py`             | 由 `DFBS.dat` + `DFBS.log` 生成 `hard_table.hpp` | 秒级        |

## 1. 黑盒测试（`test_dfbs.py`）

```bat
python test_dfbs.py          :: 23 个内置用例
python test_dfbs.py -v       :: 同时打印每例的摆法
python test_dfbs.py --build  :: 先重新编译 DFBS.exe
```

前置：`DFBS.exe`、`DFBS.dat` 与本脚本同目录。启动时会打印 exe 与源码的时间戳，源文件更新过而 exe 没重编时给出"二进制可能过期"的警告。

每个用例做两件事：

1. **判定**：与脚本内置的独立穷举求解器比对（建模了 DF 背包的分格约束，允许留空）；
2. **摆法**（有解时）：把输出的字符图按字母还原成矩形，要求实心、尺寸合法、不跨分格、不越出背包图、物品多重集与输入完全一致。

用例覆盖 5\*9 最大包、小包和分格复杂的包，包含"面积不超限但无解"的构造（如 `1*6 ×7 + 1*3` 恰好 45 格却无解）。

## 2. 顺序性能实验（`ITEM_ORDER_TEST/run_orders.py`）

```bat
cd ITEM_ORDER_TEST
python run_orders.py                                    :: 全部顺序 × 3 轮，写 REPORT.md
python run_orders.py --orders orig,c_16only --rounds 5  :: 指定顺序
```

每个顺序在 `runs/<name>/` 下独立生成 `defs.h`、编译、运行 `memo`（不启用 `DFBS_TAB`），记录 `total` / `top1` / `top100` / 墙钟，并校验产出的 `DFBS.dat` 与原顺序**等价**（header、状态总数、按形状归一化的状态集合）。结论见 [ITEMTYPE_ORDER.md](ITEMTYPE_ORDER.md)。

## 3. 生成器自检（手工）

```bat
memo.exe dbg.txt 200
```

`dbg.txt` 里应看到：`total memo: 41935`、15 行 `BP r*c memo: ...`、`total dfs: ...`、最慢 200 条、`total <µs>`。

`DFBS.dat` 应为 **1,425,850 字节** = 60 字节头 + 41,935 × 34，头部 15 个 int 之和为 41,935。

## 4. 打表（可选）

```bat
memo.exe dbg.txt      :: 产生 DFBS.dat + DFBS.log
python gen_hard_table.py   :: 生成 hard_table.hpp（默认阈值 0.05 ms）
g++ -O3 -std=c++17 -DDFBS_TAB -o memo_fast.exe memo.cpp
memo_fast.exe         :: 产出的 DFBS.dat 应与普通版逐字节相同
```
