#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
typedef uint64_t u64; typedef uint32_t u32;
#define C 16
#define N 4000000UL
#define S0 100000UL
#define D 400000UL
#define Q 2000000UL
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static u64 x=88172645463325252ULL;
static inline u64 rnd(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
static int cmp(const void*a,const void*b){u64 p=*(u64*)a,q=*(u64*)b;return p<q?-1:p>q;}
static size_t uniq(u64*a,size_t n){qsort(a,n,8,cmp);size_t m=0;for(size_t i=0;i<n;i++)if(i==0||a[i]!=a[i-1])a[m++]=a[i];return m;}
int main(){
  static u64*vals[C],*valById[C];static u32*idsH[C],*idsT[C],*p[C];size_t s0[C];
  for(int c=0;c<C;c++){
    vals[c]=malloc(S0*8);for(size_t i=0;i<S0;i++)vals[c][i]=rnd()%1000000000000ULL;
    s0[c]=uniq(vals[c],S0);size_t s=s0[c];
    p[c]=malloc(s*4);valById[c]=malloc(s*8);idsH[c]=malloc(N*4);idsT[c]=malloc((N+D)*4);
    for(size_t i=0;i<s;i++)p[c][i]=i;
    for(size_t i=s-1;i>0;i--){size_t j=rnd()%(i+1);u32 t=p[c][i];p[c][i]=p[c][j];p[c][j]=t;}
    for(size_t r=0;r<s;r++)valById[c][p[c][r]]=vals[c][r];
    for(size_t i=0;i<N;i++){u32 r=rnd()%s;idsH[c][i]=r;idsT[c][i]=p[c][r];}}
  u64*rowd=malloc(D*C*8);
  for(size_t j=0;j<D;j++)for(int c=0;c<C;c++){u32 r=rnd()%s0[c];rowd[j*C+c]=vals[c][r];idsT[c][N+j]=p[c][r];}
  static u64*raw[C];for(int c=0;c<C;c++){raw[c]=malloc(D*8);for(size_t j=0;j<D;j++)raw[c][j]=rowd[j*C+c];}
  u32*ia=malloc(Q*4),*ja=malloc(Q*4);for(size_t q=0;q<Q;q++){ia[q]=rnd()%N;ja[q]=(D-W)+rnd()%W;}
  double bA=1e9,bB=1e9,bC=1e9,bD=1e9,bR=1e9;u64 sA=0,sB=0,sC=0,sD=0,sR=0;
  for(int k=0;k<3;k++){double t,d;
    t=now();sA=0;for(size_t q=0;q<Q;q++){size_t i=ia[q];for(int c=0;c<C;c++)sA+=vals[c][idsH[c][i]];}d=now()-t;if(d<bA)bA=d;
    t=now();sB=0;for(size_t q=0;q<Q;q++){size_t i=ia[q];for(int c=0;c<C;c++)sB+=valById[c][idsT[c][i]];}d=now()-t;if(d<bB)bB=d;
    t=now();sC=0;for(size_t q=0;q<Q;q++){u64*r=rowd+(size_t)ja[q]*C;for(int c=0;c<C;c++)sC+=r[c];}d=now()-t;if(d<bC)bC=d;
    t=now();sR=0;for(size_t q=0;q<Q;q++){size_t j=ja[q];for(int c=0;c<C;c++)sR+=raw[c][j];}d=now()-t;if(d<bR)bR=d;
    t=now();sD=0;for(size_t q=0;q<Q;q++){size_t j=N+ja[q];for(int c=0;c<C;c++)sD+=valById[c][idsT[c][j]];}d=now()-t;if(d<bD)bD=d;}
  printf("Ganze Zeile lesen (16 Spalten), ns pro Zeile, zufaellig:\n");
  printf("Alte Zeilen:  HANA-Main %.0f ns, deine Variante %.0f ns (gleich: %d)\n",bA/Q*1e9,bB/Q*1e9,sA==sB);
  printf("Frische Zeilen: HANA-Zeilen-Delta %.0f ns, Rohwerte in Spaltenvektoren %.0f ns, Dictionary-IDs %.0f ns (gleich: %d)\n",bC/Q*1e9,bR/Q*1e9,bD/Q*1e9,(sC==sD)&&(sR==sD));
  return 0;}
