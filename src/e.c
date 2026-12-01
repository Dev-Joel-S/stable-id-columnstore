#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
typedef uint64_t u64; typedef uint32_t u32;
#define N 40000000UL
#define S0 100000UL
#define D 1000000UL
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static u64 x=88172645463325252ULL;
static inline u64 rnd(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
static int cmp(const void*a,const void*b){u64 p=*(u64*)a,q=*(u64*)b;return p<q?-1:p>q;}
static size_t uniq(u64*a,size_t n){qsort(a,n,8,cmp);size_t m=0;for(size_t i=0;i<n;i++)if(i==0||a[i]!=a[i-1])a[m++]=a[i];return m;}
static size_t bs(u64*a,size_t n,u64 v){size_t lo=0,hi=n;while(lo<hi){size_t m=(lo+hi)/2;if(a[m]<v)lo=m+1;else hi=m;}return lo;}
int main(){
  u64*vals0=malloc(S0*8);for(size_t i=0;i<S0;i++)vals0[i]=rnd()%1000000000000ULL;
  size_t s0=uniq(vals0,S0);
  u32*idsH=malloc((N+D)*4),*idsT=malloc((N+D)*4),*p=malloc(s0*4),*cnt=calloc(s0+D,4);
  for(size_t i=0;i<s0;i++)p[i]=i;
  for(size_t i=s0-1;i>0;i--){size_t j=rnd()%(i+1);u32 t=p[i];p[i]=p[j];p[j]=t;}
  for(size_t i=0;i<N;i++){u32 r=rnd()%s0;idsH[i]=r;idsT[i]=p[r];cnt[p[r]]++;}
  u64*dv=malloc(D*8);
  for(size_t j=0;j<D;j++)dv[j]=(rnd()%100==0)?rnd()%1000000000000ULL:vals0[rnd()%s0];
  u64*nw=malloc(D*8);size_t m=0;
  for(size_t j=0;j<D;j++){size_t q=bs(vals0,s0,dv[j]);if(q>=s0||vals0[q]!=dv[j])nw[m++]=dv[j];}
  m=uniq(nw,m);size_t s1=s0+m;
  u64*vals1=malloc(s1*8),*vals1b=malloc(s1*8);
  size_t HS=1UL<<22;u64*hk=malloc(HS*8);u32*hv=malloc(HS*4);for(size_t i=0;i<HS;i++)hk[i]=~0ULL;
  u32*dids=malloc(D*4);u64*dd=malloc(D*8);size_t nd=0;
  double t=now();
  for(size_t j=0;j<D;j++){u64 v=dv[j];size_t h=(v*0x9E3779B97F4A7C15ULL)>>42;while(hk[h]!=~0ULL&&hk[h]!=v)h=(h+1)&(HS-1);if(hk[h]==~0ULL){hk[h]=v;hv[h]=nd;dd[nd++]=v;}dids[j]=hv[h];}
  double tD=now()-t;
  t=now();
  u32*remap=malloc(s0*4);size_t a=0,b=0,o=0;
  while(a<s0||b<m){if(b>=m||(a<s0&&vals0[a]<nw[b])){remap[a]=o;vals1[o++]=vals0[a++];}else vals1[o++]=nw[b++];}
  for(size_t i=0;i<N;i++)idsH[i]=remap[idsH[i]];
  for(size_t j=0;j<D;j++)idsH[N+j]=bs(vals1,s1,dv[j]);
  double tH=now()-t;
  t=now();
  u32*sid1=malloc(s1*4),*rank=malloc(s1*4);a=b=o=0;
  while(a<s0||b<m){if(b>=m||(a<s0&&vals0[a]<nw[b])){vals1b[o]=vals0[a];sid1[o]=p[a];a++;o++;}else{vals1b[o]=nw[b];sid1[o]=s0+b;b++;o++;}}
  for(size_t q=0;q<s1;q++)rank[sid1[q]]=q;
  for(size_t j=0;j<D;j++){size_t q=bs(vals1b,s1,dv[j]);u32 id=sid1[q];idsT[N+j]=id;cnt[id]++;}
  double tT=now()-t;
  printf("Merge/Schreiben (%lu Zeilen in %lu Hauptzeilen, %zu Werte): HANA-Merge %.0f ms, Stabile-IDs %.0f ms\n",D,N,s1,tH*1e3,tT*1e3);
  printf("GESAMT: HANA = Delta schreiben %.0f ms + Merge %.0f ms = %.0f ms, Stabile-IDs = %.0f ms\n",tD*1e3,tH*1e3,(tD+tH)*1e3,tT*1e3);
  size_t NT=N+D,rlo=s1*0.4,rhi=s1*0.5;
  double bH=1e9,bT=1e9,bsH,bsT;u64 cH=0,cT=0;
  for(int k=0;k<3;k++){
    t=now();cH=0;for(size_t i=0;i<NT;i++)cH+=(u32)(idsH[i]-rlo)<(u32)(rhi-rlo);double d=now()-t;if(d<bH)bH=d;
    t=now();cT=0;for(size_t i=0;i<NT;i++){u32 r=rank[idsT[i]];cT+=(u32)(r-rlo)<(u32)(rhi-rlo);}d=now()-t;if(d<bT)bT=d;}
  printf("Bereichszaehlung 10%%: HANA %.1f ms, Stabile-IDs %.1f ms (Treffer %lu / %lu)\n",bH*1e3,bT*1e3,cH,cT);
  u64*bm=calloc((s1+63)/64,8);double bB=1e9;u64 cB=0;
  for(int k=0;k<3;k++){t=now();memset(bm,0,((s1+63)/64)*8);
    for(size_t id=0;id<s1;id++){u32 r=rank[id];if((u32)(r-rlo)<(u32)(rhi-rlo))bm[id>>6]|=1ULL<<(id&63);}
    cB=0;for(size_t i=0;i<NT;i++){u32 id=idsT[i];cB+=(bm[id>>6]>>(id&63))&1;}
    double d=now()-t;if(d<bB)bB=d;}
  printf("Bereichszaehlung Bitmap ueber IDs (inkl. Aufbau): %.1f ms (Treffer %lu)\n",bB*1e3,cB);
  u64*valById=malloc(s1*8);for(size_t q=0;q<s1;q++)valById[sid1[q]]=vals1b[q];
  t=now();u64 sH=0;for(size_t i=0;i<NT;i++)sH+=vals1[idsH[i]];bsH=now()-t;
  t=now();u64 sT=0;for(size_t id=0;id<s1;id++)sT+=(u64)cnt[id]*valById[id];bsT=now()-t;
  printf("SUM der Spalte: HANA %.1f ms, Stabile-IDs (Zaehler im Dictionary) %.3f ms (gleich: %d)\n",bsH*1e3,bsT*1e3,sH==sT);
  return 0;}
