# ARCHITECTURE —— 程序与代码关系

## 1. 模块依赖

```
memo.exe                                DFBS.exe
├─ memo.cpp                             ├─ DFBS.cpp
│  ├─ memo.hpp   (规格/记录/MEMO_TARGET) │  └─ DFBS.hpp   (26 种包的分格图与 solveN)
│  └─ dfs.cpp    (矩形包搜索 solve())    │     └─ query.hpp  (读 DFBS.dat + 二分查询)
│     └─ defs.h  (物品尺寸 ITEMTYPE_SIZE)│        └─ memo.hpp
└─ 可选: -DDFBS_TAB → hard_table.hpp     └─ defs.h
```

```mermaid
graph TD
    defs["defs.h<br/>物品尺寸"] --> dfs["dfs.cpp<br/>矩形包 DFS"]
    memo_h["memo.hpp<br/>规格/记录"] --> dfs
    dfs --> memo["memo.cpp<br/>生成器 main"]
    memo --> dat[("DFBS.dat")]
    memo -.调试模式.-> log[("DFBS.log")]

    memo_h --> q["query.hpp<br/>读表/查询"]
    q --> dfbs_h["DFBS.hpp<br/>26 种 DF 背包"]
    dfbs_h --> dfbs["DFBS.cpp<br/>交互 main"]

    log -.gen_hard_table.py.-> tab["hard_table.hpp"]
    dat -.gen_hard_table.py.-> tab
    tab -. -DDFBS_TAB .-> memo
```

要点：`dfs.cpp` 只被 `memo.cpp` 包含；`DFBS.exe` 不含 DFS，只查表 + 按包分格拼装。

## 2. 数据流

```mermaid
flowchart LR
    A["memo 枚举 15 种矩形背包"] --> B["DFBS.dat<br/>41935 条状态"]
    A -->|调试模式| C["DFBS.log<br/>慢调用记录"]
    C --> D["gen_hard_table.py"]
    B --> D
    D --> E["hard_table.hpp"]
    E -->|"memo -DDFBS_TAB"| A
    B --> F["DFBS.exe<br/>init: 全表读入内存"]
    F --> G["交互: 背包号 + 物品清单"]
    G --> H["判定 + 字符图"]
```

`hard_table.hpp` 只是让**重新生成表**更快：把上次运行中耗时 ≥ 阈值的题目直接写死，命中就跳过 DFS，未命中的仍走原搜索，结果表完全一致。

## 3. 关键流程

### 3.1 memo 枚举（生成记忆化表）

```mermaid
flowchart TD
    M["main"] --> H["写 15 个 int 头占位"]
    H --> L["依次处理 recttype 1 到 15"]
    L --> E["enumrate 从 type 1 开始"]
    E --> C["type 是 13 吗"]
    C -->|否| T["尝试放 0 到 max 个"]
    T --> E
    C -->|是| D["循环放 dom 直到失败"]
    D --> R["写一条 BPData_S 记录"]
    R --> L
    L --> F["回填每种包的状态数"]
```

每个 `add()` 都是一次独立的完整搜索：`item[type]++` → `solve()` → 成功则保留摆法，失败则回滚。

### 3.2 矩形包搜索（`dfs.cpp`）

```
solve()  ──(DFBS_TAB)── 查 hard_table.hpp ──命中──> apply_hard()
   │                                        └未命中┐
   └─(无宏)──────────────────────────────────────────┴─> dfs()

dfs(): 清空 bp_map / bp_placement
       按 type 从小到大放置；同一 type 的多件按 (rotate, row, col) 字典序
       第一个物品只试左上四分之一（翻转对称）；放置 1*2 时走 DomFast 最大匹配
       全部放完 → true
```

### 3.3 DFBS 查询

```mermaid
flowchart TD
    I["init 读 DFBS.dat"] --> Q["query 传入 bptype"]
    Q --> V["数量与面积合法吗"]
    V -->|否| N["无解"]
    V -->|是| S["按 bptype 分派 solveN"]
    S --> A["纯矩形包 查子矩形解"]
    S --> B["分格包 摆小格加查主区"]
    A --> P["bp_placement"]
    B --> P
    P --> O["打印字符图"]
```

## 4. 数据结构

| 名字                    | 位置                                     | 含义                                                       |
| --------------------- | -------------------------------------- | -------------------------------------------------------- |
| `ITEMTYPE_SIZE[type]` | `defs.h`                               | 物品尺寸 `{行, 列}`，type 1..12 可调顺序，13=dom、14=unit             |
| `RECTTYPE_SIZE[k]`    | `memo.hpp`                             | 15 种矩形子背包 `{行, 列}`：2\*4 … 5\*9                           |
| `BPData_S`            | `memo.hpp`                             | 磁盘记录，34 B：12 个计数（4 bit×12）+ 44 格摆法（5 bit×44）             |
| `BPData`              | `memo.hpp`                             | 内存记录：`id`（背包类型+12 个计数+dom 数）+ 45 格 `Placement`（含 used 位） |
| `item[15]`            | `dfs.cpp` / `DFBS.hpp`                 | 当前物品数量                                                   |
| `bp_placement`        | `dfs.cpp` `[5][9]`；`DFBS.hpp` `[9][5]` | 摆法：物品左上角记 `type \| rotate<<4`，搜索侧另有 used 位               |
| `DFBP_SIZE[bp]`       | `DFBS.hpp`                             | 26 种 DF 背包的分格图尺寸 `{图行, 图列}`                              |

## 5. 两个必须知道的约定

1. **坐标不同**：`memo`/`query` 用矩形背包坐标 `[行][列]`（最多 5×9）；`DFBS.hpp` 起用 DF 分格图坐标 `[图行][图列]`（最多 9 行×5 列）。`apply_solution()` 负责两者转换（`transport` 表示子包是否转置）。
2. **type 编号写死**：`DFBS.hpp` 的 `place(type, ...)` 与 `query(k)` 里的 k 是按当前 `defs.h` 顺序写的。调整 `ITEMTYPE_SIZE` 顺序时，这些调用要同步改；`memo`/`DFBS.dat` 本身不受影响。
