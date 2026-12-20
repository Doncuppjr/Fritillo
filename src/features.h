#pragma once
// 64 equally spaced 16 ms frames between speech boundaries.
namespace diceNet {
static constexpr int bins[]={1,2,3,4,5,6,7,8,9,10,11,12,14,15,17,19,20,22,24,27,29,31,34,36,39,42,46,49,53,57,61,65,70,74,80,85,91,97,104,110,118,126};
static float re[256],im[256],win[256],sn[128],cs[128],mel[2560],energy[300];
static uint8_t input[2560];
static int lastDuration;
static bool extract(const int16_t* x,int n){
  static bool initialized=false;
  if(!initialized){
    for(int j=0;j<256;j++)win[j]=.5f-.5f*cosf(2*PI*j/255);
    for(int j=0;j<128;j++){cs[j]=cosf(2*PI*j/256);sn[j]=-sinf(2*PI*j/256);}
    initialized=true;
  }
  int frames=n/160;
  if(frames<18||frames>300)return false;
  float peak=0;
  for(int j=0;j<frames;j++){
    float e=0;
    for(int k=0;k<160;k++){float v=x[160*j+k];e+=v*v;}
    energy[j]=e;peak=max(peak,e);
  }
  // Ignore isolated 10 ms transients at either end of a button press.
  float prev=0;peak=0;
  for(int j=0;j<frames;j++){
    float cur=energy[j],next=j+1<frames?energy[j+1]:0;
    energy[j]=min(cur,max(prev,next));prev=cur;
    peak=max(peak,energy[j]);
  }
  if(peak<160*80*80)return false;
  int a=0,b=frames;
  while(a<frames&&energy[a]<=.0063f*peak)a++;
  while(b>a&&energy[b-1]<=.0063f*peak)b--;
  lastDuration=10*(b-a);
  if(lastDuration<180)return false;
  int start=max(0,160*a-128),stop=min(n-256,160*b-128);
  float high=0;
  for(int t=0;t<64;t++){
    int at=start+((stop-start)*t+31)/63;
    for(int i=0,j=0;i<256;i++){
      re[j]=i?win[i]*(x[at+i]-.95f*x[at+i-1]):0;
      im[j]=0;
      int bit=128;while(bit&&(j&bit)){j^=bit;bit>>=1;}j^=bit;
    }
    for(int len=2;len<=256;len*=2){
      for(int off=0;off<256;off+=len)for(int j=0;j<len/2;j++){
        int a=off+j,b=a+len/2,k=256*j/len;
        float r=cs[k]*re[b]-sn[k]*im[b],i=sn[k]*re[b]+cs[k]*im[b];
        re[b]=re[a]-r;im[b]=im[a]-i;re[a]+=r;im[a]+=i;
      }
    }
    for(int k=0;k<129;k++)re[k]=re[k]*re[k]+im[k]*im[k];
    for(int j=0;j<40;j++){
      int l=bins[j],m=bins[j+1],r=bins[j+2];
      float sum=0;
      for(int k=l;k<m;k++)sum+=re[k]*(k-l)/(m-l);
      for(int k=m;k<r;k++)sum+=re[k]*(r-k)/(r-m);
      high=max(sum,high);mel[t*40+j]=sum;
    }
  }
  if(high<=0)return false;
  for(int i=0;i<2560;i++)input[i]=uint8_t(max(0.f,roundf(255+20*logf(max(1.e-7f,mel[i]/high)))));
  return true;
}
}


