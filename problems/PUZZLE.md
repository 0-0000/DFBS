# 5\*9 背包填装题

背包 **9 行 × 5 列**（45 格），物品为下列规格之一（可旋转 90°）：
4\*4、2\*6、3\*3、2\*5、3\*4、2\*2、2\*4、2\*3、1\*6、1\*5、1\*4、1\*3、1\*2、1\*1。

## 规则

- 每道题的图是一个 **9 行 × 5 列** 的背包，`.` 表示空格，不同字母表示不同的物品（同字母连成的实心矩形就是一件物品）。
- 空行下方的符号块是 **待添加物品**，每种符号代表一件；符号不表示位置，只表示规格（图例见每题末尾）。
- 目标：把待添加物品全部放进背包。**允许移动、重新摆放图中任意物品**。
- 回答：给出完整的 9 行 × 5 列摆法；若不可能，请说明理由。

共 24 题。

---

## 题目 1

```
aaa.f
aaa.f
aaa.f
bcddf
bcddg
bceeg
bceeg
bc..g
bc...

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）

---

## 题目 2

```
aacdg
aacdg
aacdg
aacdh
bbcfh
bbcfh
bbefi
..e.i
..e.i

@@@  $$$
```

待添加：@=1\*3，$=1\*3（共 2 件）

---

## 题目 3

```
abcfg
abcfg
abcfg
abcfg
abc.h
a.eeh
ddeeh
dd..h
iii..

@@@  $$$
```

待添加：@=1\*3，$=1\*3（共 2 件）

---

## 题目 4

```
aaad.
aaad.
aaad.
bbcd.
bbcd.
bbcd.
eecff
eecff
..c..

@@  $$
@@  $$
```

待添加：@=2\*2，$=2\*2（共 2 件）

---

## 题目 5

```
aacc.
aacc.
aacc.
aadd.
bbdd.
bbdd.
bbee.
ffee.
ffee.

@@  $$
@@  $$
```

待添加：@=2\*2，$=2\*2（共 2 件）

---

## 题目 6

```
aabcf
aabcf
aabcf
aabcf
aabcg
ddbeg
dd.eg
...eg
...e.

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）

---

## 题目 7

```
abceg
abceg
abceg
abceg
abcfh
abdfh
..dfh
..dfh
..d..

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）

---

## 题目 8

```
aaceg
aaceg
aaceg
aaceh
bbcfh
bbdfh
bbdfi
..d.i
..d.i

@@@  $$$
```

待添加：@=1\*3，$=1\*3（共 2 件）

---

## 题目 9

```
aacde
aacde
aacde
bbcde
bbcde
bbcd.
ffgg.
ffgg.
.....

@@  $$
@@  $$
```

待添加：@=2\*2，$=2\*2（共 2 件）

---

## 题目 10

```
acdgj
acdgj
acdgj
a.ehk
a.ehk
bbehk
bbfil
..fil
..fil

@@@  $$$
```

待添加：@=1\*3，$=1\*3（共 2 件）

---

## 题目 11

```
aacd.
aacd.
aacd.
bbcd.
bbcd.
bbcd.
eeff.
eeff.
.....

@@  $$  %%
@@  $$  %%
```

待添加：@=2\*2，$=2\*2，%=2\*2（共 3 件）

---

## 题目 12

```
aacc.
aacc.
aacc.
aade.
bbde.
bbde.
bbde.
ffde.
ffde.

@@  $$
@@  $$
```

待添加：@=2\*2，$=2\*2（共 2 件）

---

## 题目 13

```
aabeg
aabeg
aabeg
aabeh
aabfh
ccdfh
ccdfi
..d.i
..d.i

@@@  $$$
```

待添加：@=1\*3，$=1\*3（共 2 件）

---

## 题目 14

```
aaadf
aaadf
aaadf
aaadf
bbcd.
bbcee
bbcee
bbc..
..c..

@@@@  $$$
```

待添加：@=1\*4，$=1\*3（共 2 件）

---

## 题目 15

```
aadef
aadef
aadef
bcdef
bcdef
bc...
bc...
bc...
bc...

@@@@@  $$$$$
```

待添加：@=1\*5，$=1\*5（共 2 件）

---

## 题目 16

```
aabcd
aabcd
aabcd
aabcd
aabcd
..bc.
eeeee
ff...
ff...

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）

---

## 题目 17

```
aadef
aadef
aadef
bcdef
bcdef
bcg..
bcg..
bc...
bc...

@@@@@  $$$$$
```

待添加：@=1\*5，$=1\*5（共 2 件）

---

## 题目 18

```
addgh
addgh
aeegh
aeegh
a.ffi
bbffi
bb..i
cc..i
cc...

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）

---

## 题目 19

```
aacdf
aacdf
aacdf
aacdf
bbcdg
bbceg
bb.eg
...eg
...e.

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）

---

## 题目 20

```
aacd.
aacd.
aacd.
aacd.
bbcd.
bbcd.
bbff.
eeff.
ee...

@@  $$
@@  $$
```

待添加：@=2\*2，$=2\*2（共 2 件）

---

## 题目 21

```
aacff
aacff
aac.g
aac.g
bbc.g
bbddg
bbdd.
bbee.
..ee.

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）

---

## 题目 22

```
addfh
addfh
a.efh
a.efh
a.egi
bbegi
bb.gi
cc.gi
cc...

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）

---

## 题目 23

```
abcfh
abcfh
abcfh
abcfi
abcgi
ddegi
ddegj
..e.j
..e.j

@@@  $$$
```

待添加：@=1\*3，$=1\*3（共 2 件）

---

## 题目 24

```
aaceg
aaceg
aaceg
bbceg
bbcfh
bbdfh
..dfh
..dfh
..d..

@@@@  $$$$
```

待添加：@=1\*4，$=1\*4（共 2 件）
