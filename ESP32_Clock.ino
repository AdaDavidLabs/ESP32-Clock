/*
 * AdaDavidLabs - ESP32 Animated Construction Clock
 * Public release V1.0 (based on development version V15)
 * Developed by David & Ada (ChatGPT, OpenAI)
 * SPDX-License-Identifier: MIT
 * Hardware: ESP32-2432S028, 320x240 display, XPT2046 touch
 * Libraries: TFT_eSPI, XPT2046_Touchscreen
 * Set your own Wi-Fi credentials locally; never publish them.
 */
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <time.h>
#include <sys/time.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <math.h>
TFT_eSPI tft;
TFT_eSprite scene(&tft);
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen ts(33,36);
const char* ssid="YOUR_WIFI_NAME";
const char* password="YOUR_WIFI_PASSWORD";
#define BG 0x08C6
#define STRIPE 0x1148
#define DIM 0x1949
#define AMBER 0xFDC0
#define SKIN 0xFDC9
#define STEEL 0x9CF3
#define FLOOR 0x29CA
#define WOOD 0xA386
#define OVERALLS 0x2456
#define VEST 0xFC60
#define BOOTS 0x3186
const byte digits[]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
const int positions[]={12,84,178,250};
const int GROUND=185, JOB=8500;
byte currentMask[4],targetMask[4],stockMask[4];
struct Crew {int jobs[7];int count;};
Crew crews[4];
bool initialized=false,demo=false,held=false,prepared=false,working=false,heavy=false;
int longest=0; long long minuteID=-1; unsigned long demoStart=0,lastFrame=0;
float ease(float p){p=constrain(p,0.0f,1.0f);return p*p*(3-2*p);}
int travel(int a,int b,float p){return roundf(a+(b-a)*ease(p));}
void masks(int h,int m,byte* a){a[0]=digits[h/10];a[1]=digits[h%10];a[2]=digits[m/10];a[3]=digits[m%10];}
void resetStock(){for(int i=0;i<4;i++)stockMask[i]=(~currentMask[i])&127;}
void segmentPosition(int d,int s,int &x,int &y){const int sx[]={29,52,52,29,5,5,29},sy[]={5,34,92,121,92,34,63};x=positions[d]+sx[s];y=20+sy[s];}
bool horiz(int s){return s==0||s==3||s==6;}
void beam(int x,int y,int s,uint16_t c,float scale=1,float rotate=0){float a=(horiz(s)?0:PI/2)+rotate;float u=cosf(a),v=sinf(a);const float px[]={-26,-20,20,26,20,-20},py[]={0,-5,-5,0,5,5};int xx[6],yy[6];for(int k=0;k<6;k++){xx[k]=roundf(x+scale*(px[k]*u-py[k]*v));yy[k]=roundf(y+scale*(px[k]*v+py[k]*u));}for(int k=1;k<5;k++)scene.fillTriangle(xx[0],yy[0],xx[k],yy[k],xx[k+1],yy[k+1],c);}
void rackPos(int d,int s,int &x,int &y){x=positions[d]+6+s*7;y=166;}
void limb(int a,int b,int c,int d,int e,int f,uint16_t col,int w){scene.drawWideLine(a,b,c,d,w,col);scene.drawWideLine(c,d,e,f,w,col);scene.fillCircle(c,d,w/2,col);}
// 0 stand, 1 walk, 2 climb, 3 carry, 4 reach, 5 push, 6 climb carrying, 7 crouch, 8 tea
void worker(int x,int y,int mode,int dir,bool boss=false,int hx=0,int hy=0){float gait=fmodf(millis()/850.0f,1.0f)*2*PI;float wave=sinf(gait);bool walking=mode==1||mode==3||mode==5;int stride=walking?roundf(wave*6):0;int fy=y+29; y-=walking?roundf(1.5f*fabsf(cosf(gait))):0;int f1=x-4+stride,f2=x+4-stride,k1=x-4+stride/2,k2=x+4-stride/2,fy1=fy,fy2=fy;if(walking){fy1-=roundf(4*max(0.0f,cosf(gait)));fy2-=roundf(4*max(0.0f,-cosf(gait)));}if(mode==2||mode==6){f1=x-7;f2=x+7;k1=x-9;k2=x+9;fy1=y+24+wave*5;fy2=y+24-wave*5;}if(mode==7||mode==8){y+=5;k1=x-9;k2=x+9;}if(fy>=210)scene.fillEllipse(x,217,12,2,0x18C6);limb(x-3,y+14,k1,y+21,f1,fy1,OVERALLS,4);limb(x+3,y+14,k2,y+21,f2,fy2,OVERALLS,4);scene.fillRoundRect(f1-3,fy1-1,7,4,1,BOOTS);scene.fillRoundRect(f2-3,fy2-1,7,4,1,BOOTS);scene.fillRoundRect(x-6,y,12,16,3,OVERALLS);scene.fillRoundRect(x-6,y,12,12,2,VEST);scene.drawFastVLine(x-3,y+1,10,TFT_YELLOW);scene.drawFastVLine(x+3,y+1,10,TFT_YELLOW);scene.drawFastHLine(x-5,y+9,10,STEEL);
if(boss){limb(x+5,y+2,x+9,y+11,x+12,y+7,SKIN,3);limb(x-5,y+2,x-9,y+9,mode==4?hx:x+5,mode==4?hy:y+12,SKIN,3);}else if(mode==2){limb(x-5,y+2,x-11,y-1,x-8,y-9+wave*5,SKIN,3);limb(x+5,y+2,x+11,y-1,x+8,y-9-wave*5,SKIN,3);}else if(mode>=3&&mode<=7){limb(x-5,y+2,(x+hx)/2-3,(y+hy)/2+5,hx-3,hy,SKIN,3);limb(x+5,y+2,(x+hx)/2+3,(y+hy)/2+5,hx+3,hy,SKIN,3);}else if(mode==8){limb(x+5,y+2,x+10,y+9,x+11,y-1,SKIN,3);scene.fillRect(x+9,y-5,6,7,TFT_WHITE);scene.drawRect(x+15,y-4,3,4,STEEL);limb(x-5,y+2,x-9,y+10,x-5,y+15,SKIN,3);}else{limb(x-5,y+2,x-9,y+8,x-8+stride,y+15,SKIN,3);limb(x+5,y+2,x+9,y+8,x+8-stride,y+15,SKIN,3);}
scene.fillRect(x-2,y-3,4,4,SKIN);scene.fillCircle(x,y-6,5,SKIN);scene.drawPixel(x+dir*2,y-7,TFT_BLACK);uint16_t hat=boss?TFT_WHITE:TFT_YELLOW;scene.fillCircle(x,y-10,6,hat);scene.fillRect(x-8,y-9,16,3,hat);scene.drawFastHLine(x-4,y-13,7,TFT_WHITE);scene.drawFastHLine(x-4,y+14,8,BOOTS);if(boss){scene.fillRoundRect(x+7,y+4,9,12,1,WOOD);scene.fillRect(x+8,y+5,7,9,TFT_WHITE);for(int k=0;k<3;k++)scene.drawFastHLine(x+9,y+7+k*2,5,DIM);}}
void ladder(int x){scene.fillRect(x-9,12,4,206,STEEL);scene.fillRect(x+7,12,4,206,STEEL);scene.drawFastVLine(x-9,12,206,TFT_WHITE);scene.drawFastVLine(x+7,12,206,TFT_WHITE);for(int y=17;y<218;y+=10)scene.fillRect(x-7,y,16,3,STEEL);scene.fillRect(x-11,215,8,3,BOOTS);scene.fillRect(x+5,215,8,3,BOOTS);}
int ladderX(int d,int s){int x,y;segmentPosition(d,s,x,y);return constrain(x-9,12,307);}
void push(int x,int dir,bool moving){ladder(x);worker(x-dir*18,GROUND,moving?5:4,dir,false,x-dir*8,GROUND+4);}
void sparks(int x,int y,int phase){for(int k=0;k<8;k++){float a=k*0.79f;int r=3+(phase/35+k*7)%15;int xx=x+cosf(a)*r,yy=y+sinf(a)*r;scene.drawLine(xx,yy,xx+cosf(a)*3,yy+sinf(a)*3,k%2?AMBER:TFT_YELLOW);}scene.fillCircle(x,y,2,TFT_WHITE);}
void crane(int base,int hookX,int hookY){int pivot=base+12;scene.fillRect(base-12,202,48,13,AMBER);scene.fillCircle(base-3,215,5,BOOTS);scene.fillCircle(base+25,215,5,BOOTS);scene.fillRect(base,187,24,15,VEST);scene.fillRect(base+3,189,12,8,DIM);scene.drawWideLine(pivot,188,pivot,9,5,AMBER);scene.drawWideLine(pivot,9,hookX,9,4,AMBER);scene.drawLine(pivot,14,hookX,14,STEEL);scene.drawFastVLine(hookX,10,max(0,hookY-10),STEEL);scene.drawCircle(hookX,hookY,3,TFT_WHITE);}
void prepare(byte* next){longest=0;heavy=(currentMask[0]!=next[0]||currentMask[1]!=next[1]);for(int i=0;i<4;i++){targetMask[i]=next[i];crews[i].count=0;byte changed=currentMask[i]^next[i];for(int pass=0;pass<2;pass++)for(int s=0;s<7;s++)if((changed&(1<<s))&&bool(next[i]&(1<<s))==bool(pass))crews[i].jobs[crews[i].count++]=s;longest=max(longest,crews[i].count*JOB);}}
bool craneJob(int i){return heavy&&i<2;}
void update(long t){if(t<0)return;for(int i=0;i<4;i++)for(int j=0;j<crews[i].count;j++){int s=crews[i].jobs[j];long p=t-j*JOB;bool install=targetMask[i]&(1<<s);if(install){if(p>=2400)stockMask[i]&=~(1<<s);if(p>=6100)currentMask[i]|=1<<s;}else{if(p>=3700)currentMask[i]&=~(1<<s);if(p>=7800)stockMask[i]|=1<<s;}}}
void drawCrew(int i,long t){int count=crews[i].count;if(!count)return;int j=constrain((int)(max(0L,t)/JOB),0,count-1),s=crews[i].jobs[j];int sx,sy,rx,ry;segmentPosition(i,s,sx,sy);rackPos(i,s,rx,ry);int lx=ladderX(i,s),upper=constrain(sy+12,28,GROUND),supply=constrain(rx-10,12,307),helper=constrain(lx-20,12,307);uint16_t c=i<2?TFT_WHITE:AMBER;bool install=targetMask[i]&(1<<s),useCrane=craneJob(i);int base=positions[i]+4;float rot=horiz(s)?PI/2:0;
if(t<0||t>=count*JOB){bool arriving=t<0;float p=arriving?constrain((t+10000)/8000.0f,0.0f,1.0f):(t-count*JOB)/4000.0f;if(p>=1&&!arriving)return;int edge=i<2?-45:365,dir=(i<2?1:-1)*(arriving?1:-1);int x=arriving?travel(edge,lx,p):travel(lx,edge,p);if(useCrane){int b=arriving?travel(edge,base,p):travel(base,edge,p);crane(b,b+12,145);}else if(arriving&&t>=-2000){ladder(lx);int wx=travel(lx-dir*18,lx,(t+2000)/2000.0f);worker(wx,GROUND,t<-100?1:0,dir);}else push(x,dir,p<1);worker(arriving?travel(edge,supply,p):travel(supply,edge,p),GROUND,p<1?1:0,dir);return;}
int p=t%JOB;
// Hour digits use a powered hoist; ordinary digits retain ladders.
if(useCrane){int bx=rx,by=ry;float scale=.30f,angle=rot;bool carrying=false;int hookX=rx,hookY=ry-9;int guide=supply;
if(install){if(p<2400){hookY=travel(140,ry-9,p/2400.0f);}else if(p<3200){float q=(p-2400)/800.0f;by=travel(ry,145,q);scale=.30f+.70f*ease(q);angle=rot*(1-ease(q));carrying=true;}else if(p<6100){float q=(p-3200)/2900.0f;bx=travel(rx,sx,q);by=travel(145,sy,q);scale=1;angle=0;carrying=true;}else{hookX=sx;hookY=travel(sy-(horiz(s)?5:26),12,(p-6600)/1900.0f);}}else{if(p<3700){hookX=travel(rx,sx,p/3300.0f);hookY=travel(140,sy-(horiz(s)?5:26),p/3300.0f);}else if(p<7000){float q=(p-3700)/3300.0f;bx=travel(sx,rx,q);by=travel(sy,145,q);scale=1;angle=0;carrying=true;}else if(p<7800){float q=(p-7000)/800.0f;by=travel(145,ry,q);scale=1-.70f*ease(q);angle=rot*ease(q);carrying=true;}else{hookY=travel(ry-9,140,(p-7800)/700.0f);}}
if(carrying){hookX=bx;float a=(horiz(s)?0:PI/2)+angle;hookY=by-roundf(scale*(26*fabsf(sinf(a))+5*fabsf(cosf(a))));}crane(base,hookX,hookY);if(carrying)beam(bx,by,s,c,scale,angle);guide=constrain(hookX-15,12,307);worker(guide,GROUND,carrying&&by>140?4:0,1,false,bx,by);if(install&&p>=6100&&p<6600)sparks(sx,sy,p);return;}
// Ladder crew: keep ladder stationary during all lifting.
if(p<1800){int old=j?ladderX(i,crews[i].jobs[j-1]):lx;int dir=lx>=old?1:-1;int x=travel(old,lx,(p-300)/1200.0f);int wx=x-dir*18;if(p<300)wx=travel(old,old-dir*18,p/300.0f);if(p>=1500)wx=travel(lx-dir*18,lx,(p-1500)/300.0f);ladder(x);worker(old==lx?lx:wx,GROUND,old==lx?0:5,dir,false,x-dir*8,GROUND+4);int ox=rx,oy=ry;if(j)rackPos(i,crews[i].jobs[j-1],ox,oy);worker(travel(constrain(ox-10,12,307),supply,p/1800.0f),GROUND,1,1);return;}
ladder(lx);
if(install){if(p<2400){worker(supply,GROUND,7,1,false,rx,ry);worker(lx,GROUND,0,1);}else if(p<3200){float q=(p-2400)/800.0f;int bx=travel(rx,supply+10,q),by=travel(ry,179,q);beam(bx,by,s,c,.30f+.70f*ease(q),rot*(1-ease(q)));worker(supply,GROUND,4,1,false,bx,by);worker(lx,GROUND,0,1);}else if(p<4300){int hx=travel(supply,helper,(p-3200)/1100.0f);beam(hx+10,179,s,c);worker(hx,GROUND,3,helper>=supply?1:-1,false,hx+10,179);worker(lx,GROUND,0,1);}else if(p<4700){float q=(p-4300)/400.0f;int bx=travel(helper+10,lx+9,q),by=travel(179,173,q);beam(bx,by,s,c);worker(helper,GROUND,4,1,false,bx,by);worker(lx,GROUND,4,1,false,bx,by);}else if(p<6100){float q=(p-4700)/1400.0f;int bx=travel(lx+9,sx,q),by=travel(173,sy,q);beam(bx,by,s,c);worker(lx,travel(GROUND,upper,q),6,1,false,bx,by);worker(helper,GROUND,0,1);}else if(p<6600){worker(lx,upper,4,1,false,sx,sy);worker(helper,GROUND,0,1);sparks(sx,sy,p);}else{float q=(p-6600)/1900.0f;worker(lx,travel(upper,GROUND,q),2,1);worker(travel(helper,supply,q),GROUND,1,-1);}}
else{if(p<3300){float q=(p-1800)/1500.0f;worker(lx,travel(GROUND,upper,q),2,1);worker(travel(supply,helper,q),GROUND,1,1);}else if(p<3700){worker(lx,upper,4,1,false,sx,sy);worker(helper,GROUND,0,1);}else if(p<5200){float q=(p-3700)/1500.0f;int bx=travel(sx,lx+9,q),by=travel(sy,173,q);beam(bx,by,s,c);worker(lx,travel(upper,GROUND,q),6,1,false,bx,by);worker(helper,GROUND,0,1);}else if(p<5700){float q=(p-5200)/500.0f;int bx=travel(lx+9,helper+10,q),by=travel(173,179,q);beam(bx,by,s,c);worker(lx,GROUND,4,-1,false,bx,by);worker(helper,GROUND,4,1,false,bx,by);}else if(p<7000){int hx=travel(helper,supply,(p-5700)/1300.0f);beam(hx+10,179,s,c);worker(hx,GROUND,3,supply>=helper?1:-1,false,hx+10,179);worker(lx,GROUND,0,1);}else if(p<7800){float q=(p-7000)/800.0f;int bx=travel(supply+10,rx,q),by=travel(179,ry,q);beam(bx,by,s,c,1-.70f*ease(q),rot*ease(q));worker(supply,GROUND,7,1,false,bx,by);worker(lx,GROUND,0,1);}else{worker(supply,GROUND,0,1);worker(lx,GROUND,0,1);}}}

// V12: idle site routines, night shift and midnight celebration.
bool nightShift=false, midnightJob=false, midnightDemo=false;
bool menu=false, extraEvents=true, longHandled=false;
int brightnessMode=0, appliedBrightness=-1, season=0;
unsigned long pressStart=0, lastReconnect=0;
void brightness(){int level=brightnessMode==0?(nightShift?65:255):brightnessMode==1?255:brightnessMode==2?130:65;if(level!=appliedBrightness){analogWrite(21,level);appliedBrightness=level;}}
void labelAt(const char* text,int x,int y,uint16_t color){scene.setTextDatum(MC_DATUM);scene.setTextColor(color);scene.drawString(text,x,y,1);}
void decorations(){
 labelAt("COLLIER CONSTRUCTION LTD",160,233,TFT_WHITE);
 if(season==1){for(int i=0;i<12;i++){int x=8+i*27;scene.drawLine(x,3,x+13,8,STEEL);scene.fillCircle(x,7,2,i%2?TFT_RED:TFT_GREEN);}labelAt("MERRY CHRISTMAS",160,13,TFT_WHITE);}
 if(season==2){for(int x=8;x<=312;x+=304){scene.fillEllipse(x,12,7,5,AMBER);scene.fillRect(x-1,5,3,3,TFT_GREEN);scene.drawPixel(x-2,11,TFT_BLACK);scene.drawPixel(x+2,11,TFT_BLACK);}}
 if(season==3)labelAt("HAPPY NEW YEAR",160,10,TFT_YELLOW);
}
int menuItem=0;
void drawMenu(){scene.fillSprite(BG);labelAt("COLLIER CONSTRUCTION - SETTINGS",160,20,TFT_WHITE);const char* levels[]={"AUTO","FULL","MEDIUM","LOW"};labelAt(levels[brightnessMode],160,48,TFT_YELLOW);const char* items[]={"Brightness","Extra animations","Run demonstration","Return to clock"};for(int i=0;i<4;i++){int y=78+i*34;scene.fillRoundRect(35,y-13,250,26,4,i==menuItem?0x3450:DIM);labelAt(items[i],140,y,TFT_WHITE);if(i==1)labelAt(extraEvents?"ON":"OFF",260,y,TFT_YELLOW);}labelAt("Tap: next setting / Hold: select",160,220,TFT_WHITE);scene.pushSprite(0,0);}

unsigned int demoNumber=0;
void floodlights(){
  for(int x=4;x<=316;x+=312){
    scene.drawFastVLine(x,5,145,STEEL);
    scene.fillRect(x-3,5,7,8,nightShift?TFT_YELLOW:STEEL);
    if(nightShift){int dir=x<160?1:-1;scene.drawLine(x,13,x+dir*35,48,0x5264);scene.drawLine(x,13,x+dir*17,52,0x5264);}
  }
}
void portableToilet(bool occupied){
  scene.fillRoundRect(288,174,27,43,3,0x349B);
  scene.fillRoundRect(286,171,31,6,2,STEEL);
  scene.fillRect(292,181,19,34,0x2375);
  scene.drawRect(292,181,19,34,STEEL);
  scene.fillRect(295,184,13,8,TFT_WHITE);
  scene.fillCircle(296,202,1,TFT_WHITE);
  scene.fillCircle(307,195,2,occupied?TFT_RED:TFT_GREEN);
}
// V14: wheel spokes follow distance travelled, not elapsed time.
void roadWheel(int x,int y,int r,int distance){
  scene.fillCircle(x,y,r,BOOTS);scene.drawCircle(x,y,r,0x52AA);
  float a=distance/(float)r;
  for(int k=0;k<4;k++){float b=a+k*PI/2;scene.drawLine(x,y,x+roundf((r-2)*cosf(b)),y+roundf((r-2)*sinf(b)),STEEL);}
  scene.fillCircle(x,y,1,TFT_WHITE);
}
void forklift(int x,int lift,bool loaded){
  scene.fillRoundRect(x-16,198,29,15,3,AMBER);
  scene.fillEllipse(x,218,20,2,0x18C6);roadWheel(x-9,214,5,x);roadWheel(x+9,214,5,x);
  scene.drawRect(x-10,181,19,18,STEEL);
  scene.fillRect(x-12,179,23,3,AMBER);scene.drawFastHLine(x-14,199,25,TFT_YELLOW);scene.fillRect(x-16,204,3,4,TFT_RED);scene.fillRect(x+9,201,3,3,TFT_WHITE);scene.fillRect(x-8,176,5,3,(millis()/300)%2?TFT_YELLOW:AMBER);
  scene.fillCircle(x,187,4,TFT_YELLOW);scene.fillRect(x-3,191,7,7,VEST);
  scene.fillRect(x+13,180,3,34,STEEL);
  scene.fillRect(x+16,lift,21,3,STEEL);
  if(loaded)beam(x+26,lift-4,0,AMBER,.40f);
}
void mixer(){
  int x=25,y=205;scene.fillRect(x-12,y+5,27,4,STEEL);
  scene.fillCircle(x-8,y+10,4,BOOTS);scene.fillCircle(x+9,y+10,4,BOOTS);
  scene.fillCircle(x,y-5,10,AMBER);scene.drawCircle(x,y-5,10,STEEL);
  float a=millis()/330.0f;scene.drawLine(x+7*cosf(a),y-5+7*sinf(a),x-7*cosf(a),y-5-7*sinf(a),BOOTS);
}
void classicIdle(unsigned long cycle){

  portableToilet(cycle>=28000&&cycle<35000);
  mixer();
  if(cycle<12000){
    int x=travel(-42,235,cycle/12000.0f);forklift(x,201,true);
    worker(245,GROUND,0,-1);
  }else if(cycle<18000){
    int x=travel(235,345,(cycle-12000)/6000.0f);forklift(x,201,true);
    worker(65,GROUND,8,1);
  }else if(cycle<24000){
    int x=travel(60,130,(cycle-18000)/6000.0f);
    int bx=x+12+(int)(5*sinf(millis()/180.0f));
    worker(x,GROUND,4,1,false,bx,199);
    scene.drawWideLine(bx,196,bx+7,215,2,WOOD);
    scene.fillRect(bx+1,214,13,4,STEEL);
    worker(245,GROUND,8,-1);
  }else if(cycle<28000){
    worker(travel(245,301,(cycle-24000)/4000.0f),GROUND,1,1);
  }else if(cycle<35000){
    worker(270,GROUND,0,1);
    if((cycle/500)%2)scene.drawFastHLine(266,165,7,TFT_WHITE);
  }else if(cycle<39000){
    worker(travel(301,245,(cycle-35000)/4000.0f),GROUND,1,-1);
  }else{
    scene.fillRect(55,205,20,4,WOOD);scene.fillRect(235,205,20,4,WOOD);
    worker(65,GROUND,8,1);worker(245,GROUND,8,-1);
  }
}
// V13: randomized idle events. Construction always takes priority.
int idleEvent=-1, lastEvent=-1;
unsigned long eventStart=0, eventDuration=0;
bool idleWasBusy=true;
void van(int x,bool ice){
  uint16_t c=ice?TFT_WHITE:AMBER;
  scene.fillRoundRect(x-30,180,48,32,3,c);
  scene.fillRoundRect(x+18,190,22,22,3,c);
  scene.fillRect(x+22,192,12,10,DIM);
  scene.fillEllipse(x+4,218,37,2,0x18C6);roadWheel(x-19,214,5,x);roadWheel(x+28,214,5,x);scene.drawFastHLine(x-26,210,63,STEEL);scene.fillRect(x+37,204,3,4,TFT_WHITE);scene.drawFastVLine(x+20,191,19,STEEL);scene.fillRect(x+23,204,5,2,BOOTS);
  if(ice){scene.fillRect(x-24,185,30,12,0xF81F);scene.fillRect(x-21,188,24,7,DIM);scene.fillTriangle(x-10,201,x-4,201,x-7,209,WOOD);scene.fillCircle(x-7,200,4,TFT_WHITE);}
  else {scene.drawRect(x-26,184,40,24,STEEL);scene.fillRect(x-30,204,3,5,(millis()/250)%2?TFT_RED:TFT_WHITE);}
}
void dog(int x,int dir,unsigned long t){
  int y=208;scene.fillRoundRect(x-9,y-5,18,9,3,WOOD);scene.fillCircle(x+dir*10,y-5,5,WOOD);scene.fillCircle(x+dir*14,y-4,2,BOOTS);scene.fillCircle(x+dir*11,y-7,1,TFT_BLACK);scene.drawWideLine(x-dir*8,y-3,x-dir*15,y-8+3*sinf(t/100.0f),2,WOOD);
  for(int k=0;k<4;k++){int a=x-6+k*4;scene.drawWideLine(a,y+2,a+2*sinf(t/90.0f+k*PI),217,2,WOOD);}
}
void idleSite(){
  unsigned long now=millis();
  if(idleWasBusy||idleEvent<0||now-eventStart>=eventDuration){
    int e=random(0,12);if(e==lastEvent)e=(e+1)%12;
    idleEvent=lastEvent=e;eventStart=now;idleWasBusy=false;
    eventDuration=(e==0||e==4||e==5)?15000:11000;
  }
  unsigned long t=now-eventStart;
  if(t<500||t>=eventDuration-500){portableToilet(false);mixer();worker(65,GROUND,0,1);worker(245,GROUND,0,-1);return;}
  t-=500;float p=(float)t/(eventDuration-1000);
  if(idleEvent<4){const unsigned long offsets[]={0,18000,24000,39000};const unsigned long spans[]={18000,6000,15000,9000};classicIdle(offsets[idleEvent]+(unsigned long)(p*spans[idleEvent]));return;}
  portableToilet(false);mixer();
  switch(idleEvent){
    case 4:{int x=p<.3f?travel(-45,105,p/.3f):p<.7f?105:travel(105,-45,(p-.7f)/.3f);van(x,false);worker(245,GROUND,0,-1);if(p>=.3f&&p<.7f){worker(155,GROUND,3,-1,false,145,190);beam(145,190,0,AMBER,.45f);}break;}
    case 5:{int x=p<.25f?travel(355,205,p/.25f):p<.8f?205:travel(205,355,(p-.8f)/.2f);van(x,true);for(int k=0;k<3;k++){int home=45+k*35, queue=140-k*25;float q=constrain((p-.18f-k*.035f)/.22f,0.0f,1.0f);float leave=constrain((p-.68f-k*.025f)/.23f,0.0f,1.0f);int wx=leave>0?travel(queue,home,leave):travel(home,queue,q);bool walk=(q>0&&q<1)||(leave>0&&leave<1);bool served=p>.43f+k*.07f;worker(wx,GROUND,served? (walk?3:4):(walk?1:0),leave>0?-1:1,false,wx+8,190);if(served){scene.fillTriangle(wx+6,190,wx+10,190,wx+8,197,WOOD);scene.fillCircle(wx+8,188,3,TFT_WHITE);}}break;}
    case 6:{bool awake=p>.7f;worker(75,GROUND,awake?0:8,1);if(!awake){scene.drawLine(79,161,85,161,TFT_WHITE);scene.drawLine(85,161,79,167,TFT_WHITE);scene.drawLine(79,167,85,167,TFT_WHITE);}worker(travel(245,105,min(1.0f,p/.7f)),GROUND,p<.7f?1:0,-1);break;}
    case 7:{forklift(105,211,false);worker(77,GROUND,7,1,false,94,207);worker(139,GROUND,7,-1,false,120,207);if((t/200)%3==0)sparks(118,209,t);break;}
    case 8:case 9:{worker(65,GROUND,0,1);worker(245,GROUND,0,-1);for(int k=0;k<32;k++){int x=(k*97+t/(idleEvent==8?22:65))%320;int y=(k*53+t/(idleEvent==8?5:24))%218;if(idleEvent==8)scene.drawLine(x,y,x-2,y+6,0x5D9F);else scene.fillCircle(x,y,1,TFT_WHITE);}break;}
    case 10:{int dir=p<.5f?1:-1;int x=p<.5f?travel(42,270,p*2):travel(270,42,(p-.5f)*2);dog(x,dir,t);worker(65,GROUND,0,1);worker(245,GROUND,0,-1);break;}
    default:worker(65,GROUND,8,1);worker(245,GROUND,8,-1);dog(115,1,t);break;
  }
}
void celebration(long t){
  for(int i=0;i<4;i++){int x=65+i*63;worker(x,GROUND,4,1,false,x+(int)(9*sinf(t/180.0f+i)),GROUND-17);}
  const uint16_t colors[]={TFT_YELLOW,TFT_WHITE,TFT_RED,TFT_GREEN,AMBER};
  for(int k=0;k<4;k++){long age=(t+k*630)%2500;int x=45+k*75,y=12+(k%2)*35;float r=age*.018f;for(int j=0;j<12;j++){float a=j*PI/6;int xx=x+r*cosf(a),yy=y+r*sinf(a)+age*age/350000L;scene.fillCircle(xx,yy,1,colors[(j+k)%5]);}}
}

void render(long t,bool busy){scene.fillSprite(nightShift?0x0043:BG);for(int y=0;y<240;y+=4)scene.drawFastHLine(0,y,320,nightShift?0x08A5:STRIPE);for(int i=0;i<4;i++){uint16_t c=i<2?TFT_WHITE:AMBER;for(int s=0;s<7;s++){int x,y;segmentPosition(i,s,x,y);beam(x,y,s,(currentMask[i]&(1<<s))?c:DIM);}int x=positions[i];scene.fillRect(x,153,57,27,DIM);scene.drawRect(x,153,57,27,STEEL);scene.fillRect(x,177,57,3,STEEL);scene.fillRect(x+2,180,3,5,STEEL);scene.fillRect(x+52,180,3,5,STEEL);for(int s=0;s<7;s++){int rx,ry;rackPos(i,s,rx,ry);scene.drawFastVLine(rx-3,156,20,BG);if(stockMask[i]&(1<<s))beam(rx,ry,s,c,.30f,horiz(s)?PI/2:0);}}
scene.fillCircle(160,63,4,TFT_WHITE);scene.fillCircle(160,105,4,TFT_WHITE);scene.fillRect(0,218,320,22,FLOOR);scene.drawFastHLine(0,218,320,STEEL);for(int x=0;x<320;x+=20)scene.drawFastVLine(x,220,20,DIM);floodlights();if(busy){idleWasBusy=true;if(midnightJob&&t>=longest+4000){celebration(t-longest-4000);}else{for(int i=0;i<4;i++)drawCrew(i,t);}}else if(extraEvents)idleSite();else {worker(65,GROUND,0,1);worker(245,GROUND,0,-1);idleWasBusy=true;}unsigned long stage=millis()%16000;if(stage>=10000&&stage<12000&&busy)worker(160,GROUND,4,-1,true,138,182);else if(!busy&&idleEvent==6&&millis()-eventStart>eventDuration*0.65f)worker(160,GROUND,4,-1,true,138,182);else if(stage>=12000&&stage<13500){worker(160,GROUND,4,1,true,155,193);scene.fillCircle(155,193,2,STEEL);}else if(!busy&&extraEvents&&millis()%180000UL<3500){worker(160,GROUND,4,1,true,180,202);scene.drawWideLine(180,202,185,214,3,STEEL);scene.drawFastHLine(181,214,9,STEEL);}else worker(160,GROUND,0,1,true);decorations();scene.pushSprite(0,0);}
void setup(){randomSeed(micros());pinMode(21,OUTPUT);digitalWrite(21,HIGH);tft.init();tft.setRotation(1);tft.fillScreen(BG);tft.setTextDatum(MC_DATUM);tft.setTextColor(TFT_WHITE,BG);touchSPI.begin(25,39,32,33);ts.begin(touchSPI);ts.setRotation(1);tft.drawString("Connecting to WiFi...",160,120,2);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.begin(ssid,password);configTzTime("GMT0BST,M3.5.0/1,M10.5.0/2","pool.ntp.org","time.nist.gov");scene.setColorDepth(8);if(!scene.createSprite(320,240)){tft.drawString("Sprite memory error",160,120,2);while(true)delay(1000);}}
void startDemo(){demo=true;demoStart=millis();midnightDemo=(demoNumber++%2)==1;midnightJob=midnightDemo;masks(midnightDemo?23:19,59,currentMask);resetStock();byte next[4];masks(midnightDemo?0:20,0,next);prepare(next);}
void loop(){
 if(millis()-lastFrame<50)return;lastFrame=millis();
 if(WiFi.status()!=WL_CONNECTED&&millis()-lastReconnect>=30000UL){lastReconnect=millis();WiFi.reconnect();}
 struct timeval tv;gettimeofday(&tv,nullptr);
 if(tv.tv_sec<1700000000){scene.fillSprite(BG);labelAt("Waiting for Wi-Fi / time sync",160,120,TFT_WHITE);scene.pushSprite(0,0);return;}
 struct tm now;localtime_r(&tv.tv_sec,&now);long ms=(tv.tv_sec%60)*1000L+tv.tv_usec/1000;long long id=tv.tv_sec/60;
 nightShift=now.tm_hour>=20||now.tm_hour<6;season=now.tm_mon==11&&now.tm_mday>=20&&now.tm_mday<=26?1:now.tm_mon==9&&now.tm_mday==31?2:((now.tm_mon==11&&now.tm_mday==31)||(now.tm_mon==0&&now.tm_mday==1))?3:0;brightness();
 bool touch=ts.touched();
 if(touch&&!held){pressStart=millis();longHandled=false;}
 if(touch&&!longHandled&&millis()-pressStart>=1200){longHandled=true;if(!menu){if(!demo){menu=true;menuItem=0;}}else{if(menuItem==0){brightnessMode=(brightnessMode+1)%4;brightness();}else if(menuItem==1)extraEvents=!extraEvents;else if(menuItem==2){menu=false;startDemo();}else{menu=false;initialized=false;}}}
 if(!touch&&held&&!longHandled){if(menu)menuItem=(menuItem+1)%4;else if(!demo)startDemo();}
 held=touch;
 if(menu){drawMenu();return;}
 if(demo){nightShift=midnightDemo;long t=(long)(millis()-demoStart)-10000;update(t);render(t,true);if(t>=longest+4000+(midnightJob?8000:0)){demo=false;initialized=false;midnightJob=false;}return;}
 byte real[4];masks(now.tm_hour,now.tm_min,real);
 if(!initialized){memcpy(currentMask,real,4);resetStock();minuteID=id;initialized=true;working=false;prepared=false;midnightJob=false;}
 if(id!=minuteID){if(working)update(longest+4000);if(id!=minuteID+1){memcpy(currentMask,real,4);resetStock();}prepare(real);midnightJob=now.tm_hour==0&&now.tm_min==0;minuteID=id;working=true;prepared=false;}
 if(working){update(ms);render(ms,true);if(ms>=longest+4000+(midnightJob?8000:0)){memcpy(currentMask,real,4);resetStock();working=false;midnightJob=false;}return;}
 if(ms>=50000){if(!prepared){time_t future=tv.tv_sec+60-now.tm_sec;struct tm n;localtime_r(&future,&n);byte next[4];masks(n.tm_hour,n.tm_min,next);prepare(next);prepared=true;}render(ms-60000,true);}else render(0,false);
}
