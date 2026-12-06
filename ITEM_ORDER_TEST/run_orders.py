# -*- coding: utf-8 -*-
"""ITEM_ORDER_TEST —— 比较不同 ITEMTYPE 顺序下 memo 的搜索性能。

只测 memo（不定义 DFBS_TAB、不使用 hard_table.hpp），度量：
  total   : 所有 dfs 调用耗时之和（memo 调试输出中的 "total"）
  top1/10/100 : 最慢的若干次 dfs 之和
  wall    : 进程墙钟
同时校验每个顺序产出的记忆化表与原顺序等价（header、状态集合）。

用法（在 rebuild/tab/ITEM_ORDER_TEST 下）：
    python run_orders.py                # 全部顺序，3 轮
    python run_orders.py --rounds 5
    python run_orders.py --orders orig,count_desc
"""
import os, re, shutil, statistics, subprocess, sys, time, struct

HERE = os.path.dirname(os.path.abspath(__file__))
TAB = os.path.dirname(HERE)
SRC = ["memo.cpp", "memo.hpp", "dfs.cpp"]

# 12 个可排列物品（行, 列），均满足 行 <= 列
ITEMS = [
    (4, 4), (2, 6), (3, 3), (2, 5), (3, 4), (2, 2),
    (2, 4), (2, 3), (1, 6), (1, 5), (1, 4), (1, 3),
]
DOM, UNIT = (1, 2), (1, 1)


def placements(shape):
    """该物品放进 5x9 背包、考虑旋转后的摆放数。"""
    a, b = shape
    n = (5 - a + 1) * (9 - b + 1)
    if a != b:
        n += (5 - b + 1) * (9 - a + 1) if b <= 5 and a <= 9 else 0
    return n


def area(s):
    return s[0] * s[1]


def make_orders():
    o = {}
    o["orig"] = list(ITEMS)
    o["area_desc"] = sorted(ITEMS, key=lambda s: (-area(s), -placements(s)))
    o["area_asc"] = sorted(ITEMS, key=lambda s: (area(s), placements(s)))
    o["count_desc"] = sorted(ITEMS, key=lambda s: (-placements(s), -area(s)))
    o["count_asc"] = sorted(ITEMS, key=lambda s: (placements(s), area(s)))
    o["long_first"] = sorted(ITEMS, key=lambda s: (min(s), -max(s)))
    o["square_first"] = sorted(ITEMS, key=lambda s: (0 if s[0] == s[1] else 1, -area(s)))
    o["big_first"] = sorted(ITEMS, key=lambda s: (-max(s), -min(s)))
    # 围绕原顺序的微调
    o["t_3x3first"] = [(3, 3), (4, 4), (2, 6), (2, 5), (3, 4), (2, 2), (2, 4), (2, 3), (1, 6), (1, 5), (1, 4), (1, 3)]
    o["t_2x2last"] = [(4, 4), (2, 6), (3, 3), (2, 5), (3, 4), (2, 4), (2, 3), (2, 2), (1, 6), (1, 5), (1, 4), (1, 3)]
    o["t_46swap"] = [(2, 6), (4, 4), (3, 3), (2, 5), (3, 4), (2, 2), (2, 4), (2, 3), (1, 6), (1, 5), (1, 4), (1, 3)]
    import random
    for k in (1, 2, 3):
        r = random.Random(100 + k)
        p = list(ITEMS); r.shuffle(p)
        o["rand%d" % k] = p
    return o


BASE = """#ifndef DFBS_defs
#define DFBS_defs

#include <cinttypes>

#define MAX_ROW 5
#define MAX_COL 9

// 自动生成（ITEM_ORDER_TEST）：顺序 = %(name)s
// 前 12 个 type 为可排列物品，13/14 固定为 1*2(dom)、1*1(unit)
%(desc)s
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
%(items)s
	{1,2},{1,1},
};

// 反解 type，必须按严格 [w][h] 顺序
constexpr int SIZE_ITEMTYPE[ITEMTYPE_MAXW+1][ITEMTYPE_MAXH+1] = {
%(size)s
};

// 在物品左上角位置记录放置物品状态
// 00urtttt
typedef uint8_t Placement;

#endif
"""


def render_defs(name, order):
    desc = "\n".join("// %2d:%d*%d" % (i + 1, s[0], s[1]) for i, s in enumerate(order[:6]))
    desc2 = "\n".join("// %2d:%d*%d" % (i + 7, s[0], s[1]) for i, s in enumerate(order[6:]))
    desc = "//  1..6:\n" + desc + "\n// 7..12:\n" + desc2
    items = "\t" + ",".join("{%d,%d}" % (s[0], s[1]) for s in order) + ","
    grid = [[0] * 7 for _ in range(5)]
    for t, (a, b) in enumerate(order + [DOM, UNIT], start=1):
        grid[a][b] = t
    rows = ["\t 0, 0, 0, 0, 0, 0, 0,",
            "\t//h:1  2  3  4  5  6   w"]
    for w in range(1, 5):
        rows.append("\t" + ",".join("%2d" % grid[w][h] for h in range(7)) + ",//%d" % w)
    return BASE % dict(name=name, desc=desc, items=items, size="\n".join(rows))


def parse_debug(path):
    total = None
    calls = None
    top = []
    for line in open(path, encoding="utf-8", errors="replace"):
        m = re.match(r"^total dfs:\s*(\d+)\s*$", line)
        if m:
            calls = int(m.group(1)); continue
        m = re.match(r"^total\s+(\d+)\s*$", line)
        if m:
            total = int(m.group(1)); continue
        m = re.match(r"^(\d+)\s+(\d+)\s*$", line)
        if m and not line.startswith(" "):
            top.append(int(m.group(2)))
    return total, calls, top


def header_and_states(dat, order):
    b = open(dat, "rb").read()
    hdr = struct.unpack("<15i", b[:60])
    shapes = list(order) + [DOM, UNIT]          # type i+1 -> 形状
    states = set()
    for i in range(sum(hdr)):
        rec = b[60 + i * 34: 60 + i * 34 + 34]
        slots = []
        for k in range(6):
            slots.append(rec[k] >> 4)
            slots.append(rec[k] & 15)
        cnt = {}
        for ti, c in enumerate(slots, start=1):
            if c:
                cnt[shapes[ti - 1]] = c
        states.add(tuple(sorted(cnt.items())))  # 与顺序无关
    return hdr, states


def prepare(name, order):
    d = os.path.join(HERE, "runs", name)
    os.makedirs(d, exist_ok=True)
    for f in SRC:
        shutil.copy(os.path.join(TAB, f), os.path.join(d, f))
    open(os.path.join(d, "defs.h"), "w", encoding="utf-8", newline="\n").write(render_defs(name, order))
    return d


def build(d):
    exe = os.path.join(d, "memo.exe")
    r = subprocess.run(["g++", "-O3", "-std=c++17", "-o", exe, "memo.cpp"], cwd=d,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if r.returncode != 0:
        raise RuntimeError("编译失败 %s:\n%s" % (d, r.stdout.decode("utf-8", "replace")[:1000]))
    return exe


def run_once(exe, d, timeout=300):
    t0 = time.perf_counter()
    try:
        r = subprocess.run([exe, "dbg.txt", "200"], cwd=d, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=timeout)
    except subprocess.TimeoutExpired:
        return "TIMEOUT", time.perf_counter() - t0
    wall = time.perf_counter() - t0
    if r.returncode != 0:
        return None, wall
    total, calls, top = parse_debug(os.path.join(d, "dbg.txt"))
    return (total, calls, top), wall


def main():
    rounds = 3
    if "--rounds" in sys.argv:
        rounds = int(sys.argv[sys.argv.index("--rounds") + 1])
    orders = make_orders()
    if "--orders" in sys.argv:
        want = sys.argv[sys.argv.index("--orders") + 1].split(",")
        orders = {k: v for k, v in orders.items() if k in want}

    print("准备 %d 个顺序 × %d 轮" % (len(orders), rounds))
    dirs = {}
    for name, order in orders.items():
        dirs[name] = prepare(name, order)
    exes = {}
    for name in orders:
        exes[name] = build(dirs[name])
        print("  编译 %-12s %s" % (name, "OK"))

    # 基线：原顺序的表，用于等价性校验
    if "orig" in orders:
        base_dir = dirs["orig"]; base_exe = exes["orig"]
    else:
        base_dir = prepare("orig", ITEMS); base_exe = build(base_dir)
    run_once(base_exe, base_dir)                      # 先生成基线 DFBS.dat
    base_hdr, base_states = header_and_states(os.path.join(base_dir, "DFBS.dat"), ITEMS)

    res = {k: [] for k in orders}
    screened = {}
    print("\n筛选（单轮，%.0fs 超时）..." % 60)
    for name in orders:
        data, wall = run_once(exes[name], dirs[name], timeout=60)
        screened[name] = (data, wall)
        if data == "TIMEOUT":
            print("  %-12s 超时 (%.1fs)" % (name, wall))
        elif data is None:
            print("  %-12s 运行失败" % name)
        else:
            print("  %-12s total=%.1fms wall=%.1fs" % (name, data[0] / 1000, wall))
    for r in range(max(0, rounds - 1)):
        for name in orders:
            if screened[name][0] in (None, "TIMEOUT"):
                continue
            data, wall = run_once(exes[name], dirs[name], timeout=300)
            if data in (None, "TIMEOUT"):
                continue
            total, calls, top = data
            res[name].append(dict(total=total, calls=calls, top1=top[0] if top else 0,
                                  top10=sum(top[:10]), top100=sum(top[:100]), wall=wall))
    for name in orders:
        data, wall = screened[name]
        if data in (None, "TIMEOUT"):
            res[name] = [data]
            continue
        total, calls, top = data
        res[name].append(dict(total=total, calls=calls, top1=top[0] if top else 0,
                              top10=sum(top[:10]), top100=sum(top[:100]), wall=wall))

    rows = []
    for name in orders:
        vals = [v for v in res[name] if v]
        if not vals or vals[0] == "TIMEOUT":
            rows.append((name, "TIMEOUT")); continue
        med = {k: statistics.median([v[k] for v in vals]) for k in vals[0]}
        hdr, states = header_and_states(os.path.join(dirs[name], "DFBS.dat"), orders[name])
        med["hdr_ok"] = (hdr == base_hdr)
        med["states_ok"] = (states == base_states)
        med["n_states"] = sum(hdr)
        med["calls"] = int(med["calls"])
        rows.append((name, med))
    rows.sort(key=lambda x: (x[1]["total"] if isinstance(x[1], dict) else 1e18))

    lines = ["# ITEM_ORDER_TEST 性能报告", "",
             "对象：`memo`（-O3，无 `DFBS_TAB`、无 hard_table），%d 轮取中位数。" % rounds,
             "度量：total = 所有 dfs 耗时之和；topN = 最慢 N 次之和；wall = 进程墙钟。", "",
             "| 顺序 | total(ms) | top1(ms) | top10(ms) | top100(ms) | wall(s) | dfs 次数 | 状态数 | 表一致 |",
             "|---|---|---|---|---|---|---|---|---|"]
    base_total = rows[0][1]["total"] if rows and rows[0][1] else 1
    for name, m in rows:
        if m == "TIMEOUT":
            lines.append("| %s | >60000（超时） | - | - | - | - | - | - | - |" % name); continue
        if not m:
            lines.append("| %s | 失败 | | | | | | | |" % name); continue
        lines.append("| %s | %.1f | %.1f | %.1f | %.1f | %.2f | %d | %d | %s |" % (
            name, m["total"] / 1000, m["top1"] / 1000, m["top10"] / 1000, m["top100"] / 1000,
            m["wall"], m["calls"], m["n_states"],
            "OK" if (m["hdr_ok"] and m["states_ok"]) else "**不一致**"))
    lines.append("")
    lines.append("相对 `orig` 的 total 比值：")
    for name, m in rows:
        if isinstance(m, dict):
            lines.append("- %-12s %.2fx" % (name, m["total"] / base_total))
    out = "REPORT.md"
    if "--out" in sys.argv:
        out = sys.argv[sys.argv.index("--out") + 1]
    open(os.path.join(HERE, out), "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
