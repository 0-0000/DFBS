# PUBLISHING —— 仓库组织与发布方式

## 1. 版本与分支

仓库用 **3 个分支**对应 3 个版本，每个分支的根目录就是该版本的项目根：

| 分支 | 内容 | 标签 | 状态 |
|---|---|---|---|
| `main` | 当前版本：网格精确搜索（`dfs.hpp`）+ 离线记忆化表 | `v1.0.0` | 活跃 |
| `itemorder` | 上一版：按物品顺序的 DFS（`dfs.hpp` 旧实现）+ 硬编码表 `hard_table.hpp` | `v0.9.0` | 停止维护 |
| `unrefactored` | 最初版本：`DFBS.h` / `DFBS_init.cpp` / `DFBS_main.cpp` | `v0.1.0` | 停止维护 |

## 2. 仓库里放什么

**跟踪（每个分支）**：源码、文档、`problems/`（当前版本）、`LICENSE`、`.gitignore`。

**不跟踪（`.gitignore` 已配置）**：

- `*.exe`、`*.dat`、`*.log` —— 可执行文件与数据表放 **release 附件**；
- `bin/`、`itemorder/`、`unrefactored/` —— 内容已分别在对应分支，不重复跟踪；
- `BACKGROUND.md` —— 含 B 站评论引用，仅本地保留，不发布；
- `itemorder/ITEM_ORDER_TEST/runs/` —— 可重新生成的测试运行目录。

## 3. 发布附件（每个 tag 的 Release）

| 文件 | 大小 | SHA256 |
|---|---|---|
| `memo.exe` | 334,965 B | `4669FB06B9017EB1A3BA328054A3008C5F70F5ACD4CB69FEFB95F29EF6BEA65E` |
| `DFBS.exe` | 577,678 B | `07EA52C782A9BF56523563998C35A1CC3D6C83F658569B23E5105FA736EB6CB7` |
| `DFBS.dat` | 1,425,850 B | `179B8000E594EE8B71000E4C1A01E158E8772E709CB432CB8D0FD733ECA62FA0` |

> 上表是本机用 `g++ -O3 -std=c++17 -Wall` 重新构建的结果；`DFBS.dat` 与旧表逐字节一致（哈希相同）��`.exe` 会因编译器版本/时间戳不同而哈希不同，发布时以实际上传文件为准。

构建与自检：

```bat
g++ -O3 -std=c++17 -Wall -o memo.exe memo.cpp
g++ -O3 -std=c++17 -Wall -o DFBS.exe DFBS.cpp
memo.exe gen.dat
fc /b gen.dat DFBS.dat        :: 必须无差异（41,935 条状态、1,425,850 字节）
```

`v0.9.0`（itemorder 分支）的附件为旧版 `memo.exe` / `DFBS.exe` / `DFBS.dat`；`v0.1.0`（unrefactored）为 `DFBS_init.exe` / `DFBS_main.exe` / `DFBS.dat`。

## 4. Release 与 DOI

- `v1.0.2` 的 Zenodo **版本 DOI**：`10.5281/zenodo.25142892`；**概念 DOI**：`10.5281/zenodo.25128633`（徽章用这个）；
- 论文（v1.0.0）版本 DOI：`10.5281/zenodo.25171677`；概念 DOI：`10.5281/zenodo.25171676`；
- `v1.0.0`、`v1.0.1` 含 1/19/25 号背包的分格摆法缺陷，已废弃，请引用 `v1.0.2`；
- Release 描述、README 徽章与 CITATION.cff 的 doi 字段应一致；
- 后续新 Release 会得到新的版本 DOI，概念 DOI（Concept DOI）保持不变。

## 5. 发布前检查清单

- [ ] `LICENSE` 的版权行改成自己的 ID（当前是 `DFBS contributors`）；
- [ ] `README.md` 的版本说明、构建命令与当前 `main` 一致；
- [ ] `main` 上 `git status` 干净（`bin/`、`itemorder/`、`unrefactored/`、`BACKGROUND.md` 均为 ignored）；
- [ ] 三个 tag 指向正确分支的最新提交；
- [ ] Release 附件齐全、SHA256 与上表一致；
- [ ] 仓库不含 `BACKGROUND.md` 与任何 `*.dat` / `*.exe` / `*.log`。

## 6. 本地仓库命令（已执行，供复现）

```bat
git init -b main
git add -A
git commit -m "v1.0.0: 当前版本（网格精确搜索 + 离线记忆化表）"
git tag v1.0.0

:: itemorder / unrefactored：从 main 拉孤儿分支，清空后放入对应版本
git checkout --orphan itemorder_build
git rm -rf .
:: 复制 itemorder\ 内容到根目录（排除 exe/dat/log 与 ITEM_ORDER_TEST/runs）
git checkout main -- .gitignore .gitattributes LICENSE
git add -A
git commit -m "v0.9.0: itemorder 版本（按物品顺序的 DFS + 硬编码表）"
git branch -m itemorder
git tag v0.9.0
git checkout main

:: unrefactored 同理，只放 DFBS.h / DFBS_init.cpp / DFBS_main.cpp
```

> `git.exe` 不在 PATH 里时，用完整路径 `D:\ProgrammingApplications\Git\cmd\git.exe`。
