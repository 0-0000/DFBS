# ARCHITECTURE

## 1. 模块依赖

```
memo.exe                                  DFBS.exe
├─ memo.cpp                               ├─ DFBS.cpp
│  ├─ memo.hpp   (背包规格/记录/id 打包)   │  └─ DFBS.hpp   (26 种背包的分格图与 solveN)
│  └─ dfs.hpp    (精确搜索 DFBS_DFSSolver) │     └─ query.hpp  (读 DFBS.dat + 二分查询)
│     └─ defs.h  (物品尺寸/编码)           │        └─ memo.hpp
└─ 无其他依赖                              └─ defs.h
```

```mermaid
graph TD
    defs["defs.h<br/>物品尺寸/编码"] --> dfs["dfs.hpp<br/>精确搜索"]
    memo_h["memo.hpp<br/>规格/记录/id"] --> dfs
    dfs --> memo["memo.cpp<br/>生成器"]
    memo --> dat[("DFBS.dat")]
    memo_h --> q["query.hpp<br/>读表/二分查询"]
    q --> dh["DFBS.hpp<br/>26 种 DF 背包"]
    dh --> dfbs["DFBS.cpp<br/>交互主程序"]
    dat --> q
```

- `dfs.hpp` 只被 `memo.cpp` 包含；`DFBS.exe` 不含搜索，只查表 + 拼装。

## 2. 数据流

```mermaid
flowchart LR
    A["memo 枚举 15 种矩形背包"] --> B[("DFBS.dat<br/>41935 条状态")]
    B --> C["DFBS.exe 启动: init 全表读入"]
    C --> D["交互: 背包编号 + 物品清单"]
    D --> E["判定 + 9x5 字符图"]
```

生成与查询完全解耦：`DFBS.dat` 是唯一的中间产物，`memo` 重新生成后 `DFBS` 直接可用。

## 3. 生成流程（memo）

```mermaid
flowchart TD
    M["main: 打开输出, 预留 15 个 int 头"] --> L{"recttype 1..15"}
    L --> E["enumrate 从 pos 0 开始"]
    E --> P{"pos 等于 12"}
    P -->|否| T["尝试放 0..max 个 type<br/>add 有解则递归 pos+1"]
    T --> E
    P -->|是| D["dom 层: greedy_dom 填到面积上界<br/>不足则自上而下重解探测极大 k"]
    D --> R["emit_record: 记录极大态"]
    R --> L
    L --> F["flush: 按 id 排序写出本包记录"]
```

要点：

- **枚举语义**：`add(type)` = `++item[type]` 后调 `solve()`，有解则保留、无解回滚；`remove` 反向。可解性对"再加一件"单调，失败即可剪掉整枝。
- **dom 层**：先 `greedy_dom(maxc)` 贪心填到面积上界；若没填满，再从 `maxc` 往下逐个试解，利用单调性找真实极大值，避免逐件 first-fit 的碎片化。
- **记录顺序**：`defs.h` 已按面积降序编号，枚举序 = id 序，记录天然升序；`flush_records` 仍排序作保险。
- **见证不变量**：`enumrate` 退出时把求解器的 `bp_placement` 恢复为进入时的见证，使逐件 `add` 的快速路径每次都拿到正确种子（详见 [SOLVER.md](SOLVER.md)）。
- **输出**：头 15 个 int + 34 字节/条记录；主程序同时打印每种包的墙钟、状态数、solve 次数、快速命中/完整重解统计、总/中位/最大耗时与 Top10。

## 4. 查询流程（DFBS）

```mermaid
flowchart TD
    I["init 读 DFBS.dat 转成 BPData 数组"] --> Q["query 传入 bptype"]
    Q --> V["数量与面积合法吗"]
    V -->|否| N["无解"]
    V -->|是| S["按 bptype 分派 solveN"]
    S --> A["纯矩形包 查子矩形解"]
    S --> B["分格包 摆小格加查主区"]
    A --> P["apply_solution 填 bp_placement"]
    B --> P
    P --> O["打印 9x5 字符图"]
```

- `query(bptype)` 先做**硬校验**：type 1..12 计数 ≤ 15、dom ≤ 22、unit ≤ 45、总面积 ≤ 包络面积；不合规直接无解；
- 纯矩形包等价于一个 `query(k)` + `apply_solution`；分格包由手写的 `solveN()` 把若干小格用 `place()` 摆好，再把主区交给 `query(k)`；
- `apply_solution` 负责**转置与拼接**：把矩形子包的 `[5][9]` 摆法贴到 DF 背包的 `[9][5]` 分格区上（`transport` 表示子包是否转置），并处理多余的 dom、补 unit；
- 查表本身：`id = recttype<<60 | 12 个计数(4bit) | dom`，二分查找后**忽略 dom 位**（`id >> 5` 比较），因为表里存的是 dom 极大的状态。

## 5. 数据结构

| 名字                    | 位置                                     | 含义                                              |
| --------------------- | -------------------------------------- | ----------------------------------------------- |
| `ITEMTYPE_SIZE[type]` | `defs.h`                               | 物品尺寸 `{行, 列}`；type 按面积降序，13=1\*2、14=1\*1 固定     |
| `Placement`           | `defs.h`                               | 一字节 `00urtttt`：u=used（仅 DFBS 用）、r=rotate、t=type |
| `RECTTYPE_SIZE[k]`    | `memo.hpp`                             | 15 种矩形子背包 `{行, 列}`：2\*4 … 5\*9                  |
| `BPData_S`            | `memo.hpp`                             | 磁盘记录 34 B：12 个计数 × 4 bit + 44 格 × 5 bit（末格恒 0）  |
| `BPData`              | `memo.hpp`                             | 内存记录：`id` + 45 格 `Placement`（含 used 位），供二分查询    |
| `bp_placement`        | `dfs.hpp` `[5][9]`；`DFBS.hpp` `[9][5]` | 摆法：仅左上角记 `type \| rotate<<4`                    |
| `DFBP_SIZE[bp]`       | `DFBS.hpp`                             | 26 种 DF 背包分格图尺寸 `{图行, 图列}`                      |

## 6. 不变量与约定

1. **见证语义**：`solve()` 会把当前 `bp_placement` 当作已有摆法做 first-fit 扩展；因此调用方要么维护一个有效见证（`memo` 的做法），要么先清零。即使无解，`bp_placement` 也可能被改动。
2. **置换表按规格清空**：失败态记忆化的位图键在不同 `R×C` 下含义不同，换背包规格时 `board_init` 会清空，跨规格共享会产生假阴性。
3. **成功即自检**：每次成功求解都跑 `verify()`（越界/重叠/数量），失败直接 `exit(3)`——宁可报错也不输出错表。
4. **坐标**：`memo`/`query` 用 `[行][列]`（最多 5×9）；`DFBS.hpp` 用分格图 `[图行][图列]`（最多 9×5）。改代码时不要混用。
5. **type 编号写死**：`DFBS.hpp` 的 `place(type,...)`、`item[t]`、`query(k)` 的 k 都依赖 `defs.h` 当前顺序；调整顺序需同步修改（表内容等价，但记录里计数的位序会变）。
