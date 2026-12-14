// 圍籬笆（Slitherlink）題庫產生器：產生唯一解題目並輸出 JSON 行
// 用法：gen N COUNT SEED DENSITY  → 每行 {"c":"..","s":"hex"}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAXN 14
#define MAXE (2*MAXN*(MAXN+1))
#define MAXV ((MAXN+1)*(MAXN+1))
static int N, HN, E, V;
static int edgeV[MAXE][2], vertE[MAXV][4], vertEn[MAXV], cellE[MAXN*MAXN][4];
static int clues[MAXN*MAXN];
static uint64_t rs;
static uint32_t rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (uint32_t)(rs>>11); }
static double rf(void){ return (rnd()&0xffffff)/16777216.0; }
static int ri(int a,int b){ return a+(int)(rf()*(b-a+1)); }

static int hId(int r,int c){ return r*N+c; }
static int vId(int r,int c){ return HN+r*(N+1)+c; }
static int pt(int r,int c){ return r*(N+1)+c; }
static void geo(void){
  HN=(N+1)*N; E=HN+N*(N+1); V=(N+1)*(N+1);
  memset(vertEn,0,sizeof vertEn);
  for(int r=0;r<=N;r++)for(int c=0;c<N;c++){ int e=hId(r,c); edgeV[e][0]=pt(r,c); edgeV[e][1]=pt(r,c+1); }
  for(int r=0;r<N;r++)for(int c=0;c<=N;c++){ int e=vId(r,c); edgeV[e][0]=pt(r,c); edgeV[e][1]=pt(r+1,c); }
  for(int e=0;e<E;e++) for(int k=0;k<2;k++){ int v=edgeV[e][k]; vertE[v][vertEn[v]++]=e; }
  for(int r=0;r<N;r++)for(int c=0;c<N;c++){ int i=r*N+c; cellE[i][0]=hId(r,c); cellE[i][1]=hId(r+1,c); cellE[i][2]=vId(r,c); cellE[i][3]=vId(r,c+1); }
}
// ---- 區域：連通、無洞、無對角接觸 ----
static int inR[MAXN*MAXN];
static int at(int r,int c){ return r>=0&&c>=0&&r<N&&c<N&&inR[r*N+c]; }
static int regionOK(void){
  for(int r=1;r<N;r++)for(int c=1;c<N;c++){ int a=at(r-1,c-1),b=at(r-1,c),d=at(r,c-1),e=at(r,c); if(a==e&&b==d&&a!=b) return 0; }
  static int seen[MAXN*MAXN], st[MAXN*MAXN]; int sp=0; memset(seen,0,sizeof(int)*N*N);
  for(int r=0;r<N;r++)for(int c=0;c<N;c++) if(!inR[r*N+c]&&(r==0||c==0||r==N-1||c==N-1)){ seen[r*N+c]=1; st[sp++]=r*N+c; }
  while(sp){ int x=st[--sp], r=x/N, c=x%N; int d[4][2]={{r-1,c},{r+1,c},{r,c-1},{r,c+1}};
    for(int k=0;k<4;k++){ int a=d[k][0],b=d[k][1]; if(a>=0&&b>=0&&a<N&&b<N&&!inR[a*N+b]&&!seen[a*N+b]){ seen[a*N+b]=1; st[sp++]=a*N+b; } } }
  for(int i=0;i<N*N;i++) if(!inR[i]&&!seen[i]) return 0;
  return 1;
}
static int makeRegion(void){
  for(int t=0;t<300;t++){
    memset(inR,0,sizeof(int)*N*N); inR[ri(0,N*N-1)]=1; int size=1;
    int target=(int)(N*N*(0.45+0.15*rf()));
    for(int g=0;size<target&&g<20000;g++){
      int cells[MAXN*MAXN], cn=0; for(int i=0;i<N*N;i++) if(inR[i]) cells[cn++]=i;
      int a=cells[rnd()%cn], r=a/N, c=a%N; int nb[4], nn=0; int d[4][2]={{r-1,c},{r+1,c},{r,c-1},{r,c+1}};
      for(int k=0;k<4;k++){ int x=d[k][0],y=d[k][1]; if(x>=0&&y>=0&&x<N&&y<N&&!inR[x*N+y]) nb[nn++]=x*N+y; }
      if(!nn) continue; int p=nb[rnd()%nn]; inR[p]=1; if(regionOK()) size++; else inR[p]=0;
    }
    if(size>=target*0.85&&regionOK()) return 1;
  }
  return 0;
}
// ---- 解題器：-1 未定、0 不畫、1 畫 ----
static long nodes, LIMIT; static int count;
static int par[MAXV];
static int fnd(int x){ while(par[x]!=x){ par[x]=par[par[x]]; x=par[x]; } return x; }
// 0 open, 1 closed(only loop), 2 bad
static int loopState(const signed char*st){
  int deg[MAXV]; memset(deg,0,sizeof(int)*V); int any=0;
  for(int v=0;v<V;v++) par[v]=v;
  for(int e=0;e<E;e++) if(st[e]==1){ any=1; int a=edgeV[e][0],b=edgeV[e][1]; deg[a]++; deg[b]++; par[fnd(a)]=fnd(b); }
  if(!any) return 0;
  // 每個連通塊是否有端點
  static int open_[MAXV], used[MAXV]; memset(open_,0,sizeof(int)*V); memset(used,0,sizeof(int)*V);
  int comps=0, closed=0;
  for(int v=0;v<V;v++) if(deg[v]>0){ int r=fnd(v); if(!used[r]){ used[r]=1; comps++; } if(deg[v]==1) open_[r]=1; }
  for(int v=0;v<V;v++) if(used[v]&&!open_[v]) closed++;
  if(closed==0) return 0;
  if(comps>1) return 2;
  return 1;
}
static int cellOK(const signed char*st){ for(int i=0;i<N*N;i++){ int k=clues[i]; if(k<0) continue; int on=0; for(int j=0;j<4;j++) if(st[cellE[i][j]]==1) on++; if(on!=k) return 0; } return 1; }
static int prop(signed char*st){
  int ch=1;
  while(ch){ ch=0;
    for(int i=0;i<N*N;i++){ int k=clues[i]; if(k<0) continue; int on=0,un=0; for(int j=0;j<4;j++){ int s=st[cellE[i][j]]; if(s==1) on++; else if(s==-1) un++; }
      if(on>k||on+un<k) return 0;
      if(un){ if(on==k){ for(int j=0;j<4;j++) if(st[cellE[i][j]]==-1){ st[cellE[i][j]]=0; ch=1; } } else if(on+un==k){ for(int j=0;j<4;j++) if(st[cellE[i][j]]==-1){ st[cellE[i][j]]=1; ch=1; } } } }
    for(int v=0;v<V;v++){ int on=0,un=0,ue=-1; for(int j=0;j<vertEn[v];j++){ int e=vertE[v][j]; if(st[e]==1) on++; else if(st[e]==-1){ un++; ue=e; } }
      if(on>2||(on==1&&un==0)) return 0;
      if(un){ if(on==2){ for(int j=0;j<vertEn[v];j++) if(st[vertE[v][j]]==-1){ st[vertE[v][j]]=0; ch=1; } } else if(on==1&&un==1){ st[ue]=1; ch=1; } else if(on==0&&un==1){ st[ue]=0; ch=1; } } }
    if(!ch){ int L=loopState(st); if(L==2) return 0;
      if(L==1){ for(int e=0;e<E;e++) if(st[e]==-1){ st[e]=0; ch=1; } if(!ch) return cellOK(st); } }
  }
  return 1;
}
static signed char solSt[MAXE];
static void rec(signed char*st){
  if(count>=2||nodes>LIMIT) return;
  nodes++;
  if(!prop(st)) return;
  int deg[MAXV]; memset(deg,0,sizeof(int)*V); for(int e=0;e<E;e++) if(st[e]==1){ deg[edgeV[e][0]]++; deg[edgeV[e][1]]++; }
  int pick=-1; for(int e=0;e<E;e++) if(st[e]==-1){ if(deg[edgeV[e][0]]==1||deg[edgeV[e][1]]==1){ pick=e; break; } if(pick<0) pick=e; }
  if(pick<0){ if(loopState(st)==1&&cellOK(st)){ count++; memcpy(solSt,st,E); } return; }
  signed char a[MAXE]; memcpy(a,st,E); a[pick]=1; rec(a);
  memcpy(a,st,E); a[pick]=0; rec(a);
}
static int solve(long limit){ signed char st[MAXE]; memset(st,-1,E); nodes=0; count=0; LIMIT=limit; rec(st); return nodes>limit?2:count; }


// 邏輯解：只用規則推理＋單步試探（假設某邊畫/不畫，推到矛盾就反過來），不需要亂猜
static int LA; // 用了幾次試探
static int logicSolve(signed char*st,int allowLA){
  memset(st,-1,E); LA=0;
  for(;;){
    if(!prop(st)) return -1;
    int un=0; for(int e=0;e<E;e++) if(st[e]==-1) un++;
    if(!un) return (loopState(st)==1&&cellOK(st))?1:-1;
    if(!allowLA) return 0;
    int prog=0;
    for(int e=0;e<E&&!prog;e++) if(st[e]==-1){
      signed char t[MAXE];
      memcpy(t,st,E); t[e]=1; if(!prop(t)){ st[e]=0; prog=1; LA++; break; }
      memcpy(t,st,E); t[e]=0; if(!prop(t)){ st[e]=1; prog=1; LA++; break; }
    }
    if(!prog) return 0;
  }
}

static double SNAKE=4.0, BORDERW=0.3, MINLOOP=0.6, MAXBORDER=0.2;
static int makeRegion2(void){
  for(int t=0;t<300;t++){
    memset(inR,0,sizeof(int)*N*N); { int r=ri(1,N-2), c=ri(1,N-2); inR[r*N+c]=1; } int size=1;
    int target=(int)(N*N*(0.35+0.2*rf()));
    for(int g=0;size<target&&g<40000;g++){
      // 外圍候選格，偏好「只接一格」的（長出細長枝條，彎折多），少碰外框
      int cand[MAXN*MAXN]; double w[MAXN*MAXN], tot=0; int cn=0;
      for(int i=0;i<N*N;i++) if(!inR[i]){ int r=i/N,c=i%N, k=at(r-1,c)+at(r+1,c)+at(r,c-1)+at(r,c+1); if(!k) continue;
        double ww=(k==1?SNAKE:1.0)*((r==0||c==0||r==N-1||c==N-1)?BORDERW:1.0); cand[cn]=i; w[cn]=ww; tot+=ww; cn++; }
      if(!cn) break;
      double x=rf()*tot; int p=cand[cn-1]; for(int j=0;j<cn;j++){ x-=w[j]; if(x<=0){ p=cand[j]; break; } }
      inR[p]=1; if(regionOK()) size++; else inR[p]=0;
    }
    if(size<target*0.85||!regionOK()) continue;
    // 量圍籬長度與貼外框的比例
    int L=0,Bd=0;
    for(int r=0;r<=N;r++)for(int c=0;c<N;c++) if(at(r-1,c)!=at(r,c)){ L++; if(r==0||r==N) Bd++; }
    for(int r=0;r<N;r++)for(int c=0;c<=N;c++) if(at(r,c-1)!=at(r,c)){ L++; if(c==0||c==N) Bd++; }
    if(L<MINLOOP*N*N||Bd>MAXBORDER*L) continue;
    return 1;
  }
  return 0;
}
int main(int argc,char**argv){
  N=atoi(argv[1]); int CNT=atoi(argv[2]); rs=(uint64_t)atoll(argv[3])*2654435761ULL+88172645463325252ULL; double dens=atof(argv[4]);
  long LIM=argc>5?atol(argv[5]):200000;
  if(argc>9){ SNAKE=atof(argv[6]); BORDERW=atof(argv[7]); MINLOOP=atof(argv[8]); MAXBORDER=atof(argv[9]); }
  geo();
  int made=0;
  while(made<CNT){
    if(getenv("OLD")?!makeRegion():!makeRegion2()) continue;
    signed char on[MAXE]; memset(on,0,E);
    for(int r=0;r<=N;r++)for(int c=0;c<N;c++) if(at(r-1,c)!=at(r,c)) on[hId(r,c)]=1;
    for(int r=0;r<N;r++)for(int c=0;c<=N;c++) if(at(r,c-1)!=at(r,c)) on[vId(r,c)]=1;
    for(int i=0;i<N*N;i++){ int s=0; for(int j=0;j<4;j++) s+=on[cellE[i][j]]; clues[i]=s; }
    signed char tmp[MAXE];
    if(logicSolve(tmp,1)!=1) continue;
    int order[MAXN*MAXN]; for(int i=0;i<N*N;i++) order[i]=i;
    for(int i=N*N-1;i>0;i--){ int j=rnd()%(i+1); int t=order[i]; order[i]=order[j]; order[j]=t; }
    // 先試著拿掉 0，留下的數字才不會大多是 0（題目較有變化）
    { int k2=0, tmpo[MAXN*MAXN]; for(int t=0;t<N*N;t++) if(clues[order[t]]==0) tmpo[k2++]=order[t]; for(int t=0;t<N*N;t++) if(clues[order[t]]!=0) tmpo[k2++]=order[t]; memcpy(order,tmpo,sizeof(int)*N*N); }
    int kept=N*N, minKeep=(int)(N*N*dens+0.5);
    for(int t=0;t<N*N&&kept>minKeep;t++){ int cell=order[t], sv=clues[cell]; clues[cell]=-1; if(logicSolve(tmp,1)!=1) clues[cell]=sv; else kept--; }
    logicSolve(tmp,1); long need=LA; // 需要幾次試探推理
    for(int e=0;e<E;e++) if(tmp[e]!=on[e]){ fprintf(stderr,"MISMATCH\n"); exit(1); }
    printf("{\"c\":\""); for(int i=0;i<N*N;i++) putchar(clues[i]<0?'.':'0'+clues[i]);
    printf("\",\"s\":\"");
    for(int e=0;e<E;e+=4){ int v=0; for(int k=0;k<4;k++) if(e+k<E&&on[e+k]) v|=1<<k; putchar("0123456789abcdef"[v]); }
    printf("\",\"k\":%d,\"d\":%ld}\n",kept,need); fflush(stdout);
    made++;
  }
  return 0;
}
