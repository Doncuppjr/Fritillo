#pragma once
namespace holds {
uint8_t mask=0;
int cursor=-1;
bool enabled=false;
float ax,ay,az;
bool locked(int i){return mask&(1u<<i);}
void reset(){mask=0;cursor=-1;enabled=false;}
struct Selector {
  int dir=0;
  uint32_t next=0;
  float x=0,y=0;
  void clear(){dir=0;x=y=0;}
  int update(uint32_t now,float horizontal,float vertical,int count,int old){
    x+=.28f*(horizontal-x);y+=.28f*(vertical-y);
    if(count==2)y=0;
    int d=0;
    if(fabsf(x)>.19f&&fabsf(x)>=fabsf(y)*.85f)d=x<0?-1:1;
    else if(fabsf(y)>.23f)d=y<0?-2:2;
    else if(dir&&fabsf(abs(dir)==1?x:y)>.12f)d=dir;
    if(d!=dir){dir=d;next=now+85;return old;}
    if(!d||int32_t(now-next)<0)return old;
    next=now+440;
    int cols=(count+1)/2;
    if(count==2)return d<0?0:1;
    int row=old>=cols;
    int col=old<0?0:old%cols;
    if(abs(d)==2){
      row=d>0;
      if(old<0)col=((row?count-cols:cols)-1)/2;
    }else if(old<0)col=d<0?0:cols-1;
    else col+=d;
    int n=row?count-cols:cols;
    return row*cols+constrain(col,0,n-1);
  }
} selector;
void status(){
  Serial.printf("holds=%02x selected=%d ready=%d dice",mask,cursor+1,armed);
  for(int i=0;i<countDice;i++)Serial.printf(" %d",dice[i]);
  Serial.printf(" accel=%.2f,%.2f,%.2f\n",ax,ay,az);
}
// Draw only inside the band that has not yet been sent to the LCD.
void mark(int i,int x,int y,int w,int first,int end){
  bool focus=enabled&&cursor==i;
  if((!focus&&!locked(i))||y+w+2<first||y-2>=end)return;
  auto pixel=[&](int u,int v,uint16_t color){
    if(v>=first&&v<end&&unsigned(u)<240)
      ((uint16_t*)screen.getBuffer())[v*240+u]=__builtin_bswap16(color);
  };
  if(locked(i)){
    // Three concentric rounded strokes. Stay inside each die's own half-gap.
    // The darker inner edge separates the light from pale or teal faces.
    constexpr uint16_t tint[]={0x0391,0x57fd,0x0493};
    for(int j=0;j<3;j++){
      int lo=j-1,hi=w-j;
      int radius=constrain(w/9,5,13)-j;
      uint16_t c=tint[j];
      for(int row=max(first-y,lo);row<=min(end-1-y,hi);row++){
        int depth=min(row-lo,hi-row);
        int r=max(0,radius-depth);
        int inset=radius-int(sqrtf(float(radius*radius-r*r))+.5f);
        if(!depth){
          for(int col=lo+inset;col<=hi-inset;col++)pixel(x+col,y+row,c);
        }else{
          int prev=depth>radius?0:radius-int(sqrtf(float(radius*radius-(r+1)*(r+1)))+.5f);
          for(int k=inset;k<=max(inset,prev-1);k++){
            pixel(x+lo+k,y+row,c);
            pixel(x+hi-k,y+row,c);
          }
        }
      }
    }
  }
  if(focus){
    int len=min(11,w/4);
    for(int a:{-1,1})for(int b:{-1,1}){
      int xx=x+(a<0?-1:w),yy=y+(b<0?-1:w);
      for(int k=0;k<len;k++)for(int j=0;j<2;j++){
        pixel(xx-k*a,yy-j*b,0xfe25);pixel(xx-j*a,yy-k*b,0xfe25);
      }
    }
  }
}
}
