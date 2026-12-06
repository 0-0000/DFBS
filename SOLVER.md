# SOLVER —— `dfs.hpp` 精确搜索

`DFBS_DFSSolver` 回答一个问题：给定背包 `bp_row × bp_col` 和物品计数 `item[1..14]`，是否存在不重叠、不越界的摆放；有解时在 `bp_placement[MAX_ROW][MAX_COL]` 的**左上角**记 `type | rotate<<4`。

入口：

```cpp
DFBS_DFSSolver::bp_row = r;  DFBS_DFSSolver::bp_col = c;
DFBS_DFSSolver::item[t] = n;              // t = 1..14
bool ok = DFBS_DFSSolver::solve();        // 有解填 bp_placement
```

## 1. 数据表示

- 格子用 45 位以内的位图（`uint64_t`）：`filled`（已放物品）、`skipped`（确定留空）；
- `ANCHOR[t][idx]`：type `t` 以格 `idx` 为左上角的所有合法摆放（含旋转），`CMASK` 为对应的格子掩码；
- 搜索顺序 `ORDER[]` 由面积降序稳定排序得到（与 `defs.h` 编号无关）；
- 物品计数打包成 `cp`（每类占 `WIDTH[t]` 位，恰好能表示 `N / area`），作为记忆键的一部分。

## 2. 搜索骨架

行优先取**第一个未定格的格子** `idx`，只有两种可能：

1. **以 `idx` 为左上角放一件物品**（锚定引理：该格若被某件物品覆盖，其左上角不可能在更早的格子——更早的格子都已定为"占"或"空"）；枚举所有能放下的 type/旋转；
2. **该格留空**（gap），消耗 1 点"空格预算"。

```
dfs(filled, skipped, rem, skipsLeft):
    if rem == 0: return true
    free = popcount(~(filled|skipped))
    if rem > free: return false
    key = canonical(filled, skipped, counts)
    if TT has key: return false
    剪枝（见 §3）
    idx = 第一个未定格
    for 每个 type t 和以 idx 为左上角的摆法 p:
        if p 与已定格冲突: continue
        放 p; if dfs(...): return true; 撤销
    if skipsLeft > 0 and dfs(filled, skipped|bit(idx), rem, skipsLeft-1): return true
    TT.put(key); return false
```

- 空格预算是 **`N - 物品总面积`**（背包不必填满，但空格数不能超过这个值）；
- `rem` 是剩余物品的总面积，因此 `rem ≤ free` 恒成立；`rem == free` 时进入"精确覆盖"模式（不允许再有空格）。

## 3. 剪枝

| 剪枝 | 触发条件 | 理由 |
|---|---|---|
| 面积 | `rem > free` | 空格不够 |
| 死物品 | 某类剩余物品在当前未定格里找不到任何不冲突的摆法 | 该件永远放不下 |
| 连通块（精确模式） | 未定格被切成若干连通块：任一块放不下一件、或面积小于最小物品、或块的面积无法由剩余物品的子集和拼出 | 精确覆盖下每块必须被恰好填满 |
| 连通块（非精确） | 某块放不下任何物品 → 整块只能留空，累计超过空格预算即失败 | 空格预算有限 |
| 记忆化 | 相同（规范化后的 `filled`/`skipped`/计数）状态已经证明无解 | 避免重复搜索 |

子集和用位运算背包实现（`reach |= reach << area`），上限为块面积。

## 4. 失败态记忆化

- 键 = `(filled, skipped, cp)`，只记**无解**；有解会立刻返回，不写表；
- **4 对称规范化**：`filled`/`skipped` 取原图、上下翻转、左右翻转、180° 四种变换中字典序最小的组合，提升命中；
- 4 路组相联、`2^20` 槽、精确匹配（比较完整键，不做只存部分位的近似）；
- **换背包规格时清空**（`board_init`）：位图在不同 `R×C` 下含义不同，跨规格共享会出现假阴性。

## 5. 见证快速扩展（`fast_extend`）

`memo` 的枚举是"在已知有解的状态上再加一件"，绝大多数调用只差一件物品。因此 `solve()` 先：

1. 把当前 `bp_placement` 解析成位图 `occ` 和已用计数 `used[]`；若见证越界/重叠/超出目标计数，放弃快速路径；
2. 算出差额 `def[t] = item[t] - used[t]`；若无差额直接成功；
3. 按面积序对每件差额物品做 first-fit（在空格里找第一个可放位置），全部塞下则把新增物品写进 `bp_placement` 并返回 true；
4. 任何一件塞不下就**不改动** `bp_placement`，回退到完整重解（允许重排）。

这条路径只加速"有解"的判定：返回 true 时确实构造出了合法摆法，返回 false 时不改变任何状态，因此**不影响可解性结论**。

## 6. dom 层专用：`greedy_dom(maxc)`

`memo` 在 dom（1×2）层需要把 dom 尽量填满。逐件 `add` 会让 first-fit 越来越碎、反复触发完整重解，所以提供 `greedy_dom(maxc)`：直接把当前见证的空位按扫描序贪心填 dom，返回实际填入数。`memo` 再用它作为下界，自上而下探测真实极大值（见 [ARCHITECTURE.md](ARCHITECTURE.md) §3）。

## 7. 自检

每次成功求解都调用 `verify()`：检查越界、重叠、数量与 `item[]` 一致；任一不符直接 `exit(3)`。宁可让生成器失败，也不产出错误的表。

## 8. 实测（i5-13500H，`-O3`）

生成完整 `DFBS.dat`（15 种背包、41,935 个状态）：

| 指标 | 数值 |
|---|---|
| `solve()` 调用 | 47,715 |
| 快速扩展命中 | 35,280 |
| 完整重解 | 12,435 次，合计 0.483 s |
| 求解耗时合计 | **0.445 s** |
| 单次中位 / 最大 | ~0 ms / 5.262 ms |
| Top10 单次耗时 | 3.2 – 5.3 ms |

产出的表与仓库内 `DFBS.dat` 逐字节相同（MD5 `63E8C69F…`），可用 [TESTING.md](TESTING.md) 的方法复验。

## 9. 正确性要点

- **锚定引理**：行优先第一个未定格若被覆盖，其左上角必在该格，故只需枚举"以该格为左上角"的摆法，不丢解；
- **gap 预算**：空格数恰为 `N - 总面积`，多留一格必然放不下全部物品，故预算用尽即失败；
- **剪枝保序**：所有剪枝都基于"已定格不可再动"的单调事实（放不下的物品不会因为后续放置而变得可放）；
- **记忆化键充分**：`filled`/`skipped`/计数相同的两个状态，后续可行性与历史无关；对称变换是背包的保解变换，规范化不改变可解性；
- **快速路径**：见 §5，只在能构造出合法摆法时成功。
