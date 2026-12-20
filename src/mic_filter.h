#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

// Offline 16 kHz mono. Workspace is shared by successive push-to-talk sessions.
namespace micFilter {
constexpr int hop=128, N=256, blocks=375;
struct Stats {int duration, floorRms, impulses, peak; bool denoised;};
static Stats stats;
static float R[N],I[N],C[hop],S[hop],window[N],tail[hop];
static float power[blocks],sorted[blocks],noise[129],gain[129],ps[129];
static int rev[N];
static int16_t sample(float y){
  if(y>=32767.f)return 32767;
  if(y<=-32767.f)return -32767;
  return int16_t(y+(y>=0?.5f:-.5f));
}
static int compare(const void* x,const void* y){
  float a=*(const float*)x,b=*(const float*)y;
  return (a>b)-(a<b);
}
static void init(){
  static bool ready=false;if(ready)return;
  for(int i=0;i<N;i++){
    window[i]=sinf(3.14159265f*(i+.5f)/N);
    if(i<hop){C[i]=cosf(6.28318531f*i/N);S[i]=sinf(6.28318531f*i/N);}
    for(int j=0;j<8;j++)rev[i]=(rev[i]<<1)|((i>>j)&1);
  }
  ready=true;
}
static void fft(bool inverse){
  for(int j=0;j<N;j++)if(j<rev[j]){
    int k=rev[j];float x=R[j],y=I[j];
    R[j]=R[k];I[j]=I[k];R[k]=x;I[k]=y;
  }
  for(int len=2;len<=N;len*=2)
    for(int off=0;off<N;off+=len)for(int k=0;k<len/2;k++){
      int a=off+k,b=a+len/2,i=k*N/len;
      float sn=inverse?S[i]:-S[i],cs=C[i];
      float x=R[b]*cs-I[b]*sn,y=R[b]*sn+I[b]*cs;
      R[b]=R[a]-x;I[b]=I[a]-y;R[a]+=x;I[a]+=y;
    }
}
static void spectrum(const int16_t* x,int n,int at){
  for(int k=0;k<N;k++){
    R[k]=(at+k>=0&&at+k<n)?float(x[at+k])*window[k]:0;I[k]=0;
  }
  fft(false);
  for(int k=0;k<=hop;k++)ps[k]=R[k]*R[k]+I[k]*I[k];
}
// Estimate steady noise only from low-energy frames. A nonzero gain floor
// and smoothed attenuation retain fricatives and prevent abrupt gating.
static void suppress(int16_t* x,int n,int m,float quiet,int first,int last){
  int used=0;memset(noise,0,sizeof noise);
  for(int t=0;t+1<m&&used<48;t++)if(power[t]<=quiet&&power[t+1]<=quiet){
    spectrum(x,n,t*hop);used++;
    for(int k=0;k<=hop;k++)noise[k]+=ps[k];
  }
  if(used<5)return;
  stats.denoised=true;
  for(int k=0;k<=hop;k++){gain[k]=.25f;noise[k]*=1.5f/used;}
  memset(tail,0,sizeof tail);
  // Start gain smoothing ahead of retained speech, avoiding long silent tails.
  int start=first>15?(first-15)*hop:-hop;
  for(int at=start;at<n&&at<(last+10)*hop;at+=hop){
    spectrum(x,n,at);
    for(int k=0;k<=hop;k++){
      int l=k>0?k-1:0,r=k<hop?k+1:hop;
      float local=ps[l]+2*ps[k]+ps[r]+1;
      float floor= noise[l]+2*noise[k]+noise[r];
      float target=fmaxf(.14f,1-floor/local);
      gain[k]+=(target>gain[k]?.88f:.52f)*(target-gain[k]);
      R[k]*=gain[k];I[k]*=gain[k];
      if(k>0&&k<hop){R[N-k]=R[k];I[N-k]=-I[k];}
    }
    fft(true);
    for(int k=0;k<hop;k++){
      if(at>=0&&at+k<n)x[at+k]=sample(tail[k]+R[k]*window[k]/N);
      tail[k]=R[k+hop]*window[k+hop]/N;
    }
  }
}
// Return the cleaned length, or zero if no sustained speech was found.
static int clean(int16_t* x,int n){
  stats={};
  if(!x||n<3200||n>48000)return 0;
  init();
  // Fourth order Butterworth high-pass at 140 Hz for DC and handling noise.
  {
    float x1=x[0],x2=x1,y1=0,y2=0;
    for(int i=0;i<n;i++){
      float z=x[i],y=0.9509665027f*(z-2*x1+x2)+1.9004951015f*y1-0.9033709094f*y2;
      x2=x1;x1=z;y2=y1;y1=y;x[i]=sample(y);
    }
  }
  {
    float x1=x[0],x2=x1,y1=0,y2=0;
    for(int i=0;i<n;i++){
      float z=x[i],y=0.9786646762f*(z-2*x1+x2)+1.9558495675f*y1-0.9588091372f*y2;
      x2=x1;x1=z;y2=y1;y1=y;x[i]=sample(y);
    }
  }
  int m=n/hop;
  for(int t=0;t<m;t++){
    float a=0;
    for(int j=0;j<hop;j++){float z=x[t*hop+j];a+=z*z;}
    sorted[t]=power[t]=a/hop;
  }
  qsort(sorted,m,sizeof(float),compare);
  float floor=sorted[m/8],level=sorted[m-1-m/16];
  stats.floorRms=int(sqrtf(floor));
  if(level<900||level<floor*4)return 0;
  // Short, tightly keyed clips can contain speech even in the quietest
  // frames. Require a sustained noise reference before subtracting it.
  int run=0,quietRun=0;
  for(int t=0;t<m;t++){
    run=power[t]<=floor*2.0f+4?run+1:0;
    if(run>quietRun)quietRun=run;
  }
  bool noiseRef=quietRun>=10 && sorted[m/40]>=floor*.50f;
  // Ignore isolated attacks near the key transitions. Do not hard-trim
  // the end of a word when it reaches the release boundary.
  float gate=fmaxf(level*.008f,noiseRef?floor*3.6f:0.f);
  int first=m,last=-1;
  for(int j=0;j<=m-6;j++){
    int active=0;
    for(int k=j;k<j+6;k++)active+=power[k]>gate;
    if(active>=5){if(first==m)first=j;last=j+5;}
  }
  if(last-first<17)return 0;
  stats.duration=(last-first+1)*8;
  for(int t=0;t<m;t++){
    if(t>=first&&t<=last)continue;
    if(power[t]>gate*2){
      stats.impulses++;
      for(int i=t*hop;i<(t+1)*hop;i++)x[i]=sample(x[i]*.04f);
    }
  }
  if(noiseRef&&floor>=64)suppress(x,n,m,sorted[m/4],first,last);
  int a=first>8?(first-8)*hop:0,b=last+10<m?(last+10)*hop:n;
  int peak=0;
  for(int i=a;i<b;i++){int v=abs(int(x[i]));if(v>peak)peak=v;}
  stats.peak=peak;
  if(peak<100)return 0;
  float scale=fminf(10.f,21000.f/peak);
  for(int i=a;i<b;i++)x[i-a]=sample(x[i]*scale);
  memset(R,0,sizeof R);memset(I,0,sizeof I);memset(tail,0,sizeof tail);
  return b-a;
}
}

