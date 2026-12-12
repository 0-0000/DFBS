// verify.cpp — 独立验证 DFBS_BPSolver::query 对 26 种背包的判定
// 编译: g++ -O2 -std=c++17 -o verify.exe verify.cpp   运行: 需 DFBS.dat
// 分格图唯一来源：DFBS.hpp 各 solveN 上方的演示注释（下列表按包装入顺序抄录）
// verify.cpp — DFBS 求解器独立验证程序
// 对 26 种背包枚举全部极大输入（前 13 类计数，unit 补满容量），
// 调 DFBS_BPSolver::query：有解时检查返回摆法合法；无解时用独立精确覆盖暴力复核。
// 编译: g++ -O2 -std=c++17 -o verify.exe verify.cpp
// 运行: ./verify.exe [lo] [hi]   （需 DFBS.dat 同目录）；全量 ./verify.exe 1 26
#include "DFBS.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace std;
using namespace DFBS_BPSolver;

// 每包最多 9 行 6 列（含结尾 0）；行数/列数取 DFBP_SIZE
static const char BAG[27][9][6] = {
    {},
    {"11","11","11"},
    {"11","11","11","11"},
    {"11","11","11","11","11"},
    {"11111","11111"},
    {"1111","1111","1111"},
    {"111","111","111","111"},
    {"11111","11111","11111"},
    {"111","111","111","111","111"},
    {"111","111","111","111","111"},
    {"1122","3333","3333","3333"},
    {"111","111","111","111","111","111"},
    {"1122","1122","3333","3333","3333"},
    {"11111","11111","11111","11111"},
    {"111","111","111","111","111","111","111"},
    {"3333","3333","3333","3333","1122","1122"},
    {"3333","3333","3333","3333","3333","1122"},
    {"1111","1111","1111","1111","1111","1111"},
    {"11111","11111","11111","11111","11111"},
    {"3344","3344","3344","1122","1122","3344","3344"},
    {"5555","5555","5555","5555","5555","1122","3344"},
    {"1332","1332","1332","4444","4444","4444","4444"},
    {"1111","1111","1111","1111","1111","1111","1111"},
    {"11111","11111","11111","11111","11111","11111"},
    {"11111","11111","11111","11111","11111","11111","11111"},
    {"13332","13332","44444","44444","44444","44444","44444","44444"},
    {"11111","11111","11111","11111","11111","11111","11111","11111","11111"},
};

static int R, C, g_bt;
static int g_input[15];
static long long g_nodes, n_sol, n_nosol, n_bad, g_cap_hit, n_unconfirmed;

// 合法解检查：只有 type!=0 的格子是锚点；被覆盖格只带 used，不比较旋转
static bool checkMode(int bt,int tr,int flip){
    int rows = tr? DFBP_SIZE[bt][1] : DFBP_SIZE[bt][0];
    int cols = tr? DFBP_SIZE[bt][0] : DFBP_SIZE[bt][1];
    int cnt[15]={0}; static int mark[9][6]; memset(mark,0,sizeof(mark));
    for(int r=0;r<rows;r++) for(int c=0;c<cols;c++){
        Placement p = tr? bp_placement[c][r] : bp_placement[r][c];
        int t2 = p & 0x0F; if(!t2) continue;
        int rot = ((p & 0x10)?1:0) ^ flip;
        int a=ITEMTYPE_SIZE[t2][0], b=ITEMTYPE_SIZE[t2][1];
        int h = rot? b:a, w = rot? a:b;
        if(r+h>rows||c+w>cols) return false;
        for(int rr=r;rr<r+h;rr++) for(int cc=c;cc<c+w;cc++){
            char reg = tr? BAG[bt][cc][rr] : BAG[bt][rr][cc];
            char reg0 = tr? BAG[bt][c][r] : BAG[bt][r][c];
            if(reg!=reg0) return false;
            if(mark[rr][cc]) return false;
            mark[rr][cc]=1;
            if(rr==r&&cc==c) continue;
            Placement q = tr? bp_placement[cc][rr] : bp_placement[rr][cc];
            if(q & 0x0F) return false;
        }
        cnt[t2]++;
    }
    for(int t2=1;t2<=13;t2++) if(cnt[t2]!=g_input[t2]) return false;
    return true;
}
static bool checkSol(int bt){
    for(int tr=0;tr<2;tr++) for(int fl=0;fl<2;fl++)
        if(checkMode(bt,tr,fl)) return true;
    printf("BAD SOL bag %d item=[",bt);
    for(int t=1;t<=14;t++) printf("%d%s",item[t],t<14?",":"");
    printf("] anchors:");
    for(int r=0;r<9;r++) for(int c=0;c<5;c++){
        int ty=bp_placement[r][c]&0x0F;
        if(ty) printf(" (%d,%d,t%d,r%d)",r,c,ty,(bp_placement[r][c]>>4)&1);
    }
    printf("\n");
    return false;
}
static bool dfsBrute(uint64_t mask, int rem){
    if(rem==0) return true;
    if(++g_nodes > 50000000LL){ ++g_cap_hit; return false; }
    uint64_t full = (R*C==64)? ~0ULL : ((1ULL<<(R*C))-1);
    int idx = __builtin_ctzll((~mask)&full);
    int r = idx/C, c = idx%C;
    char g0 = BAG[g_bt][r][c];
    for(int t=1;t<=14;t++){
        if(!item[t]) continue;
        for(int rot=0;rot<2;rot++){
            int a=ITEMTYPE_SIZE[t][0], b=ITEMTYPE_SIZE[t][1];
            if(rot && a==b) break;
            int h = rot? b : a, w = rot? a : b;
            if(r+h>R || c+w>C) continue;
            uint64_t m=0; bool ok=true;
            for(int rr=r;rr<r+h&&ok;rr++) for(int cc=c;cc<c+w;cc++){
                int bit=rr*C+cc;
                if((mask>>bit)&1){ok=false;break;}
                if(BAG[g_bt][rr][cc]!=g0){ok=false;break;}
                m |= 1ULL<<bit;
            }
            if(!ok) continue;
            item[t]--;
            bool got = dfsBrute(mask|m, rem - a*b);
            item[t]++;
            if(got) return true;
        }
    }
    return false;
}

static void enumerate(int t, int areaUsed){
    if(t==14){
        item[14] = R*C - areaUsed;               // unit 补满：极大输入
        memcpy(g_input, item, sizeof(item));
        memset(&bp_placement, 0, sizeof(bp_placement));
        bool okq = query(g_bt);
        memcpy(item, g_input, sizeof(item));
        if(okq){
            if(!checkSol(g_bt)){ printf("BAD SOL bag %d\n", g_bt); n_bad++; exit(2); }
            n_sol++;
        } else {
            memset(item, 0, sizeof(item)); memcpy(item, g_input, sizeof(item));
            g_nodes = 0;
            long long cap0 = g_cap_hit;
            bool b = dfsBrute(0, R*C);
            if(b){ printf("MISS bag %d\n", g_bt); n_bad++; exit(3); }
            if(g_cap_hit > cap0) n_unconfirmed++; else n_nosol++;
        }
        return;
    }
    int area = ITEMTYPE_SIZE[t][0]*ITEMTYPE_SIZE[t][1];
    int lim = (R*C - areaUsed)/area;
    for(int k=0;k<=lim;k++){
        item[t]=k;
        enumerate(t+1, areaUsed + k*area);
    }
    item[t]=0;
}

int main(int argc, char** argv){
    const char* err = DFBS_Query::init();
    if(err){ printf("init failed: %s\n", err); return 1; }
    int lo = argc>1? atoi(argv[1]) : 1;
    int hi = argc>2? atoi(argv[2]) : 26;
    for(int bt=lo; bt<=hi; bt++){
        g_bt = bt; R = DFBP_SIZE[bt][0]; C = DFBP_SIZE[bt][1];
        memset(item, 0, sizeof(item));
        long long s0=n_sol, z0=n_nosol;
        enumerate(1, 0);
        printf("bag %2d: sol=%lld nosol=%lld bad=%lld\n", bt, n_sol-s0, n_nosol-z0, n_bad);
        fflush(stdout);
    }
    printf("DONE sol=%lld nosol=%lld bad=%lld cap_hit=%lld unconfirmed=%lld\n",
           n_sol, n_nosol, n_bad, g_cap_hit, n_unconfirmed);
    return n_bad?1:0;
}
