#include <windows.h>
#include <stdio.h>
#include <math.h>
#include "bench_song.h"
static float b[SU_BUFFER_LENGTH];
int main(){LARGE_INTEGER f,s,e;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&s);su_render_song(b);QueryPerformanceCounter(&e);
 double t=(double)(e.QuadPart-s.QuadPart)/f.QuadPart,len=SU_LENGTH_IN_SAMPLES/44100.;int nan=0;float p=0;for(int i=0;i<SU_BUFFER_LENGTH;i++){if(!isfinite(b[i]))nan++;else if(fabsf(b[i])>p)p=fabsf(b[i]);}
 printf("%5.1fx real time, peak %.2f, invalid %d of %d\n",len/t,p,nan,SU_BUFFER_LENGTH);}
