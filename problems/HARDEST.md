# 最困难背包装填问题

对最大的 5*9 背包，运行 itemorder/memo 程序，追踪搜索时长最长的问题列出此最困难背包装填问题（4 轮测试，耗时取中位数）：

- 按单次 `solve()` 耗时排序，取有解前 24 例、无解前 12 例；
- 背包按 DF 实际朝向画成 **9 行 × 5 列**，每件物品占一个字符；
- 有解画最终摆法；无解先画失败前一步的可行摆法，空一行后用 `#` 画出待加物品。
- 使用的搜索算法是 itemorder 中的按物品优先的 DFS 搜索算法，且没有使用查表加速，不是按网格优先的搜索算法。

## 有解（Top 24）

### 1. 72.117 ms

物品：2\*2×1 1\*5×1 1\*3×12

```
aagil
aagil
begil
begjm
begjm
cfhjm
cfhkn
cfhkn
dddkn
```

图例：a=2\*2，b–f=1\*3×5，g=1\*5，h–n=1\*3×7

### 2. 50.094 ms

物品：1\*4×3 1\*3×11

```
adddl
aeeel
afhjl
afhjm
bfhjm
bgijm
bgikn
bgikn
ccckn
```

图例：a–b=1\*4×2，c–i=1\*3×7，j=1\*4，k–n=1\*3×4

### 3. 15.837 ms

物品：2\*2×2 1\*4×1 1\*3×11

```
aagil
aagil
bbgil
bbgjm
cfhjm
cfhjm
cfhkn
dddkn
eeekn
```

图例：a–b=2\*2×2，c–f=1\*3×4，g=1\*4，h–n=1\*3×7

### 4. 15.030 ms

物品：2\*4×1 1\*4×1 1\*3×11

```
aafhk
aafhk
aafhk
aafil
begil
begil
begjm
cccjm
dddjm
```

图例：a=2\*4，b–e=1\*3×4，f=1\*4，g–m=1\*3×7

### 5. 11.294 ms

物品：2\*2×2 1\*6×1 1\*4×1 1\*3×9

```
aagik
aagik
bbgik
bbgil
cfhil
cfhil
cfhjm
dddjm
eeejm
```

图例：a–b=2\*2×2，c–f=1\*3×4，g=1\*4，h=1\*3，i=1\*6，j–m=1\*3×4

### 6. 10.940 ms

物品：2\*4×1 1\*6×1 1\*4×1 1\*3×9

```
aafhj
aafhj
aafhj
aafhk
beghk
beghk
begil
cccil
dddil
```

图例：a=2\*4，b–e=1\*3×4，f=1\*4，g=1\*3，h=1\*6，i–l=1\*3×4

### 7. 10.719 ms

物品：2\*3×1 1\*5×1 1\*4×1 1\*3×10

```
aagik
aagik
aagik
bdddl
beeel
bfhjl
bfhjm
bfhjm
cccjm
```

图例：a=2\*3，b=1\*5，c–i=1\*3×7，j=1\*4，k–m=1\*3×3

### 8. 7.449 ms

物品：2\*2×1 2\*3×1 1\*6×1 1\*5×1 1\*4×6

```
aafgi
aafgi
befgi
befgi
befhi
befhj
ccchj
ccchj
ddddj
```

图例：a=2\*2，b=1\*4，c=2\*3，d–e=1\*4×2，f=1\*6，g–h=1\*4×2，i=1\*5，j=1\*4

### 9. 7.118 ms

物品：2\*2×1 1\*5×1 1\*4×3 1\*3×8

```
aagik
aagik
begik
behjl
behjl
behjl
bfffm
ccccm
ddddm
```

图例：a=2\*2，b=1\*5，c–e=1\*4×3，f–m=1\*3×8

### 10. 5.871 ms

物品：3\*3×1 2\*2×2 1\*4×7

```
aeeee
afffi
afffi
afffi
bbghi
bbghj
ccghj
ccghj
ddddj
```

图例：a=1\*4，b–c=2\*2×2，d–e=1\*4×2，f=3\*3，g–j=1\*4×4

### 11. 4.650 ms

物品：2\*2×1 1\*5×2 1\*4×7 1\*3×1

```
aaggg
aahij
bfhij
bfhij
bfhij
bfhik
cccck
ddddk
eeeek
```

图例：a=2\*2，b–f=1\*4×5，g=1\*3，h–i=1\*5×2，j–k=1\*4×2

### 12. 4.187 ms

物品：2\*4×1 1\*6×2 1\*4×1 1\*3×7

```
aafhj
aafhj
aafhj
aafhj
beghj
beghj
begik
cccik
dddik
```

图例：a=2\*4，b–e=1\*3×4，f=1\*4，g=1\*3，h=1\*6，i=1\*3，j=1\*6，k=1\*3

### 13. 4.092 ms

物品：2\*2×2 1\*6×2 1\*4×1 1\*3×7

```
aagik
aagik
bbgik
bbgik
cfhik
cfhik
cfhjl
dddjl
eeejl
```

图例：a–b=2\*2×2，c–f=1\*3×4，g=1\*4，h=1\*3，i=1\*6，j=1\*3，k=1\*6，l=1\*3

### 14. 3.857 ms

物品：2\*3×1 1\*4×9 1\*3×1

```
adddd
aeehj
aeehj
aeehj
bfghj
bfgik
bfgik
bfgik
cccik
```

图例：a–b=1\*4×2，c=1\*3，d=1\*4，e=2\*3，f–k=1\*4×6

### 15. 3.830 ms

物品：2\*2×1 2\*3×1 1\*6×1 1\*4×7

```
aafgi
aafgi
befgi
befgi
befhj
befhj
ccchj
ccchj
dddd.
```

图例：a=2\*2，b=1\*4，c=2\*3，d–e=1\*4×2，f=1\*6，g–j=1\*4×4

### 16. 3.776 ms

物品：2\*2×1 1\*6×1 1\*4×2 1\*3×9

```
aagik
aagik
bdgik
bdhjl
bdhjl
bdhjl
beeem
bfffm
ccccm
```

图例：a=2\*2，b=1\*6，c–d=1\*4×2，e–m=1\*3×9

### 17. 3.173 ms

物品：3\*3×1 2\*2×2 2\*4×1 1\*4×5

```
aeeee
afffh
afffh
afffh
bbggh
bbggi
ccggi
ccggi
ddddi
```

图例：a=1\*4，b–c=2\*2×2，d–e=1\*4×2，f=3\*3，g=2\*4，h–i=1\*4×2

### 18. 3.155 ms

物品：2\*5×1 2\*2×2 1\*6×1 1\*5×1 1\*4×4

```
adddd
aeegh
aeegh
aeegh
aeegh
aeegi
bbffi
bbffi
cccci
```

图例：a=1\*6，b=2\*2，c–d=1\*4×2，e=2\*5，f=2\*2，g=1\*5，h–i=1\*4×2

### 19. 3.135 ms

物品：2\*5×1 2\*2×3 1\*4×5 1\*3×1

```
aaagg
bddgg
bddhh
bddhh
bddij
cddij
ceeij
ceeij
cffff
```

图例：a=1\*3，b–c=1\*4×2，d=2\*5，e=2\*2，f=1\*4，g–h=2\*2×2，i–j=1\*4×2

### 20. 2.719 ms

物品：2\*2×4 2\*3×2 1\*6×2 1\*5×1

```
aaggi
aaggi
bdddi
bdddi
beeei
beeei
bffhh
bffhh
ccccc
```

图例：a=2\*2，b=1\*6，c=1\*5，d–e=2\*3×2，f–h=2\*2×3，i=1\*6

### 21. 2.711 ms

物品：3\*3×1 2\*2×4 1\*4×5

```
aeeee
afffi
afffi
afffi
bbggi
bbggj
cchhj
cchhj
ddddj
```

图例：a=1\*4，b–c=2\*2×2，d–e=1\*4×2，f=3\*3，g–h=2\*2×2，i–j=1\*4×2

### 22. 2.695 ms

物品：1\*6×2 1\*5×1 1\*4×7

```
aeeee
affff
aghij
aghij
aghij
aghij
bbbbj
ccccj
ddddd
```

图例：a=1\*6，b–c=1\*4×2，d=1\*5，e–i=1\*4×5，j=1\*6

### 23. 2.693 ms

物品：2\*5×1 2\*2×1 1\*4×7 1\*3×1

```
adddd
aeegi
aeegi
aeegi
beegi
beehj
bffhj
bffhj
ccchj
```

图例：a–b=1\*4×2，c=1\*3，d=1\*4，e=2\*5，f=2\*2，g–j=1\*4×4

### 24. 2.629 ms

物品：1\*6×1 1\*4×3 1\*3×9

```
acfff
acggg
achjl
achjl
adhjl
adikl
bdikm
bdikm
beeem
```

图例：a=1\*6，b=1\*3，c–d=1\*4×2，e–k=1\*3×7，l=1\*4，m=1\*3

## 无解（Top 12）

### 1. 106.883 ms

当前可行状态（物品：2\*2×3 1\*5×1 1\*4×6），再加 **1\*4** 后无解：

```
aaghi
aaghi
bbghi
bbghi
ccg.j
cc..j
ddddj
eeeej
ffff.

####
```

图例：a–c=2\*2×3，d–f=1\*4×3，g=1\*5，h–j=1\*4×3

### 2. 50.963 ms

当前可行状态（物品：2\*2×3 1\*4×7），再加 **1\*4** 后无解：

```
aaegi
aaegi
bbegi
bbegi
ccfhj
ccfhj
..fhj
..fhj
dddd.

####
```

图例：a–c=2\*2×3，d–j=1\*4×7

### 3. 48.436 ms

当前可行状态（物品：2\*2×3 2\*4×1 1\*5×1 1\*4×4），再加 **1\*4** 后无解：

```
aaeeh
aaeeh
bbeeh
bbeeh
ccfgh
ccfgi
..fgi
..fgi
ddddi

####
```

图例：a–c=2\*2×3，d=1\*4，e=2\*4，f–g=1\*4×2，h=1\*5，i=1\*4

### 4. 35.601 ms

当前可行状态（物品：2\*2×5 1\*5×1 1\*4×4），再加 **1\*4** 后无解：

```
aaffi
aaffi
bbghi
bbghi
ccghj
ccghj
ddg.j
dd..j
eeee.

####
```

图例：a–d=2\*2×4，e=1\*4，f=2\*2，g=1\*5，h–j=1\*4×3

### 5. 32.178 ms

当前可行状态（物品：2\*2×3 2\*4×1 1\*4×5），再加 **1\*4** 后无解：

```
aaeeh
aaeeh
bbeeh
bbeeh
ccfgi
ccfgi
..fgi
..fgi
dddd.

####
```

图例：a–c=2\*2×3，d=1\*4，e=2\*4，f–i=1\*4×4

### 6. 32.130 ms

当前可行状态（物品：2\*2×1 1\*5×1 1\*4×8），再加 **1\*4** 后无解：

```
aaegi
aaegi
bdegi
bdegi
bdfhj
bdfhj
b.fhj
..fhj
cccc.

####
```

图例：a=2\*2，b=1\*5，c–j=1\*4×8

### 7. 26.745 ms

当前可行状态（物品：2\*2×1 2\*4×1 1\*5×1 1\*4×6），再加 **1\*4** 后无解：

```
aafgh
aafgh
bbfgh
bbfgh
bbf.i
bb..i
cccci
ddddi
eeee.

####
```

图例：a=2\*2，b=2\*4，c–e=1\*4×3，f=1\*5，g–i=1\*4×3

### 8. 25.352 ms

当前可行状态（物品：2\*2×5 1\*4×5），再加 **1\*4** 后无解：

```
aaffi
aaffi
bbghi
bbghi
ccghj
ccghj
dd..j
dd..j
eeee.

####
```

图例：a–d=2\*2×4，e=1\*4，f=2\*2，g–j=1\*4×4

### 9. 19.799 ms

当前可行状态（物品：2\*2×1 1\*6×1 1\*5×3 1\*4×4），再加 **1\*4** 后无解：

```
aadfh
aadfh
bcdfh
bcdfh
bcdfi
bcegi
bcegi
b.egi
..eg.

####
```

图例：a=2\*2，b=1\*6，c–d=1\*5×2，e=1\*4，f=1\*5，g–i=1\*4×3

### 10. 12.543 ms

当前可行状态（物品：2\*2×3 1\*6×1 1\*5×3 1\*4×2），再加 **1\*4** 后无解：

```
aaghi
aaghi
bbghi
bbghi
ccghi
ccg..
ddddd
eeee.
ffff.

####
```

图例：a–c=2\*2×3，d=1\*5，e–f=1\*4×2，g=1\*6，h–i=1\*5×2

### 11. 12.409 ms

当前可行状态（物品：2\*2×1 2\*4×1 1\*4×7），再加 **1\*4** 后无解：

```
aadfh
aadfh
bbdfh
bbdfh
bbegi
bbegi
..egi
..egi
cccc.

####
```

图例：a=2\*2，b=2\*4，c–i=1\*4×7

### 12. 11.512 ms

当前可行状态（物品：2\*2×1 1\*5×4 1\*4×4），再加 **1\*4** 后无解：

```
aadfh
aadfh
bcdfh
bcdfh
bcdfi
bcegi
bcegi
..egi
..eg.

####
```

图例：a=2\*2，b–d=1\*5×3，e=1\*4，f=1\*5，g–i=1\*4×3
