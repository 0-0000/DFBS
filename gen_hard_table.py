# 由 Deepseek-V4.1-Flash 生成
# -*- coding: utf-8 -*-
"""由 memo 的产物生成硬编码答案表 hard_table.hpp。

用法:
    python gen_hard_table.py [DFBS.dat] [DFBS.log] [阈值ms] [输出]

DFBS.dat  : memo 输出（本脚本校验其 header 与体积）
DFBS.log  : 常规编译的 memo 运行时记录的慢调用（73 字节/条）
阈值       : 只硬编码单次耗时 >= 该值的题目，默认 0.05 ms

日志记录格式（小端）: row:i32, col:i32, item:[15]i8, res:i8, ns:u32, place:[45]u8
"""
import struct, sys, os

REC = 73
HDR = 60


def key(row, col, it):
    k = (row & 0x7) | ((col & 0xF) << 3)
    for t in range(1, 13):
        k |= (it[t] & 0xF) << (7 + 4 * (t - 1))
    return k | ((it[13] & 0x1F) << 55)


def check_dat(path):
    """校验 memo 输出：存在、长度够、15 个 int 头合法、体积与头一致。"""
    if not os.path.exists(path):
        print("缺少 %s" % path)
        return False
    b = open(path, "rb").read()
    if len(b) < HDR:
        print("%s 太短" % path)
        return False
    cnt = struct.unpack("<15i", b[:HDR])
    if any(c <= 0 for c in cnt) or len(b) < HDR + sum(cnt) * 34:
        print("%s header 无效" % path)
        return False
    print("%s: %d 条记录，header 有效" % (path, sum(cnt)))
    return True


def load_log(path, th_ns):
    data = open(path, "rb").read()
    by_key = {}
    for i in range(len(data) // REC):
        row, col = struct.unpack_from("<ii", data, i * REC)
        o = i * REC + 8
        it = tuple(data[o:o + 15])
        res = data[o + 15]
        ns = struct.unpack_from("<I", data, o + 16)[0]
        place = data[o + 20:o + 65]
        if ns < th_ns:
            continue
        k = key(row, col, it)
        if k in by_key:
            continue
        by_key[k] = (res, place)
    return by_key


def emit(by_key, out):
    keys = sorted(by_key)
    ans = []
    pool = bytearray()
    n_ok = 0
    for k in keys:
        res, place = by_key[k]
        if res:
            pool += place
            n_ok += 1
            ans.append(n_ok)
        else:
            ans.append(0)
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("// 由 gen_hard_table.py 生成，勿手改\n")
        f.write("// 条目 %d（无解 %d / 有解 %d）\n" % (len(keys), len(keys) - n_ok, n_ok))
        f.write("#pragma once\n#include <cstdint>\n\nnamespace HardTable {\n\n")
        f.write("static const int N_ENTRY = %d;\n" % len(keys))
        f.write("static const uint64_t KEY[N_ENTRY] = {\n")
        for i in range(0, len(keys), 6):
            f.write("\t" + ",".join("0x%016Xull" % k for k in keys[i:i + 6]) + ",\n")
        f.write("};\n\nstatic const uint16_t ANS[N_ENTRY] = {\n")
        for i in range(0, len(ans), 16):
            f.write("\t" + ",".join(str(a) for a in ans[i:i + 16]) + ",\n")
        f.write("};\n\nstatic const uint8_t PLACE[%d] = {\n" % len(pool))
        for i in range(0, len(pool), 36):
            f.write("\t" + ",".join(str(b) for b in pool[i:i + 36]) + ",\n")
        f.write("};\n\n")
        f.write("""inline uint64_t make_key(int row, int col, const int* item){
	uint64_t k = (uint64_t)(row & 0x7) | ((uint64_t)(col & 0xF) << 3);
	for(int t = 1; t <= 12; ++t)
		k |= (uint64_t)(item[t] & 0xF) << (7 + 4 * (t - 1));
	return k | ((uint64_t)(item[13] & 0x1F) << 55);
}

inline int find(uint64_t k){
	int lo = 0, hi = N_ENTRY - 1;
	while(lo <= hi){
		int mid = (lo + hi) >> 1;
		if(KEY[mid] == k) return mid;
		if(KEY[mid] < k) lo = mid + 1; else hi = mid - 1;
	}
	return -1;
}

} // namespace HardTable
""")
    print("写出 %s：%d 条（无解 %d / 有解 %d），摆法池 %d B"
          % (out, len(keys), len(keys) - n_ok, n_ok, len(pool)))


def main():
    dat = sys.argv[1] if len(sys.argv) > 1 else "DFBS.dat"
    log = sys.argv[2] if len(sys.argv) > 2 else "DFBS.log"
    th = float(sys.argv[3]) if len(sys.argv) > 3 else 0.05
    out = sys.argv[4] if len(sys.argv) > 4 else "hard_table.hpp"
    if not check_dat(dat) or not os.path.exists(log):
        print("跳过生成")
        return 1
    by_key = load_log(log, th * 1e6)
    if not by_key:
        print("日志里没有达到阈值的题目")
        return 1
    emit(by_key, out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
