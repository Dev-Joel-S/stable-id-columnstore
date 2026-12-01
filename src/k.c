#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
typedef uint64_t u64; typedef uint32_t u32; typedef __int128 i128;
#ifndef C
#define C 8
#endif
#ifndef N
#define N 20000000UL
#endif
#define S0 100000UL
#define D 500000UL
#define K 65536UL
#define W 65536UL
#define QN 2000000UL
#define G 0x9E3779B97F4A7C15ULL
#define HB 19
#define HS (1UL<<HB)
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static u64 x=88172645463325252ULL;
static inline u64 rnd(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
static int cmp(const void*a,const void*b){u64 p=*(u64*)a,q=*(u64*)b;return p<q?-1:p>q;}
static size_t uniq(u64*a,size_t n){qsort(a,n,8,cmp);size_t m=0;for(size_t i=0;i<n;i++)if(i==0||a[i]!=a[i-1])a[m++]=a[i];return m;}
typedef struct{u64 v;u32 id;}Pr;
static int cmpp(const void*a,const void*b){u64 p=((Pr*)a)->v,q=((Pr*)b)->v;return p<q?-1:p>q;}
typedef struct{u64*vals0;size_t s0;u32*p,*idsS,*idsH,*sid,*rank;u64*hk,*vb,*vals1;u32*hv,nid;long long*w;i128 Sm,Qs;long long cn;size_t s1;}Col;
static Col col[C];
int main(){
  for(int c=0;c<C;c++){Col*k=&col[c];
    k->vals0=malloc(S0*8);for(size_t i=0;i<S0;i++)k->vals0[i]=rnd()%1000000000000ULL;
    size_t s0=k->s0=uniq(k->vals0,S0);
    k->idsS=malloc((N+D)*4);k->idsH=malloc((N+D)*4);k->p=malloc(s0*4);
    k->hk=malloc(HS*8);k->hv=malloc(HS*4);k->vb=malloc((s0+D)*8);k->w=calloc(s0+D,8);
    for(size_t i=0;i<HS;i++)k->hk[i]=~0ULL;
    for(size_t i=0;i<s0;i++)k->p[i]=i;
    for(size_t i=s0-1;i>0;i--){size_t j=rnd()%(i+1);u32 t=k->p[i];k->p[i]=k->p[j];k->p[j]=t;}
    for(size_t r=0;r<s0;r++){u32 id=k->p[r];u64 v=k->vals0[r];size_t h=(v*G)>>(64-HB);while(k->hk[h]!=~0ULL)h=(h+1)&(HS-1);k->hk[h]=v;k->hv[h]=id;k->vb[id]=v;}
    k->nid=s0;
    for(size_t i=0;i<N;i++){u32 r=rnd()%s0;k->idsH[i]=r;u32 id=k->p[r];k->idsS[i]=id;k->w[id]++;}
    k->Sm=0;k->Qs=0;k->cn=0;for(size_t id=0;id<s0;id++){k->Sm+=(i128)k->w[id]*k->vb[id];k->Qs+=(i128)k->w[id]*k->vb[id]*k->vb[id];k->cn+=k->w[id];}}
  u64*in=malloc(D*C*8);
  for(size_t j=0;j<D;j++)for(int c=0;c<C;c++)in[j*C+c]=(rnd()%100==0)?rnd()%1000000000000ULL:col[c].vals0[rnd()%col[c].s0];
  /* ===== 1. SCHREIBEN: deine Variante ===== */
  u64*ring=malloc(K*C*8);double t0=now();
  for(size_t j=0;j<D;j++){size_t slot=((N+j)%K)*C;for(int c=0;c<C;c++){Col*k=&col[c];u64 v=in[j*C+c];size_t h=(v*G)>>(64-HB);
    while(k->hk[h]!=~0ULL&&k->hk[h]!=v)h=(h+1)&(HS-1);
    u32 id;if(k->hk[h]==v)id=k->hv[h];else{id=k->nid++;k->hk[h]=v;k->hv[h]=id;k->vb[id]=v;}
    k->idsS[N+j]=id;k->w[id]++;k->Sm+=v;k->Qs+=(i128)v*v;k->cn++;ring[slot+c]=v;}}
  double tS=now()-t0;
  /* ===== 1. SCHREIBEN: HANA-Modell ===== */
  u64*rd=malloc(D*C*8);t0=now();memcpy(rd,in,D*C*8);double tRow=now()-t0;
  u64*dv=malloc(D*8),*dd=malloc(D*8),*hk2=malloc((1UL<<20)*8);u32*hv2=malloc((1UL<<20)*4),*dids=malloc(D*4),*remap=malloc(S0*4),*dmap=malloc(D*4);Pr*pr=malloc(D*sizeof(Pr));
  double tD=0,tM=0;
  for(int c=0;c<C;c++){Col*k=&col[c];size_t s0=k->s0;k->vals1=malloc((s0+D)*8);
    for(size_t i=0;i<(1UL<<20);i++)hk2[i]=~0ULL;
    t0=now();for(size_t j=0;j<D;j++)dv[j]=rd[j*C+c];
    size_t nd=0;for(size_t j=0;j<D;j++){u64 v=dv[j];size_t h=(v*G)>>44;while(hk2[h]!=~0ULL&&hk2[h]!=v)h=(h+1)&((1UL<<20)-1);if(hk2[h]==~0ULL){hk2[h]=v;hv2[h]=nd;dd[nd++]=v;}dids[j]=hv2[h];}
    tD+=now()-t0;t0=now();
    for(size_t i=0;i<nd;i++){pr[i].v=dd[i];pr[i].id=i;}qsort(pr,nd,sizeof(Pr),cmpp);
    size_t a=0,b=0,o=0;u64*v1=k->vals1;
    while(a<s0||b<nd){
      if(b>=nd||(a<s0&&k->vals0[a]<pr[b].v)){remap[a]=o;v1[o++]=k->vals0[a++];}
      else if(a<s0&&k->vals0[a]==pr[b].v){remap[a]=o;dmap[pr[b].id]=o;v1[o++]=k->vals0[a];a++;b++;}
      else{dmap[pr[b].id]=o;v1[o++]=pr[b].v;b++;}}
    k->s1=o;
    for(size_t i=0;i<N;i++)k->idsH[i]=remap[k->idsH[i]];
    for(size_t j=0;j<D;j++)k->idsH[N+j]=dmap[dids[j]];
    tM+=now()-t0;}
  /* ===== 2. LESEN ganzer Zeilen ===== */
  u32*ia=malloc(QN*4),*ja=malloc(QN*4);for(size_t q=0;q<QN;q++){ia[q]=rnd()%N;ja[q]=(D-W)+rnd()%W;}
  double bHh=1e9,bSh=1e9,bHo=1e9,bSo=1e9;u64 sHh=0,sSh=0,sHo=0,sSo=0,d;
  for(int rep=0;rep<3;rep++){double t;
    t=now();sHh=0;for(size_t q=0;q<QN;q++){u64*r=rd+(size_t)ja[q]*C;for(int c=0;c<C;c++)sHh+=r[c];}t=now()-t;if(t<bHh)bHh=t;
    t=now();sSh=0;for(size_t q=0;q<QN;q++){u64*r=ring+((N+(size_t)ja[q])%K)*C;for(int c=0;c<C;c++)sSh+=r[c];}t=now()-t;if(t<bSh)bSh=t;
    t=now();sHo=0;for(size_t q=0;q<QN;q++){size_t i=ia[q];for(int c=0;c<C;c++)sHo+=col[c].vals1[col[c].idsH[i]];}t=now()-t;if(t<bHo)bHo=t;
    t=now();sSo=0;for(size_t q=0;q<QN;q++){size_t i=ia[q];for(int c=0;c<C;c++)sSo+=col[c].vb[col[c].idsS[i]];}t=now()-t;if(t<bSo)bSo=t;}
  /* ===== 3. AGGREGATE (alle Spalten) ===== */
  size_t T=N+D;int okA=1;double tScan=0,tHist=0,tReb=0,tO1=0,tON=0;
  Pr*np=malloc(D*sizeof(Pr));
  for(int c=0;c<C;c++){Col*k=&col[c];size_t s0=k->s0,s1=k->s1;
    double t=now();i128 S2=0,Q2=0;u64 mn=~0ULL,mx=0;
    for(size_t i=0;i<T;i++){u64 v=k->vals1[k->idsH[i]];S2+=v;Q2+=(i128)v*v;if(v<mn)mn=v;if(v>mx)mx=v;}
    tScan+=now()-t;t=now();
    long long*h=calloc(s1,8);for(size_t i=0;i<T;i++)h[k->idsH[i]]++;
    long long cum=0;u64 med=0;for(size_t r=0;r<s1;r++){cum+=h[r];if(cum*2>=(long long)T){med=k->vals1[r];break;}}
    tHist+=now()-t;free(h);
    t=now();size_t nn=k->nid-s0;for(size_t i=0;i<nn;i++){np[i].v=k->vb[s0+i];np[i].id=s0+i;}qsort(np,nn,sizeof(Pr),cmpp);
    k->sid=malloc(k->nid*4);k->rank=malloc(k->nid*4);size_t a=0,b=0,o=0;
    while(a<s0||b<nn){if(b>=nn||(a<s0&&k->vals0[a]<np[b].v))k->sid[o++]=k->p[a++];else k->sid[o++]=np[b++].id;}
    for(size_t q=0;q<o;q++)k->rank[k->sid[q]]=q;
    tReb+=now()-t;
    t=now();volatile double sink=0;i128 s=k->Sm;long long cn=k->cn;double avg=(double)s/cn;long double var=(long double)k->Qs/cn-(long double)avg*avg;sink+=(double)var;tO1+=now()-t;
    t=now();u64 mnZ=0,mxZ=0,medZ=0;
    for(size_t r=0;r<o;r++)if(k->w[k->sid[r]]>0){mnZ=k->vb[k->sid[r]];break;}
    for(size_t r=o;r-->0;)if(k->w[k->sid[r]]>0){mxZ=k->vb[k->sid[r]];break;}
    cum=0;for(size_t r=0;r<o;r++){cum+=k->w[k->sid[r]];if(cum*2>=cn){medZ=k->vb[k->sid[r]];break;}}
    tON+=now()-t;
    if(!(k->Sm==S2&&k->Qs==Q2&&cn==(long long)T&&mnZ==mn&&mxZ==mx&&medZ==med))okA=0;}
  /* ===== 4. BEREICHSZAEHLUNG 10% auf Spalte 0 ===== */
  Col*k=&col[0];size_t rlo=k->s1*0.4,rhi=k->s1*0.5;double bRH=1e9,bRS=1e9;u64 cH=0,cS=0;
  for(int rep=0;rep<3;rep++){double t;
    t=now();cH=0;for(size_t i=0;i<T;i++)cH+=(u32)(k->idsH[i]-rlo)<(u32)(rhi-rlo);t=now()-t;if(t<bRH)bRH=t;
    t=now();cS=0;for(size_t i=0;i<T;i++){u32 r=k->rank[k->idsS[i]];cS+=(u32)(r-rlo)<(u32)(rhi-rlo);}t=now()-t;if(t<bRS)bRS=t;}
  printf("%d Spalten, %lu Hauptzeilen, %lu neue Zeilen. Korrekt: Zeilen heiss %d, Zeilen alt %d, Aggregate %d, Bereich %d\n",C,N,D,sHh==sSh,sHo==sSo,okA,cH==cS);
  printf("\n%-34s %14s %14s %8s\n","","HANA-Modell","deine Variante","Faktor");
  double H1=(tRow+tD+tM)*1e3,S1=tS*1e3;
  printf("%-34s %11.0f ms %11.0f ms %7.1fx\n","1M... neue Zeilen schreiben",H1,S1,H1/S1);
  printf("%-34s %11.0f ns %11.0f ns %7.2fx\n","heisse Zeile lesen",bHh/QN*1e9,bSh/QN*1e9,bHh/bSh);
  printf("%-34s %11.0f ns %11.0f ns %7.2fx\n","alte Zeile lesen",bHo/QN*1e9,bSo/QN*1e9,bHo/bSo);
  double H3=(tScan+tHist)*1e3,S3=(tO1+tON)*1e3;
  printf("%-34s %11.1f ms %11.3f ms %7.0fx\n","SUM/VAR/MIN/MAX/MEDIAN (alle Sp.)",H3,S3,H3/S3);
  printf("%-34s %11s    %11.1f ms\n","  dazu Rangtabelle neu (lazy)","",tReb*1e3);
  printf("%-34s %11.1f ms %11.1f ms %7.2fx\n","Bereichszaehlung 10% (1 Spalte)",bRH*1e3,bRS*1e3,bRH/bRS);
  return 0;}
