#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#define R 20000000L
#define C 16
#define Q 5000000L
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static uint64_t x=88172645463325252ULL;
static inline uint64_t rnd(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
int main(){
  int64_t *row=malloc(R*C*8), *col=malloc(R*C*8);
  double t;
  t=now(); for(long i=0;i<R;i++)for(int j=0;j<C;j++)row[i*C+j]=i+j; double wr=now()-t;
  t=now(); for(long i=0;i<R;i++)for(int j=0;j<C;j++)col[j*R+i]=i+j; double wc=now()-t;
  printf("Schreiben 20M Zeilen x16: Zeilenlayout %.0f ms, Spaltenlayout %.0f ms\n",wr*1e3,wc*1e3);
  long *idx=malloc(Q*8); for(long q=0;q<Q;q++)idx[q]=rnd()%R;
  volatile int64_t s; int64_t a;
  for(int k=0;k<2;k++){
  t=now(); a=0; for(long q=0;q<Q;q++){long i=idx[q]; for(int j=0;j<C;j++)a+=row[i*C+j];} s=a; double tr=now()-t;
  t=now(); a=0; for(long q=0;q<Q;q++){long i=idx[q]; for(int j=0;j<C;j++)a+=col[j*R+i];} s=a; double tc=now()-t;
  printf("5M zufaellige ganze Zeilen lesen: Zeilenlayout %.0f ms (%.0f ns/Zeile), Spaltenlayout %.0f ms (%.0f ns/Zeile)\n",tr*1e3,tr/Q*1e9,tc*1e3,tc/Q*1e9);
  }
  t=now(); a=0; for(long i=0;i<R;i++)a+=row[i*C+3]; s=a; double sr=now()-t;
  t=now(); a=0; for(long i=0;i<R;i++)a+=col[3*R+i]; s=a; double sc=now()-t;
  printf("SUM einer Spalte ueber 20M: Zeilenlayout %.0f ms, Spaltenlayout %.0f ms\n",sr*1e3,sc*1e3);
  return 0;}
