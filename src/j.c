#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
typedef uint64_t u64; typedef uint32_t u32; typedef __int128 i128;
#define N 40000000UL
#define S0 100000UL
#define INS 1000000UL
#define DEL 100000UL
#define UPD 100000UL
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static u64 x=88172645463325252ULL;
static inline u64 rnd(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
static int cmp(const void*a,const void*b){u64 p=*(u64*)a,q=*(u64*)b;return p<q?-1:p>q;}
static size_t uniq(u64*a,size_t n){qsort(a,n,8,cmp);size_t m=0;for(size_t i=0;i<n;i++)if(i==0||a[i]!=a[i-1])a[m++]=a[i];return m;}
int main(){
  u64*vals=malloc(S0*8);for(size_t i=0;i<S0;i++)vals[i]=rnd()%1000000000000ULL;
  size_t s0=uniq(vals,S0);
  u32*p=malloc(s0*4);for(size_t i=0;i<s0;i++)p[i]=i;
  for(size_t i=s0-1;i>0;i--){size_t j=rnd()%(i+1);u32 t=p[i];p[i]=p[j];p[j]=t;}
  u64*vb=malloc(s0*8);for(size_t r=0;r<s0;r++)vb[p[r]]=vals[r];
  u32*sid=p; /* sid[rank] = stabile ID */
  u32*ids=malloc((N+INS)*4);unsigned char*valid=malloc(N+INS);long long*w=calloc(s0,8);
  for(size_t i=0;i<N;i++){u32 id=p[rnd()%s0];ids[i]=id;valid[i]=1;w[id]++;}
  i128 S=0,Q=0;long long cn=0;
  for(size_t id=0;id<s0;id++){S+=(i128)w[id]*vb[id];Q+=(i128)w[id]*vb[id]*vb[id];cn+=w[id];}
  size_t total=N;size_t ops=0;
  double t=now();
  for(size_t j=0;j<INS;j++){u32 id=p[rnd()%s0];ids[total]=id;valid[total]=1;total++;w[id]++;S+=vb[id];Q+=(i128)vb[id]*vb[id];cn++;ops++;}
  for(size_t j=0;j<DEL;j++){size_t row=rnd()%N;if(!valid[row])continue;u32 id=ids[row];valid[row]=0;w[id]--;S-=vb[id];Q-=(i128)vb[id]*vb[id];cn--;ops++;}
  for(size_t j=0;j<UPD;j++){size_t row=rnd()%N;if(!valid[row])continue;u32 o=ids[row],nw=p[rnd()%s0];ids[row]=nw;w[o]--;S-=vb[o];Q-=(i128)vb[o]*vb[o];w[nw]++;S+=vb[nw];Q+=(i128)vb[nw]*vb[nw];ops+=2;}
  double tA=now()-t;
  printf("Aenderungen (Insert, Delete, Update) mit mitgefuehrten Aggregaten: %zu Operationen, %.1f ns pro Operation\n",ops,tA/ops*1e9);
  volatile double sink=0;
  t=now();for(long k=0;k<1000000;k++){i128 s=S+k;double avg=(double)s/cn;long double var=(long double)Q/cn-(long double)avg*avg;sink+=(double)var;}
  double tO1=(now()-t)/1000000;
  u64 mnZ=0,mxZ=0,medZ=0;
  t=now();for(int k=0;k<50;k++){
    for(size_t r=0;r<s0;r++)if(w[sid[r]]>0){mnZ=vb[sid[r]];break;}
    for(size_t r=s0;r-->0;)if(w[sid[r]]>0){mxZ=vb[sid[r]];break;}
    long long cum=0;for(size_t r=0;r<s0;r++){cum+=w[sid[r]];if(cum*2>=cn){medZ=vb[sid[r]];break;}}}
  double tON=(now()-t)/50;
  t=now();i128 S2=0,Q2=0;long long n2=0;u64 mn=~0ULL,mx=0;
  for(size_t i=0;i<total;i++)if(valid[i]){u64 v=vb[ids[i]];S2+=v;Q2+=(i128)v*v;n2++;if(v<mn)mn=v;if(v>mx)mx=v;}
  double tScan=now()-t;
  t=now();long long*h=calloc(s0,8);for(size_t i=0;i<total;i++)if(valid[i])h[ids[i]]++;
  long long cum=0;u64 med=0;for(size_t r=0;r<s0;r++){cum+=h[sid[r]];if(cum*2>=n2){med=vb[sid[r]];break;}}
  double tHist=now()-t;
  int okw=1;for(size_t id=0;id<s0;id++)if(h[id]!=w[id])okw=0;
  printf("Korrekt: SUM %d, SUMSQ %d, COUNT %d, MIN %d, MAX %d, MEDIAN %d, Gewichte %d\n",S==S2,Q==Q2,cn==n2,mnZ==mn,mxZ==mx,medZ==med,okw);
  printf("                         Scan (HANA-Stil)   Mitgefuehrt (Z-Menge)\n");
  printf("SUM, AVG, VARIANZ        %8.1f ms          %.4f ms (%.0f ns)\n",tScan*1e3,tO1*1e3,tO1*1e9);
  printf("MIN, MAX, MEDIAN         %8.1f ms          %.3f ms\n",(tScan+tHist)*1e3,tON*1e3);
  return 0;}
