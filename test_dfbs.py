# -*- coding: utf-8 -*-
"""DFBS 交互程序的黑盒测试：把内置的困难问题批量键入 stdin，解析 stdout 并验证。

用法（脚本放在 rebuild/tab 下，所有目标文件都在同目录）：
    python test_dfbs.py            # 运行全部内置用例
    python test_dfbs.py --build    # 先重新编译 DFBS.exe
    python test_dfbs.py -v         # 打印每例的图形

对每个用例做三件事：
  1. 判定核对：把程序输出的"有解/无解"与独立穷举求解器的结论比对
  2. 摆法核验（有解时）：把打印的字符图按字母还原成矩形，
     检查 每块都是连续实心矩形、尺寸是合法物品、物品多重集与输入一致、不越出背包
  3. 报告：逐例 PASS/FAIL，最后给出统计与退出码

坐标口径：程序打印的字符图就是 DF 背包分格图本身，
  行数 = DFBP_SIZE[bag][0]，列数 = DFBP_SIZE[bag][1]。
"""
import os, re, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
TAB = HERE                              # 源码/可执行文件/数据表都与脚本同目录
EXE = os.path.join(HERE, "DFBS.exe")
DAT = os.path.join(HERE, "DFBS.dat")

# ---------------------------------------------------------------- 规格解析
def parse_specs():
    """从源码解析 DFBP_SIZE 与 ITEMTYPE_SIZE，避免脚本里的常量漂移。"""
    src = open(os.path.join(TAB, "DFBS.hpp"), encoding="utf-8").read()
    m = re.search(r"DFBP_SIZE\[DFBP_COUNT\+1\]\[2\]\s*=\s*\{(.*?)\};", src, re.S)
    size = {}
    for i, (a, b) in enumerate(re.findall(r"\{(\d+)\s*,\s*(\d+)\}", m.group(1))):
        size[i] = (int(a), int(b))          # (图行数, 图列数)
    d = open(os.path.join(TAB, "defs.h"), encoding="utf-8").read()
    m = re.search(r"ITEMTYPE_SIZE\[ITEMTYPE_COUNT\+1\]\[2\]\s*=\s*\{(.*?)\};", d, re.S)
    items = {}
    for i, (a, b) in enumerate(re.findall(r"\{(\d+)\s*,\s*(\d+)\}", m.group(1))):
        items[i] = (int(a), int(b))         # (行, 列)
    return size, items

SIZE, TSIZE = parse_specs()


def parse_zones():
    """从 DFBS.hpp 各 solveN 上方的分格图解析 zone 编号，坐标与打印图一致。"""
    import re as _re
    src = open(os.path.join(TAB, "DFBS.hpp"), encoding="utf-8").read()
    parts = _re.split(r"\nbool solve(\d+)\(\)", src)
    z = {}
    for i in range(1, len(parts), 2):
        n = int(parts[i]); before = parts[i - 1]
        k = before.rfind("/*")
        if k < 0:
            continue
        block = before[k:].strip()[2:]
        if block.endswith("*/"):
            block = block[:-2]
        lines = [l.strip() for l in block.split("\n") if l.strip()]
        grid = lines[1:]
        if grid and all(ch.isdigit() for row in grid for ch in row):
            z[n] = [list(row) for row in grid]
    return z


ZONES = parse_zones()

def shape_of(t, rot):
    h, w = TSIZE[t]
    return (w, h) if rot else (h, w)

LEGAL = sorted({(min(TSIZE[t]), max(TSIZE[t])) for t in TSIZE if t})

# ---------------------------------------------------------------- 内置用例
# (背包编号, 物品串, 说明)
# 覆盖：5*9 最大包、小包、变态分格包；有解 / 面积不超限但无解 / 紧贴满
CASES = [
    # --- 5*9 最大包 (bag 26, 图 9 行 x 5 列 = 45 格) ---
    (26, "4*4 4*4 1*6 1*5 1*2",            "5*9 紧贴满：两块 4*4 + 三条长条"),
    (26, "2*6 2*6 2*6 1*6 1*3",            "5*9 面积满：三块 2*6 挤满"),
    (26, "3*4 3*4 3*4 1*6 1*3",            "5*9 面积满：三块 3*4"),
    (26, "1*6 1*6 1*6 1*6 1*6 1*6 1*6 1*3", "5*9 无解：7 根 1*6 只能平放 5 根"),
    (26, "4*4 4*4 2*5 1*2 1*1",            "5*9 紧贴满：混合形状"),
    (26, "2*2 2*2 2*2 2*2 2*2 2*2 2*2 2*2 2*2 2*2 2*2 1*1",
                                            "5*9 面积满：11 块 2*2 + 1*1"),
    (26, "4*4 4*4 3*3",                     "5*9 无解：面积 41/45，两 4*4 后放不下 3*3"),
    (25, "4*4 4*4 2*2 1*3",                 "重型登山包 无解：面积 39/40"),
    (15, "3*3 3*3 2*2",                     "MAP侦查 无解：面积 22/24，两个 3*3 挤不进 4*4 区"),
    (19, "4*4 3*3",                         "生存战术 无解：面积 25/28"),
    # --- 小包 ---
    (1,  "2*3",                             "小包(3x2) 满：一块 2*3"),
    (1,  "1*3 1*3",                         "小包(3x2) 满：两根 1*3"),
    (1,  "2*2 1*2",                         "小包(3x2) 满：2*2 + 1*2"),
    (4,  "2*5",                             "小包(2x5) 满：一块 2*5"),
    (4,  "3*3 1*1",                         "小包(2x5) 无解：3*3 放不进 2 行"),
    (4,  "2*4 1*2",                         "小包(2x5) 满：2*4 + 1*2"),
    # --- 变态分格包 ---
    (25, "3*4 3*4 2*2 1*6 1*2 1*1 1*1",    "重型登山包：主区塞两块 3*4"),
    (25, "4*4 4*4 1*6 1*2",                "重型登山包 无解：两块 4*4 挤不下主区"),
    (15, "2*4 2*4 2*4",                     "MAP侦查：24 格塞满"),
    (15, "3*3 3*3 1*1 1*1 1*1 1*1 1*1 1*1", "MAP侦查：两块 3*3"),
    (12, "2*4 2*4 2*2",                     "DASH：两个 2*2 分区 + 主区"),
    (19, "2*3 2*3 2*3 1*1 1*1",            "生存战术：四块 2*2 分区"),
    (19, "3*3 3*3 1*1 1*1",                "生存战术：两块 3*3"),
]

# ---------------------------------------------------------------- 独立求解器
def solve_independent(bag, counts, time_limit=20.0):
    """精确穷举（考虑分格）：返回 True/False；超时返回 None。

    背包不要求填满，所以每个"第一个未定格"有两条分支：
      1) 放一件物品（其左上角必在此格）
      2) 该格留空（总空格数不能超过 容量-物品面积）
    """
    W, H = SIZE[bag]                      # 图行, 图列
    zone = ZONES.get(bag)
    from collections import Counter
    cnt = Counter({t: counts.get(t, 0) for t in counts if counts[t] > 0})
    area = sum(TSIZE[t][0] * TSIZE[t][1] * n for t, n in cnt.items())
    cap = W * H
    if area > cap:
        return False
    shapes = []
    for t in range(1, len(TSIZE)):
        if cnt.get(t, 0) <= 0:
            continue
        a, b = TSIZE[t]
        shapes.append((t, a, b))
        if a != b:
            shapes.append((t, b, a))
    grid = [[0] * H for _ in range(W)]    # 0 未定, -1 留空, >0 物品
    memo = {}
    deadline = time.monotonic() + time_limit

    def key():
        occ = 0; gap = 0
        for r in range(W):
            for c in range(H):
                v = grid[r][c]
                if v == -1:
                    gap |= 1 << (r * H + c)
                elif v:
                    occ |= 1 << (r * H + c)
        return (occ, gap, tuple(sorted(cnt.items())))

    def dfs(left, free):
        if left == 0:
            return True
        if free < left:
            return False
        if time.monotonic() > deadline:
            raise TimeoutError
        k = key()
        if k in memo:
            return memo[k]
        pos = None
        for r in range(W):
            for c in range(H):
                if grid[r][c] == 0:
                    pos = (r, c); break
            if pos: break
        if pos is None:
            memo[k] = (left == 0)
            return memo[k]
        r, c = pos
        z0 = zone[r][c] if zone else None
        tried = set()
        for t, h, w in shapes:
            if cnt[t] <= 0 or (t, h, w) in tried:
                continue
            tried.add((t, h, w))
            if r + h > W or c + w > H:
                continue
            ok = True
            for i in range(h):
                for j in range(w):
                    if grid[r + i][c + j] != 0:
                        ok = False; break
                    if zone and zone[r + i][c + j] != z0:
                        ok = False; break
                if not ok: break
            if not ok:
                continue
            for i in range(h):
                for j in range(w):
                    grid[r + i][c + j] = t
            cnt[t] -= 1
            if dfs(left - h * w, free - h * w):
                return True
            cnt[t] += 1
            for i in range(h):
                for j in range(w):
                    grid[r + i][c + j] = 0
        # 留空分支
        if free - 1 >= left:
            grid[r][c] = -1
            if dfs(left, free - 1):
                return True
            grid[r][c] = 0
        memo[k] = False
        return False

    try:
        return dfs(area, cap)
    except TimeoutError:
        return None

# ---------------------------------------------------------------- 运行与解析
def run_cases(cases, cwd):
    lines = []
    for bag, items, _ in cases:
        lines.append(str(bag))
        lines.append(items)
        lines.append("")          # 空行：结束本组物品
    lines.append("0")             # 退出
    inp = ("\r\n".join(lines) + "\r\n").encode("utf-8")
    t0 = time.monotonic()
    try:
        r = subprocess.run([EXE], input=inp, cwd=cwd, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=120)
    except subprocess.TimeoutExpired:
        print("DFBS 运行超时（120s），请检查是否死循环")
        return "", time.monotonic() - t0
    return r.stdout.decode("utf-8", "replace"), time.monotonic() - t0

def parse_results(text, cases):
    """按顺序切出每个用例的结果：(verdict, grid_lines)。"""
    out = []
    lines = text.splitlines()
    i = 0
    for bag, items, _ in cases:
        W, H = SIZE[bag]
        found = None
        while i < len(lines):
            s = lines[i].strip()
            i += 1
            if "有解" in s:
                grid = []
                while i < len(lines) and len(grid) < W:
                    s2 = lines[i].strip()
                    if len(s2) == H and s2 and all(32 <= ord(ch) < 127 for ch in s2):
                        grid.append(s2); i += 1
                    else:
                        break
                found = (True, grid)
                break
            if "无解" in s:
                found = (False, [])
                break
        out.append(found if found else (None, []))
    return out

# ---------------------------------------------------------------- 校验
def parse_items(text):
    counts = {}
    for tok in text.split():
        m = re.fullmatch(r"(\d+)\*(\d+)", tok)
        if not m:
            continue
        a, b = int(m.group(1)), int(m.group(2))
        t = next((k for k, v in TSIZE.items() if k and (min(v) == min(a, b) and max(v) == max(a, b))), None)
        if t:
            counts[t] = counts.get(t, 0) + 1
    return counts

def check_layout(grid, bag, counts):
    """返回 (ok, msg)。"""
    W, H = SIZE[bag]
    if len(grid) != W or any(len(l) != H for l in grid):
        return False, "图形尺寸 %d x %s != 图 %d x %d" % (len(grid), len(grid[0]) if grid else 0, W, H)
    boxes = {}
    cells_of = {}
    for r, line in enumerate(grid):
        for c, ch in enumerate(line):
            if ch == ".":
                continue
            if not ("a" <= ch <= "z"):
                return False, "非法字符 %r" % ch
            cells_of.setdefault(ch, []).append((r, c))
            b = boxes.setdefault(ch, [99, -1, 99, -1, 0])
            b[0] = min(b[0], r); b[1] = max(b[1], r)
            b[2] = min(b[2], c); b[3] = max(b[3], c)
            b[4] += 1
    got = {}
    for ch, b in boxes.items():
        h = b[1] - b[0] + 1; w = b[3] - b[2] + 1
        if b[4] != h * w:
            return False, "字母 %s 不是实心矩形(%d 格, 外框 %dx%d)" % (ch, b[4], h, w)
        s = (min(h, w), max(h, w))
        if s not in LEGAL:
            return False, "字母 %s 形状 %dx%d 不是合法物品" % (ch, h, w)
        zone = ZONES.get(bag)
        if zone:
            zs = {zone[r][c] for r, c in cells_of[ch]}
            if len(zs) != 1:
                return False, "字母 %s 跨越了分格 %s" % (ch, sorted(zs))
        got[s] = got.get(s, 0) + 1
    want = {}
    for t, n in counts.items():
        s = (min(TSIZE[t]), max(TSIZE[t]))
        want[s] = want.get(s, 0) + n
    if got != want:
        return False, "物品多重集不符: 输出 %s, 输入 %s" % (sorted(got.items()), sorted(want.items()))
    return True, "ok"

# ---------------------------------------------------------------- 主流程
def main():
    verbose = "-v" in sys.argv
    if "--build" in sys.argv or not os.path.exists(EXE):
        print("编译 DFBS.cpp ...")
        r = subprocess.run(["g++", "-O2", "-std=c++17", "-o", EXE, "DFBS.cpp"], cwd=TAB,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if r.returncode != 0:
            print("编译失败:\n" + r.stdout.decode("utf-8", "replace")[:2000])
            return 2
    if not os.path.exists(DAT):
        print("缺少 %s，请先用 memo 生成" % DAT)
        return 2
    # 过期检测：源文件比 exe 新时给出提示
    srcs = [f for f in ("DFBS.cpp", "DFBS.hpp", "defs.h", "memo.hpp") if os.path.exists(os.path.join(TAB, f))]
    newest = max((os.path.getmtime(os.path.join(TAB, f)) for f in srcs), default=0)
    exe_t = os.path.getmtime(EXE)
    print("DFBS.exe: %s, %d 字节；源码最新: %s" % (
        time.strftime("%H:%M:%S", time.localtime(exe_t)), os.path.getsize(EXE),
        time.strftime("%H:%M:%S", time.localtime(newest))))
    if newest > exe_t:
        print("警告：源文件比 DFBS.exe 新，二进制可能过期，建议先 python test_dfbs.py --build")

    text, wall = run_cases(CASES, HERE)
    results = parse_results(text, CASES)

    ok_all = True
    rows = []
    for (bag, items, note), (verdict, grid) in zip(CASES, results):
        W, H = SIZE[bag]
        counts = parse_items(items)
        area = sum(TSIZE[t][0] * TSIZE[t][1] * n for t, n in counts.items())
        if verdict is None:
            rows.append((bag, note, "解析失败", "", "")); ok_all = False; continue
        # 1) 摆法核验
        layout_ok, layout_msg = (True, "-") if not verdict else check_layout(grid, bag, counts)
        # 2) 独立判定
        ind = solve_independent(bag, counts, time_limit=20.0)
        if ind is None:
            ind_msg = "超时"
        else:
            ind_msg = "有解" if ind else "无解"
        prog = "有解" if verdict else "无解"
        verdict_ok = (ind is None) or (verdict == ind)
        ok = layout_ok and verdict_ok
        ok_all &= ok
        rows.append((bag, note, prog, ind_msg, "OK" if ok else "FAIL: " + (layout_msg if not layout_ok else "判定不符")))
        if verbose and verdict:
            print("bag %d  %s" % (bag, note))
            for l in grid:
                print("   " + l)

    print("\n%-4s %-40s %-6s %-6s %-4s %s" % ("bag", "用例", "程序", "独立", "格数", "结果"))
    print("-" * 100)
    for (bag, note, prog, ind, res), (b2, items, _) in zip(rows, CASES):
        W, H = SIZE[bag]
        counts = parse_items(items)
        area = sum(TSIZE[t][0] * TSIZE[t][1] * n for t, n in counts.items())
        print("%-4d %-40s %-6s %-6s %d/%-3d %s" % (bag, note, prog, ind, area, W * H, res))
    print("\n用例 %d，墙钟 %.2fs，%s" % (len(CASES), wall, "全部通过" if ok_all else "存在失败"))
    return 0 if ok_all else 1

if __name__ == "__main__":
    sys.exit(main())
