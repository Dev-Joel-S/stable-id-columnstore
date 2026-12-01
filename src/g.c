#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
typedef uint64_t u64; typedef uint32_t u32;
#ifndef C
#define C 16
#endif
#ifndef N
#define N 4000000UL
#endif
#define S0 100000UL
#define D 400000UL
#define G 0x9E3779B97F4A7C15ULL
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static u64 x=88172645463325252ULL;
static inline u64 rnd(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
static int cmp(const void*a,const void*b){u64 p=*(u64*)a,q=*(u64*)b;return p<q?-1:p>q;}
static size_t uniq(u64*a,size_t n){qsort(a,n,8,cmp);size_t m=0;for(size_t i=0;i<n;i++)if(i==0||a[i]!=a[i-1])a[m++]=a[i];return m;}
typedef struct{u64 v;u32 id;}Pr;
static int cmpp(const void*a,const void*b){u64 p=((Pr*)a)->v,q=((Pr*)b)->v;return p<q?-1:p>q;}
typedef struct{u64*vals0;size_t s0;u32*p,*idsH,*idsT,*cnt,nid;u64*hk;u32*hv;u64*valById;}Col;
#define HB 19
#define HS (1UL<<HB)
int main(){
  static Col col[C];
  for(int c=0;c<C;c++){Col*k=&col[c];
    k->vals0=malloc(S0*8);for(size_t i=0;i<S0;i++)k->vals0[i]=rnd()%1000000000000ULL;
    size_t s0=k->s0=uniq(k->vals0,S0);
    k->idsH=malloc((N+D)*4);k->idsT=malloc((N+D)*4);k->p=malloc(s0*4);k->cnt=calloc(s0+D,4);
    k->hk=malloc(HS*8);k->hv=malloc(HS*4);k->valById=malloc((s0+D)*8);
    for(size_t i=0;i<HS;i++)k->hk[i]=~0ULL;
    for(size_t i=0;i<s0;i++)k->p[i]=i;
    for(size_t i=s0-1;i>0;i--){size_t j=rnd()%(i+1);u32 t=k->p[i];k->p[i]=k->p[j];k->p[j]=t;}
    for(size_t r=0;r<s0;r++){u32 id=k->p[r];u64 v=k->vals0[r];size_t h=(v*G)>>(64-HB);while(k->hk[h]!=~0ULL)h=(h+1)&(HS-1);k->hk[h]=v;k->hv[h]=id;k->valById[id]=v;}
    k->nid=s0;
    for(size_t i=0;i<N;i++){u32 r=rnd()%s0;k->idsH[i]=r;k->idsT[i]=k->p[r];k->cnt[k->p[r]]++;}}
  u64*in=malloc(D*C*8);
  for(size_t j=0;j<D;j++)for(int c=0;c<C;c++)in[j*C+c]=(rnd()%100==0)?rnd()%1000000000000ULL:col[c].vals0[rnd()%col[c].s0];
  /* deine Variante: Zeile fuer Zeile direkt schreiben */
  double t0=now();
  for(size_t j=0;j<D;j++)for(int c=0;c<C;c++){Col*k=&col[c];u64 v=in[j*C+c];size_t h=(v*G)>>(64-HB);
    while(k->hk[h]!=~0ULL&&k->hk[h]!=v)h=(h+1)&(HS-1);
    u32 id;if(k->hk[h]==v)id=k->hv[h];else{id=k->nid++;k->hk[h]=v;k->hv[h]=id;k->valById[id]=v;}
    k->idsT[N+j]=id;k->cnt[id]++;}
  double tW=now()-t0;
  /* HANA fair: Zeilen-Delta, Delta-Dictionary (Hash), Merge mit sortiertem Delta-Dictionary */
  u64*rd=malloc(D*C*8);t0=now();memcpy(rd,in,D*C*8);double tRow=now()-t0;
  u64*dv=malloc(D*8),*dd=malloc(D*8),*vals1=malloc((S0+D)*8),*hk=malloc((1UL<<20)*8);u32*hv=malloc((1UL<<20)*4),*dids=malloc(D*4),*remap=malloc(S0*4),*dmap=malloc(D*4);
  Pr*pr=malloc(D*sizeof(Pr));u32*sid=malloc((S0+D)*4),*rank=malloc((S0+D)*4);Pr*np=malloc(D*sizeof(Pr));
  double tD=0,tM=0,tL=0;int bad=0;
  for(int c=0;c<C;c++){Col*k=&col[c];size_t s0=k->s0;
    for(size_t i=0;i<(1UL<<20);i++)hk[i]=~0ULL;
    t0=now();for(size_t j=0;j<D;j++)dv[j]=rd[j*C+c];
    size_t nd=0;for(size_t j=0;j<D;j++){u64 v=dv[j];size_t h=(v*G)>>44;while(hk[h]!=~0ULL&&hk[h]!=v)h=(h+1)&((1UL<<20)-1);if(hk[h]==~0ULL){hk[h]=v;hv[h]=nd;dd[nd++]=v;}dids[j]=hv[h];}
    tD+=now()-t0;
    t0=now();
    for(size_t i=0;i<nd;i++){pr[i].v=dd[i];pr[i].id=i;}qsort(pr,nd,sizeof(Pr),cmpp);
    size_t a=0,b=0,o=0;
    while(a<s0||b<nd){
      if(b>=nd||(a<s0&&k->vals0[a]<pr[b].v)){remap[a]=o;vals1[o++]=k->vals0[a++];}
      else if(a<s0&&k->vals0[a]==pr[b].v){remap[a]=o;dmap[pr[b].id]=o;vals1[o++]=k->vals0[a];a++;b++;}
      else{dmap[pr[b].id]=o;vals1[o++]=pr[b].v;b++;}}
    for(size_t i=0;i<N;i++)k->idsH[i]=remap[k->idsH[i]];
    for(size_t j=0;j<D;j++)k->idsH[N+j]=dmap[dids[j]];
    tM+=now()-t0;
    /* deine Variante: Rangtabelle lazy neu bauen (erst bei der naechsten Bereichsabfrage noetig) */
    t0=now();size_t nn=k->nid-s0;for(size_t i=0;i<nn;i++){np[i].v=k->valById[s0+i];np[i].id=s0+i;}qsort(np,nn,sizeof(Pr),cmpp);
    a=b=o=0;while(a<s0||b<nn){if(b>=nn||(a<s0&&k->vals0[a]<np[b].v)){sid[o++]=k->p[a++];}else{sid[o++]=np[b++].id;}}
    for(size_t q=0;q<o;q++)rank[sid[q]]=q;
    tL+=now()-t0;
    /* Korrektheit: Summe ueber alle Zeilen auf beiden Wegen */
    u64 sH=0,sT=0;for(size_t i=0;i<N+D;i++)sH+=vals1[k->idsH[i]];for(size_t id=0;id<k->nid;id++)sT+=(u64)k->cnt[id]*k->valById[id];
    if(sH!=sT)bad++;}
  double hana=tRow+tD+tM;
  printf("%d Spalten, %lu Hauptzeilen, %lu neue Zeilen, Korrektheitsfehler: %d\n",C,N,D,bad);
  printf("HANA: Zeilen-Delta %.0f + Delta-Dictionary %.0f + Merge %.0f = %.0f ms\n",tRow*1e3,tD*1e3,tM*1e3,hana*1e3);
  printf("Deine Variante: Schreiben %.0f ms (%.1fx schneller), Rangtabelle lazy bei Bereichsabfrage %.0f ms\n",tW*1e3,hana/tW,tL*1e3);
  return 0;}
