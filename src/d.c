#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#define R 19660800L
#define C 16
#define Q 5000000L
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static uint64_t x=88172645463325252ULL;
static inline uint64_t rnd(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
int main(){
  long *idx=malloc(Q*8); for(long q=0;q<Q;q++)idx[q]=rnd()%R;
  int64_t *d=malloc(R*C*8); double t; volatile int64_t s; int64_t a;
  long Bs[]={16,64,256,1024,4096};
  for(int b=0;b<5;b++){
    long B=Bs[b]; long nb=R/B;
    for(long i=0;i<R;i++){long bl=i/B,o=i%B; for(int j=0;j<C;j++)d[bl*B*C+j*B+o]=i+j;}
    for(int k=0;k<2;k++){
    t=now(); a=0; for(long q=0;q<Q;q++){long i=idx[q],bl=i/B,o=i%B; int64_t*p=d+bl*B*C+o; for(int j=0;j<C;j++)a+=p[j*B];} s=a; double tr=now()-t;
    if(k==1){
    t=now(); a=0; for(long bl=0;bl<nb;bl++){int64_t*p=d+bl*B*C+3*B; for(long o=0;o<B;o++)a+=p[o];} s=a; double ts=now()-t;
    printf("PAX Block=%5ld Zeilen: Zeile lesen %4.0f ns, SUM Spalte %5.1f ms\n",B,tr/Q*1e9,ts*1e3);}
    }
  }
  return 0;}
