# 答案

判定与摆法均来自 `memo` 的穷举结果（无查表），括号内是该题在 memo 中的单次求解耗时。

## 题目 1

**有解**（1.169 ms）

物品：3\*3×1 2\*2×2 1\*6×2 1\*4×4

```
aahhi
aahhi
bbbbi
cdddi
cdddi
cdddi
ceeee
cffff
cgggg
```

图例：a=2\*2，b=1\*4，c=1\*6，d=3\*3，e–g=1\*4×3，h=2\*2，i=1\*6

## 题目 2

**有解**（0.692 ms）

物品：2\*4×1 2\*3×1 1\*6×1 1\*4×1 1\*3×7

```
aaegi
aaegi
aaegi
aaegj
bbfgj
bbfgj
bbfhk
ccchk
dddhk
```

图例：a=2\*4，b=2\*3，c–d=1\*3×2，e=1\*4，f=1\*3，g=1\*6，h–k=1\*3×4

## 题目 3

**有解**（0.998 ms）

物品：2\*2×2 1\*6×1 1\*5×2 1\*4×3 1\*3×3

```
aafhj
aafhj
bbfhj
bbfhj
cefhj
ceghk
cegik
cegik
dddik
```

图例：a–b=2\*2×2，c=1\*4，d=1\*3，e=1\*4，f=1\*5，g=1\*3，h=1\*6，i=1\*3，j=1\*5，k=1\*4

## 题目 4

**有解**（1.055 ms）

物品：3\*3×1 2\*2×4 2\*3×1 1\*6×2

```
aaffh
aaffh
bccch
bccch
bccch
bdd.h
bddgg
beegg
.eegg
```

图例：a=2\*2，b=1\*6，c=3\*3，d–f=2\*2×3，g=2\*3，h=1\*6

## 题目 5

**无解**（6.263 ms）

物品：2\*2×3 2\*4×1 2\*3×4

memo 的穷举搜索已确认该组合无解；该题即 HARDEST 中「当前状态 + 再加 2\*3」的失败条目。

## 题目 6

**无解**（7.529 ms）

物品：2\*5×1 2\*2×1 1\*6×1 1\*5×1 1\*4×5

memo 的穷举搜索已确认该组合无解；该题即 HARDEST 中「当前状态 + 再加 1\*4」的失败条目。

## 题目 7

**有解**（2.695 ms）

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

## 题目 8

**有解**（0.941 ms）

物品：2\*4×1 2\*3×1 1\*5×1 1\*4×2 1\*3×6

```
aaeee
aafff
aaghj
aaghj
bbghj
bbghj
bbgik
cccik
dddik
```

图例：a=2\*4，b=2\*3，c–f=1\*3×4，g=1\*5，h=1\*4，i=1\*3，j=1\*4，k=1\*3

## 题目 9

**有解**（2.719 ms）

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

## 题目 10

**有解**（72.117 ms）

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

## 题目 11

**无解**（7.710 ms）

物品：2\*2×5 2\*3×2 1\*6×2

memo 的穷举搜索已确认该组合无解；该题即 HARDEST 中「当前状态 + 再加 1\*6」的失败条目。

## 题目 12

**无解**（8.281 ms）

物品：2\*2×3 2\*4×1 2\*3×2 1\*6×2

memo 的穷举搜索已确认该组合无解；该题即 HARDEST 中「当前状态 + 再加 1\*6」的失败条目。

## 题目 13

**有解**（0.714 ms）

物品：2\*5×1 2\*2×1 1\*5×1 1\*4×2 1\*3×6

```
aaeee
aafff
aaghj
aaghj
aaghj
bbghj
bbgik
cccik
dddik
```

图例：a=2\*5，b=2\*2，c–f=1\*3×4，g=1\*5，h=1\*4，i=1\*3，j=1\*4，k=1\*3

## 题目 14

**有解**（0.651 ms）

物品：3\*4×1 2\*2×1 2\*4×1 1\*5×2 1\*4×2 1\*3×1

```
aaaag
aaaag
aaaag
bbdfg
bbdfh
ccdfh
ccdfh
ccdfh
cceee
```

图例：a=3\*4，b=2\*2，c=2\*4，d=1\*5，e=1\*3，f=1\*5，g–h=1\*4×2

## 题目 15

**有解**（0.664 ms）

物品：2\*3×1 1\*6×2 1\*5×5

```
aaagh
aaagh
befgh
befgh
befgh
befgh
bef..
ccccc
ddddd
```

图例：a=2\*3，b–f=1\*5×5，g–h=1\*6×2

## 题目 16

**有解**（0.631 ms）

物品：2\*5×1 2\*2×1 1\*6×2 1\*5×2 1\*4×2

```
aaaaa
aaaaa
bbfgh
bbfgh
cdfgh
cdfgh
cdfgh
cdfg.
ceeee
```

图例：a=2\*5，b=2\*2，c=1\*5，d–e=1\*4×2，f–g=1\*6×2，h=1\*5

## 题目 17

**有解**（0.655 ms）

物品：2\*3×1 1\*6×2 1\*5×5 1\*2×1

```
aaagi
aaagi
befgi
befgi
befgi
befgi
befhh
ccccc
ddddd
```

图例：a=2\*3，b–f=1\*5×5，g=1\*6，h=1\*2，i=1\*6

## 题目 18

**无解**（35.601 ms）

物品：2\*2×5 1\*5×1 1\*4×5

memo 的穷举搜索已确认该组合无解；该题即 HARDEST 中「当前状态 + 再加 1\*4」的失败条目。

## 题目 19

**有解**（0.942 ms）

物品：2\*4×1 2\*3×1 1\*6×1 1\*5×1 1\*4×5

```
aaegg
aaegg
aaegg
aaehi
bdfhi
bdfhi
bdfhi
bdfhi
cccci
```

图例：a=2\*4，b–f=1\*4×5，g=2\*3，h=1\*5，i=1\*6

## 题目 20

**无解**（6.252 ms）

物品：2\*2×4 2\*4×1 2\*3×1 1\*6×2

memo 的穷举搜索已确认该组合无解；该题即 HARDEST 中「当前状态 + 再加 1\*6」的失败条目。

## 题目 21

**无解**（6.453 ms）

物品：2\*2×3 2\*4×2 1\*5×1 1\*4×3

memo 的穷举搜索已确认该组合无解；该题即 HARDEST 中「当前状态 + 再加 1\*4」的失败条目。

## 题目 22

**无解**（106.883 ms）

物品：2\*2×3 1\*5×1 1\*4×7

memo 的穷举搜索已确认该组合无解；该题即 HARDEST 中「当前状态 + 再加 1\*4」的失败条目。

## 题目 23

**有解**（0.710 ms）

物品：2\*2×1 1\*5×3 1\*4×2 1\*3×6

```
aafff
aaggg
behik
behik
behik
behik
behjl
cccjl
dddjl
```

图例：a=2\*2，b=1\*5，c–d=1\*3×2，e=1\*5，f–g=1\*3×2，h=1\*5，i=1\*4，j=1\*3，k=1\*4，l=1\*3

## 题目 24

**有解**（1.172 ms）

物品：2\*3×2 1\*5×1 1\*4×7

```
aaffi
aaffi
aaffi
bbbbi
cdghj
cdghj
cdghj
cdghj
ceeee
```

图例：a=2\*3，b=1\*4，c=1\*5，d–e=1\*4×2，f=2\*3，g–j=1\*4×4
