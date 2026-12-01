#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
typedef uint64_t u64; typedef uint32_t u32;
#define N 20000000UL
#define D 500000UL
#define S0 100000UL
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static u64 x=88172645463325252ULL;
static inline u64 rnd(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
static int cmp(const void*a,const void*b){u64 p=*(u64*)a,q=*(u64*)b;return p<q?-1:p>q;}
static size_t uniq(u64*a,size_t n){qsort(a,n,8,cmp);size_t m=0;for(size_t i=0;i<n;i++)if(i==0||a[i]!=a[i-1])a[m++]=a[i];return m;}
int main(){
  u64*v0=malloc(S0*8);for(size_t i=0;i<S0;i++)v0[i]=rnd()%1000000000000ULL;size_t s0=uniq(v0,S0);
  u64*nv=malloc(20000*8);for(size_t i=0;i<10000;i++)nv[i]=rnd()%1000000000000ULL;size_t m=uniq(nv,10000);
  size_t s1=s0+m;u32*posOld=malloc(s0*4),*posNew=malloc(m*4);
  {size_t a=0,b=0,o=0;while(a<s0||b<m){if(b>=m||(a<s0&&v0[a]<nv[b]))posOld[a++]=o++;else posNew[b++]=o++;}}
  size_t T=N+D;u32*idsH=malloc(T*4),*idsI=malloc(T*4),*idsS=malloc(T*4),*p=malloc(s1*4);
  for(size_t i=0;i<s1;i++)p[i]=i;for(size_t i=s1-1;i>0;i--){size_t j=rnd()%(i+1);u32 t=p[i];p[i]=p[j];p[j]=t;}
  for(size_t i=0;i<T;i++){int isnew=(i>=N)&&(rnd()%100==0);u32 rank,id;
    if(isnew){size_t j=rnd()%m;rank=posNew[j];id=s0+j;}else{size_t r=rnd()%s0;rank=posOld[r];id=r;}
    idsH[i]=rank;idsI[i]=id;idsS[i]=p[rank];}
  u32*tail=malloc(T*4);size_t nt=0;for(size_t i=0;i<T;i++)if(idsI[i]>=s0)tail[nt++]=i;
  size_t rlo=s1*0.4,rhi=s1*0.5;
  u32*rankS=malloc(s1*4);for(size_t q=0;q<s1;q++)rankS[p[q]]=q;
  unsigned char*ok=calloc(s1,1);for(size_t q=rlo;q<rhi;q++)ok[p[q]]=1;
  u32 iA=0,iB=0;{size_t r=0;while(r<s0&&posOld[r]<rlo)r++;iA=r;while(r<s0&&posOld[r]<rhi)r++;iB=r;}
  unsigned char*lutnew=calloc(m,1);for(size_t j=0;j<m;j++)lutnew[j]=(posNew[j]>=rlo&&posNew[j]<rhi);
  double bA=1e9,bB=1e9,bC=1e9,bD=1e9,bE=1e9;u64 cA=0,cB=0,cC=0,cD=0,cE=0;
  for(int k=0;k<5;k++){double t;
    t=now();cA=0;for(size_t i=0;i<T;i++)cA+=(u32)(idsH[i]-rlo)<(u32)(rhi-rlo);t=now()-t;if(t<bA)bA=t;
    t=now();cB=0;for(size_t i=0;i<T;i++){u32 r=rankS[idsS[i]];cB+=(u32)(r-rlo)<(u32)(rhi-rlo);}t=now()-t;if(t<bB)bB=t;
    t=now();cC=0;for(size_t i=0;i<T;i++)cC+=ok[idsS[i]];t=now()-t;if(t<bC)bC=t;
    t=now();cE=0;{u32 len2=iB-iA;for(size_t i=0;i<T;i++)cE+=(u32)(idsI[i]-iA)<len2;for(size_t q=0;q<nt;q++)cE+=lutnew[idsI[tail[q]]-s0];}t=now()-t;if(t<bE)bE=t;
    t=now();cD=0;u32 len=iB-iA;for(size_t i=0;i<T;i++){u32 id=idsI[i];if(id>=s0)cD+=lutnew[id-s0];else cD+=(u32)(id-iA)<len;}t=now()-t;if(t<bD)bD=t;}
  printf("Bereichszaehlung 10%% ueber %lu Zeilen (Treffer gleich: %d)\n",T,cA==cB&&cB==cC&&cC==cD&&cD==cE);
  printf("HANA (ID = Rang, direkter Vergleich):        %.1f ms\n",bA*1e3);
  printf("Stabile IDs, Rangtabelle (u32):              %.1f ms\n",bB*1e3);
  printf("Stabile IDs, Byte-Tabelle pro ID:            %.1f ms\n",bC*1e3);
  printf("Stabile IDs nach Wert geordnet + kleiner Rest: %.1f ms\n",bD*1e3);
  printf("Stabile IDs nach Wert geordnet, Vergleich + Liste der Neuen (%zu Eintraege): %.1f ms\n",nt,bE*1e3);
  return 0;}
