/* RoRacer '93: original track layouts, vehicles, textures and software renderer. */
#include "racer.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PI 3.14159265f
#define N 256
#define M 64
#define NEAR 0.75f
typedef struct {float x,y,z;} V;
typedef struct { V p; float u,v; } Vertex;
typedef struct {float x,y,q,u,v;} Screen;
typedef struct {V p,f,r;} Pose;
enum { ROAD,CURB,GRASS,SAND,ROCK,WATER,CONCRETE,WALL,WINDOW,ROOF,TRUNK,LEAF,TIRE,RIM,GLASS,TAIL,LAMP,PAINT0,PAINT1,PAINT2,PAINT3,PAINT4,PAINT5,COUNT };
uint16_t frame[W*H];
static uint32_t depth[W*H];
static uint16_t tex[COUNT][8][M*M];
static V nodes[3][N];
static float arc[3][N+1], length[3];
static V eye,forward,right,up;
static int track, camera,quality,triangles,finished,lap;
static float dist,velocity,lane,sidevel,slip,race_time;
static unsigned oldkeys;
static float rival[6],rival_lane[6];
static const char *names[]={"AZURE COAST","ALPINE RUSH","MIDNIGHT METRO"};
static V vec(float x,float y,float z){return (V){x,y,z};}
static V add(V a,V b){return vec(a.x+b.x,a.y+b.y,a.z+b.z);}
static V sub(V a,V b){return vec(a.x-b.x,a.y-b.y,a.z-b.z);}
static V mul(V a,float s){return vec(a.x*s,a.y*s,a.z*s);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return vec(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static float norm(V a){return sqrtf(dot(a,a));}
static V unit(V a){float n=norm(a);return n>0.0001f?mul(a,1/n):vec(0,0,1);}
static float clamp(float a,float lo,float hi){return a<lo?lo:a>hi?hi:a;}
static uint16_t rgb(int r,int g,int b){return (uint16_t)((r>>3)<<11|(g>>2)<<5|(b>>3));}
static uint16_t shade565(uint16_t c,int s){return (uint16_t)((((c>>11)*s/7)<<11)|((((c>>5)&63)*s/7)<<5)|((c&31)*s/7));}
static unsigned hash(unsigned x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
static int sat(int n){return n<0?0:n>255?255:n;}
static void textures(void){
 static const int base[COUNT][3]={{80,82,85},{220,221,209},{83,124,69},{184,159,105},{111,108,103},{32,110,150},{140,144,148},{142,139,122},{57,80,115},{119,75,62},{102,73,44},{35,91,53},{28,30,34},{170,182,190},{42,66,86},{222,32,36},{245,226,158},{235,167,42},{191,41,43},{35,113,196},{224,225,219},{99,60,167},{27,152,119}};
 for(int k=0;k<COUNT;k++)for(int y=0;y<M;y++)for(int x=0;x<M;x++){
  int n=(int)(hash(x+y*64+k*4096)%19)-9,r=base[k][0],g=base[k][1],b=base[k][2];
  if(k==ROAD){n/=2;if(x<2||x>61){r=224;g=225;b=216;}else if((abs(x-21)<1||abs(x-42)<1)&&y<31){r=213;g=215;b=199;}else if(x==20||x==43)n-=9;}
  if(k==CURB&&y<32){r=190;g=38;b=37;}
  if(k==ROCK)n+=((x/7+y/9)%2)*16-8;
  if(k==WATER)n+=(int)(7*sinf(y*.6f+x*.14f));
  if(k==CONCRETE||k==WALL){if(y%16==0||((x+(y/16%2)*16)%32==0)){r-=28;g-=26;b-=25;}}
  if(k==WINDOW){if(x%16<3||y%16<3){r=94;g=99;b=103;}else if((x/16+y/16)%3==0){r=221;g=185;b=105;}else{r+=y%16;g+=y%16;b+=y%16;}}
  if(k==TIRE)n-=((x+y*2)%8<2)*13;
  if(k==RIM){float ang=atan2f(y-31.5f,x-31.5f),rad=hypotf(x-31.5f,y-31.5f);if(rad>8&&rad<27&&cosf(ang*5)<0.35f){r=44;g=49;b=55;}}
  if(k==GLASS){n+=(63-y)/3;if((x+y)%37<2)n+=12;}
  if(k==TAIL||k==LAMP)n+=(x%8<2)?-40:8;
  if(k>=PAINT0)n=(63-y)/4-7;
  uint16_t c=rgb(sat(r+n),sat(g+n),sat(b+n));
  for(int s=0;s<8;s++)tex[k][s][y*64+x]=shade565(c,s);
 }
}
static V path(int k,float a){
 float rr=1;
 if(k==0){rr=1+.13f*cosf(3*a)+.06f*sinf(5*a);return vec(250*rr*cosf(a),3+3*sinf(2*a),205*rr*sinf(a));}
 if(k==1){rr=1+.19f*cosf(5*a)+.06f*sinf(7*a);return vec(295*rr*cosf(a),20+12*sinf(3*a)+7*cosf(5*a),245*rr*sinf(a));}
 rr=1+.12f*cosf(4*a);return vec(285*rr*cosf(a)+30*sinf(3*a),8+5*sinf(2*a),270*rr*sinf(a));
}
static void tracks_init(void){
 for(int k=0;k<3;k++){arc[k][0]=0;for(int i=0;i<N;i++)nodes[k][i]=path(k,i*2*PI/N);
 for(int i=0;i<N;i++){arc[k][i+1]=arc[k][i]+norm(sub(nodes[k][(i+1)%N],nodes[k][i]));}length[k]=arc[k][N];}
}
static float wrapdist(float s){while(s<0)s+=length[track];while(s>=length[track])s-=length[track];return s;}
static Pose pose(float s){
 s=wrapdist(s);int lo=0,hi=N;while(lo+1<hi){int m=(lo+hi)/2;if(arc[track][m]<=s)lo=m;else hi=m;}
 V a=nodes[track][lo],b=nodes[track][(lo+1)%N];
 float t=(s-arc[track][lo])/(arc[track][lo+1]-arc[track][lo]);
 V fa=unit(sub(b,nodes[track][(lo+N-1)%N])),fb=unit(sub(nodes[track][(lo+2)%N],a));
 V f=unit(add(mul(fa,1-t),mul(fb,t)));
 return (Pose){add(a,mul(sub(b,a),t)),f,unit(cross(vec(0,1,0),f))};
}
static V off(Pose p,float x,float y,float z){return add(p.p,add(add(mul(p.r,x),vec(0,y,0)),mul(p.f,z)));}
static Vertex vert(V p,float u,float v){return (Vertex){p,u,v};}
static Vertex view(Vertex a){V d=sub(a.p,eye);a.p=vec(dot(d,right),dot(d,up),dot(d,forward));return a;}
static Vertex lerp(Vertex a,Vertex b,float t){return vert(add(a.p,mul(sub(b.p,a.p),t)),a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t);}
static Screen project(Vertex a){float q=1/a.p.z;return (Screen){160+166*a.p.x*q,113-166*a.p.y*q,q,a.u*q,a.v*q};}
static Screen mixs(Screen a,Screen b,float t){return (Screen){a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.q+(b.q-a.q)*t,a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t};}
static void span(int y,Screen l,Screen r,const uint16_t *texture){
 if(l.x>r.x){Screen t=l;l=r;r=t;}
 float width=r.x-l.x;if(width<.0001f)return;
 int x0=(int)ceilf(l.x-.5f),x1=(int)ceilf(r.x-.5f);
 if(x0<0)x0=0;
 if(x1>W)x1=W;
 if(x0>=x1)return;
 float inv=1/width,dq=(r.q-l.q)*inv,du=(r.u-l.u)*inv,dv=(r.v-l.v)*inv;
 float start=x0+.5f-l.x,q=l.q+dq*start,u=l.u+du*start,v=l.v+dv*start;
 int i=y*W+x0;
 /* Reciprocal depth is interpolated for each pixel. UV perspective divide
    per pixel in detail mode; interpolate within 8 pixels in fast mode. */
 int chunk=quality?1:8;
 for(int x=x0;x<x1;){
  int n=x1-x;if(n>chunk)n=chunk;
  float q2=q+dq*n,u2=u+du*n,v2=v+dv*n;
  int U=(int)(u/q*65536),T=(int)(v/q*65536);
  int dU=0,dT=0;
  if(n>1){int U2=(int)(u2/q2*65536),T2=(int)(v2/q2*65536);dU=(U2-U)/n;dT=(T2-T)/n;}
  int dQ=(int)(dq*16777216.f);int Q=(int)(q*16777216.f);
  for(int j=0;j<n;j++,i++,U+=dU,T+=dT,Q+=dQ){
   if(Q>0&&(uint32_t)Q>depth[i]){depth[i]=(uint32_t)Q;frame[i]=texture[(((unsigned)T>>16)&63)*64+(((unsigned)U>>16)&63)];}
  }x+=n;q=q2;u=u2;v=v2;
 }
}
static void raster(Screen a,Screen b,Screen c,const uint16_t *texture){
 if(a.y>b.y){Screen t=a;a=b;b=t;}if(b.y>c.y){Screen t=b;b=c;c=t;}if(a.y>b.y){Screen t=a;a=b;b=t;}
 if(c.y-a.y<.001f)return;
 int y0=(int)ceilf(a.y-.5f),y1=(int)ceilf(c.y-.5f);if(y0<0)y0=0;if(y1>H)y1=H;if(y0>=y1)return;
 if(fmaxf(a.x,fmaxf(b.x,c.x))<0||fminf(a.x,fminf(b.x,c.x))>=W)return;
 triangles++;
 for(int y=y0;y<y1;y++){
  float yy=y+.5f;
  Screen l=mixs(a,c,(yy-a.y)/(c.y-a.y)),r;
  if(yy<b.y&&b.y>a.y)r=mixs(a,b,(yy-a.y)/(b.y-a.y));
  else if(c.y>b.y)r=mixs(b,c,(yy-b.y)/(c.y-b.y));else continue;
  span(y,l,r,texture);
 }
}
static void triangle(Vertex a,Vertex b,Vertex c,int material,int light){
 Vertex p[3]={view(a),view(b),view(c)},out[4];int n=0;
 for(int i=0;i<3;i++){Vertex v=p[i],w=p[(i+1)%3];int inside=v.p.z>=NEAR,next=w.p.z>=NEAR;if(inside)out[n++]=v;if(inside!=next)out[n++]=lerp(v,w,(NEAR-v.p.z)/(w.p.z-v.p.z));}
 if(n<3)return;
 float z=(out[0].p.z+out[1].p.z+out[2].p.z)/3;
 if(z>310)return;
 int shade=light-(int)(z/95);if(track==2&&material!=WINDOW&&material!=LAMP&&material!=TAIL)shade--;if(shade<2)shade=2;if(shade>7)shade=7;
 for(int i=1;i<n-1;i++)raster(project(out[0]),project(out[i]),project(out[i+1]),tex[material][shade]);
}
static void quad_uv(V a,V b,V c,V d,int mat,int light,float us,float vs){
 Vertex A=vert(a,0,0),B=vert(b,us,0),C=vert(c,us,vs),D=vert(d,0,vs);
 triangle(A,B,C,mat,light);triangle(A,C,D,mat,light);
}
static void quad(V a,V b,V c,V d,int mat,int light){quad_uv(a,b,c,d,mat,light,63,63);}
static void tri(V a,V b,V c,int mat,int light){triangle(vert(a,0,63),vert(b,32,0),vert(c,63,63),mat,light);}
static void box(V p,float x,float y,float z,int m,int roof){
 V a=add(p,vec(-x,0,-z)),b=add(p,vec(x,0,-z)),c=add(p,vec(x,0,z)),d=add(p,vec(-x,0,z));
 V A=add(a,vec(0,y,0)),B=add(b,vec(0,y,0)),C=add(c,vec(0,y,0)),D=add(d,vec(0,y,0));
 quad(a,b,B,A,m,6);quad(b,c,C,B,m,5);quad(c,d,D,C,m,6);quad(d,a,A,D,m,5);quad(A,B,C,D,roof,7);
}
static void tree(V p,float h,int pine){
 box(p,.22f,h*.55f,.22f,TRUNK,TRUNK);
 if(pine){for(int i=0;i<2;i++){V top=add(p,vec(0,h*(.8f+i*.22f),0));float r=h*(.26f-i*.07f);V a=add(p,vec(-r,h*(.25f+i*.28f),-r)),b=add(p,vec(r,h*(.25f+i*.28f),-r)),c=add(p,vec(r,h*(.25f+i*.28f),r)),d=add(p,vec(-r,h*(.25f+i*.28f),r));tri(a,top,b,LEAF,6);tri(b,top,c,LEAF,5);tri(c,top,d,LEAF,7);tri(d,top,a,LEAF,5);}}
 else{V top=add(p,vec(0,h*.88f,0));for(int i=0;i<6;i++){float a=i*PI/3;V tip=add(top,vec(cosf(a)*h*.43f,-h*.2f,sinf(a)*h*.43f));V v=add(top,vec(cosf(a+.6f)*h*.17f,.19f,sinf(a+.6f)*h*.17f));tri(top,v,tip,LEAF,7);v=add(top,vec(cosf(a-.6f)*h*.17f,.19f,sinf(a-.6f)*h*.17f));tri(top,tip,v,LEAF,6);}}
}
static int tunnel(float s){float f=wrapdist(s)/length[track];return track==0?(f>.19f&&f<.235f):track==1?(f>.48f&&f<.54f):(f>.65f&&f<.72f);}
static void distant(void){
 for(int i=0;i<32;i++){
  float a=i*2*PI/32;unsigned r=hash(i+track*123);
  float rad=track==1?420:track==2?380:375;
  V p=vec(rad*cosf(a),track==1?8:0,rad*sinf(a));
  V delta=sub(p,eye);if(dot(delta,forward)<0||norm(delta)>340)continue;
  if(track==2){box(p,12+r%13,25+r%69,12,WINDOW,ROOF);}
  else if(track==1||i%5==0){
   float w=track==1?65:45,h=track==1?47+r%60:18+r%21;
   V A=add(p,vec(-w,0,-w)),B=add(p,vec(w,0,-w)),C=add(p,vec(w,0,w)),D=add(p,vec(-w,0,w)),T=add(p,vec(9,h,-12));
   tri(A,T,B,ROCK,6);tri(B,T,C,ROCK,5);tri(C,T,D,ROCK,6);tri(D,T,A,ROCK,5);
   if(track==1){V a=add(T,mul(sub(A,T),.28f)),b=add(T,mul(sub(B,T),.28f)),c=add(T,mul(sub(C,T),.28f)),d=add(T,mul(sub(D,T),.28f));V peak=add(T,vec(0,.08f,0));tri(a,peak,b,CONCRETE,7);tri(b,peak,c,CONCRETE,7);tri(c,peak,d,CONCRETE,7);tri(d,peak,a,CONCRETE,7);}
  }
 }
}
static void world(void){
 float step=quality?7:10;
 float first=floorf((dist-25)/step)*step;
 for(int i=0;i<(quality?38:24);i++){
  float s=first+i*step;Pose a=pose(s),b=pose(s+step);
  V l=off(a,-7,0,0),r=off(a,7,0,0),L=off(b,-7,0,0),R=off(b,7,0,0);
  quad_uv(l,r,R,L,ROAD,7,63,63);
  for(int k=-1;k<=1;k+=2){
   quad(off(a,k*7,.03f,0),off(a,k*7.65f,.08f,0),off(b,k*7.65f,.08f,0),off(b,k*7,.03f,0),CURB,7);
   int ground=track==0?(k==1?SAND:GRASS):track==1?GRASS:CONCRETE;
   quad_uv(off(a,k*7.65f,-.04f,0),off(a,k*24,-.4f,0),off(b,k*24,-.4f,0),off(b,k*7.65f,-.04f,0),ground,7,127,63);
   float yy=track==1?17+13*sinf(s*.035f+k):track==0&&k==1?-1.9f:-.6f;
   float yb=track==1?17+13*sinf((s+step)*.035f+k):yy;
   quad_uv(off(a,k*24,-.4f,0),off(a,k*85,yy,0),off(b,k*85,yb,0),off(b,k*24,-.4f,0),track==0&&k==1?WATER:track==1?ROCK:ground,6,191,63);
   if(tunnel(s)){quad(off(a,k*8,0,0),off(b,k*8,0,0),off(b,k*8,6.5f,0),off(a,k*8,6.5f,0),WALL,5);}
   else if(track!=0||k==1){quad(off(a,k*8.2f,.28f,0),off(b,k*8.2f,.28f,0),off(b,k*8.2f,.65f,0),off(a,k*8.2f,.65f,0),CONCRETE,6);}
  }
  if(tunnel(s))quad(off(a,-8,6.5f,0),off(a,8,6.5f,0),off(b,8,6.5f,0),off(b,-8,6.5f,0),CONCRETE,5);
 }
 float stride=quality?19:30;
 first=floorf((dist-18)/stride)*stride;
 for(int i=0;i<(quality?13:8);i++){
  float s=first+i*stride;Pose p=pose(s);unsigned rnd=hash((unsigned)(wrapdist(s)/stride)+track*999);
  if(tunnel(s)){for(int k=-1;k<=1;k+=2){V a=off(p,k*5,6.42f,0),b=off(p,k*5,6.42f,3);quad(add(a,mul(p.r,-.35f)),add(a,mul(p.r,.35f)),add(b,mul(p.r,.35f)),add(b,mul(p.r,-.35f)),LAMP,7);}continue;}
  for(int k=-1;k<=1;k+=2){V at=off(p,k*(13+(rnd%5)),0,0);
   if(track==2){box(off(p,k*(24+rnd%7),0,0),5+rnd%4,15+rnd%31,6,WINDOW,ROOF);box(at,.15f,6,.15f,CONCRETE,CONCRETE);box(add(at,vec(0,6,0)),.65f,.25f,.65f,LAMP,LAMP);}
   else if(track==0){if(k==-1&&rnd%4==0)box(off(p,-24,0,0),5,5,6,WALL,ROOF);else tree(at,6+rnd%3,0);}
   else {tree(at,6+rnd%5,1);if(rnd%3==0){V a=off(p,k*35,0,-13),b=off(p,k*63,0,-13),c=off(p,k*63,0,13),d=off(p,k*35,0,13),peak=off(p,k*49,15+rnd%13,0);tri(a,peak,b,ROCK,6);tri(b,peak,c,ROCK,5);tri(c,peak,d,ROCK,6);tri(d,peak,a,ROCK,5);}}
  }
 }
}
/* Mesh in car-local coordinates, all parts are actual 3D faces. */
static V carpt(Pose p,float x,float y,float z){return off(p,x,y+.06f,z);}
static void cq(Pose p,V a,V b,V c,V d,int m,int l){quad(carpt(p,a.x,a.y,a.z),carpt(p,b.x,b.y,b.z),carpt(p,c.x,c.y,c.z),carpt(p,d.x,d.y,d.z),m,l);}
static void car(Pose p,int paint){
 const float z[]={-2.15f,-1.72f,-.68f,.78f,1.73f,2.18f};
 const float w[]={.79f,.99f,1.02f,1.02f,.96f,.78f};
 const float h[]={.85f,.94f,1.01f,.97f,.79f,.67f};
 V a[6][4];
 for(int i=0;i<6;i++){a[i][0]=vec(-w[i]*.91f,.27f,z[i]);a[i][1]=vec(-w[i],h[i],z[i]);a[i][2]=vec(w[i],h[i],z[i]);a[i][3]=vec(w[i]*.91f,.27f,z[i]);}
 for(int i=0;i<5;i++){cq(p,a[i][0],a[i+1][0],a[i+1][1],a[i][1],paint,5);cq(p,a[i][1],a[i+1][1],a[i+1][2],a[i][2],paint,7);cq(p,a[i][2],a[i+1][2],a[i+1][3],a[i][3],paint,6);}
 cq(p,a[0][0],a[0][1],a[0][2],a[0][3],paint,6);cq(p,a[5][0],a[5][1],a[5][2],a[5][3],paint,7);
 V A=vec(-.89f,.98f,-1.38f),B=vec(.89f,.98f,-1.38f),C=vec(.85f,.96f,1.2f),D=vec(-.85f,.96f,1.2f);
 V E=vec(-.68f,1.49f,-.79f),F=vec(.68f,1.49f,-.79f),G=vec(.65f,1.46f,.43f),J=vec(-.65f,1.46f,.43f);
 cq(p,A,B,F,E,GLASS,6);cq(p,C,D,J,G,GLASS,7);cq(p,A,E,J,D,GLASS,6);cq(p,B,C,G,F,GLASS,5);cq(p,E,F,G,J,paint,7);
 for(int k=-1;k<=1;k+=2){
  cq(p,vec(k*.25f,.50f,-2.16f),vec(k*.75f,.50f,-2.16f),vec(k*.75f,.76f,-2.16f),vec(k*.25f,.76f,-2.16f),TAIL,7);
  cq(p,vec(k*.30f,.48f,2.19f),vec(k*.75f,.48f,2.19f),vec(k*.75f,.64f,2.19f),vec(k*.30f,.64f,2.19f),LAMP,7);
  cq(p,vec(k*1.025f,.66f,-.13f),vec(k*1.025f,.66f,.14f),vec(k*1.025f,.71f,.14f),vec(k*1.025f,.71f,-.13f),GLASS,6);
  for(int j=-1;j<=1;j+=2){
   float zz=j*1.35f;int seg=quality?12:8;
   V center=carpt(p,k*1.11f,.37f,zz);
   for(int i=0;i<seg;i++){float t=i*2*PI/seg,u=(i+1)*2*PI/seg;float yy=.37f+.36f*cosf(t),yn=.37f+.36f*cosf(u),za=zz+.36f*sinf(t),zb=zz+.36f*sinf(u);
    V v=carpt(p,k*1.11f,yy,za),w2=carpt(p,k*1.11f,yn,zb);
    quad(v,w2,carpt(p,k*.80f,yn,zb),carpt(p,k*.80f,yy,za),TIRE,5);
    triangle(vert(center,32,32),vert(v,32+31*sinf(t),32+31*cosf(t)),vert(w2,32+31*sinf(u),32+31*cosf(u)),RIM,7);
   }
  }
 }
 /* Rear aero wing, mounts, bumper trim and dark lower sill. */
 cq(p,vec(-.96f,1.11f,-2.11f),vec(.96f,1.11f,-2.11f),vec(.96f,1.11f,-1.66f),vec(-.96f,1.11f,-1.66f),paint,7);
 cq(p,vec(-.96f,1.04f,-2.11f),vec(.96f,1.04f,-2.11f),vec(.96f,1.11f,-2.11f),vec(-.96f,1.11f,-2.11f),paint,5);
 for(int k=-1;k<=1;k+=2){
  cq(p,vec(k*.65f,.87f,-1.96f),vec(k*.65f,.87f,-1.77f),vec(k*.65f,1.11f,-1.77f),vec(k*.65f,1.11f,-1.96f),TIRE,6);
  cq(p,vec(k*.99f,.31f,-.95f),vec(k*.99f,.31f,.95f),vec(k*.99f,.40f,.95f),vec(k*.99f,.40f,-.95f),TIRE,6);
 }
 cq(p,vec(-.76f,.30f,-2.16f),vec(.76f,.30f,-2.16f),vec(.76f,.39f,-2.16f),vec(-.76f,.39f,-2.16f),TIRE,5);
 cq(p,vec(-.20f,.42f,-2.17f),vec(.20f,.42f,-2.17f),vec(.20f,.57f,-2.17f),vec(-.20f,.57f,-2.17f),LAMP,6);
 cq(p,vec(-.50f,.29f,2.20f),vec(.50f,.29f,2.20f),vec(.50f,.43f,2.20f),vec(-.50f,.43f,2.20f),TIRE,6);
}
static void rect(int x,int y,int w,int h,uint16_t c){for(int j=y;j<y+h;j++)if(j>=0&&j<H)for(int i=x;i<x+w;i++)if(i>=0&&i<W)frame[j*W+i]=c;}
/* Compact original bitmap font (5x7, five low bits per row). */
static const unsigned char font[37][7]={
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},{0,0,4,0,4,0,0}};
static void label(int x,int y,const char *s,int size,uint16_t c){for(;*s;s++,x+=6*size){int idx=*s>='0'&&*s<='9'?*s-'0':*s>='A'&&*s<='Z'?*s-'A'+10:*s==':'?36:-1;if(idx>=0){for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(font[idx][j]&(16>>i))rect(x+i*size,y+j*size,size,size,c);}else if(*s=='.')rect(x+2*size,y+6*size,size,size,c);else if(*s=='/')for(int j=0;j<6;j++)rect(x+(5-j)*size,y+j*size,size,size,c);}}
void game_reset(int t){
 track=(t+3)%3;dist=0;velocity=0;lane=0;sidevel=0;slip=0;race_time=0;lap=1;finished=0;
 for(int i=0;i<6;i++){rival[i]=15+i*12;rival_lane[i]=(i%3-1)*3.7f;}
}
void game_init(void){textures();tracks_init();camera=0;quality=1;oldkeys=0;game_reset(0);}
void game_step(unsigned keys,float seconds){
 unsigned hit=keys&~oldkeys;oldkeys=keys;
 if(hit&TRACK)game_reset(track+1);
 if(hit&RESTART)game_reset(track);
 if(hit&CAMERA)camera^=1;
 if(hit&QUALITY)quality^=1;
 if(finished)return;
 /* Small substeps make drift and collisions consistent at changing FPS. */
 float tt=clamp(seconds,0,.75f);race_time+=seconds;
 while(tt>0){float dt=fminf(tt,.025f);tt-=dt;
  int steer=!!(keys&RIGHT)-!!(keys&LEFT);int drifting=(keys&DRIFT)&&velocity>12;
  float accel=(keys&GAS)?(19-velocity*.15f):-5.6f;if(keys&BRAKE)accel-=32;
  if(fabsf(lane)>6.3f)accel-=12;
  velocity=clamp(velocity+accel*dt,0,72);
  Pose a=pose(dist),b=pose(dist+13);
  float corner=dot(b.f,a.r);
  float target=steer*(drifting?14:8)*fminf(velocity/15,1)-corner*velocity*.30f;
  sidevel+=(target-sidevel)*fminf(dt*(drifting?2.1f:7),1);
  lane+=sidevel*dt;slip+=(steer*(drifting?.46f:.14f)-slip)*fminf(dt*5,1);
  if(fabsf(lane)>8.5f){lane=clamp(lane,-8.5f,8.5f);sidevel*=-.25f;velocity*=1-dt*1.8f;}
  dist+=velocity*dt;
  for(int i=0;i<6;i++){float want=39+i*2.2f;Pose c=pose(rival[i]),d=pose(rival[i]+20);want-=fabsf(dot(d.f,c.r))*14;rival[i]+=want*dt;
   float gap=rival[i]-dist;while(gap>length[track]/2)gap-=length[track];while(gap<-length[track]/2)gap+=length[track];
   if(fabsf(gap)<3.7f&&fabsf(lane-rival_lane[i])<1.85f){velocity=fmaxf(0,velocity-25*dt);sidevel+=(lane>=rival_lane[i]?1:-1)*dt*14;}
  }
  lap=(int)(dist/length[track])+1;if(lap>=4){lap=3;finished=1;break;}
 }
}
static Pose vehicle(float distance,float lateral,float yaw){
 Pose p=pose(distance);p.p=off(p,lateral,0,0);V f=p.f,r=p.r;p.f=unit(add(mul(f,cosf(yaw)),mul(r,sinf(yaw))));p.r=unit(cross(vec(0,1,0),p.f));return p;
}
void game_render(float fps){
 Pose p=vehicle(dist,lane,slip),base=pose(dist);
 eye=camera?off(p,0,1.0f,1.75f):off(p,0,3.25f,-6.8f);
 V aim=camera?off(base,lane*.7f,1.0f,23):off(base,lane*.60f,1.0f,13);
 forward=unit(sub(aim,eye));right=unit(cross(vec(0,1,0),forward));up=unit(cross(forward,right));
 int night=track==2;for(int y=0;y<H;y++){float t=clamp(y/135.f,0,1);uint16_t color=night?rgb(13+(int)(20*t),16+(int)(18*t),40+(int)(25*t)):rgb(69+(int)(125*t),143+(int)(65*t),208+(int)(28*t));for(int x=0;x<W;x++)frame[y*W+x]=color;}
 memset(depth,0,sizeof depth);triangles=0;
 distant();world();
 for(int i=0;i<6;i++){Pose other=vehicle(rival[i],rival_lane[i],0);V d=sub(other.p,eye);if(dot(d,forward)>1&&norm(d)<180)car(other,PAINT1+i%5);}
 if(!camera)car(p,PAINT0);
 char buf[64];uint16_t white=rgb(238,241,244),gold=rgb(255,191,79),dark=rgb(16,22,30);
 rect(0,0,W,19,dark);label(5,5,names[track],1,white);snprintf(buf,sizeof buf,"LAP %d/3",lap);label(139,5,buf,1,gold);snprintf(buf,sizeof buf,"FPS %d",(int)(fps+.5f));label(251,5,buf,1,white);
 rect(0,211,320,29,dark);snprintf(buf,sizeof buf,"%03d KMH",(int)(velocity*3.6f));label(6,216,buf,2,gold);
 snprintf(buf,sizeof buf,"%02d:%05.2f",(int)(race_time/60),fmodf(race_time,60));label(208,215,buf,1,white);
 snprintf(buf,sizeof buf,"TRI %d",triangles);label(208,227,buf,1,white);
 int rank=1;for(int i=0;i<6;i++)if(rival[i]>dist)rank++;snprintf(buf,sizeof buf,"POS %d/7",rank);label(119,216,buf,1,white);
 rect(114,235,84,3,rgb(46,50,56));rect(114,235,(int)(84*velocity/72),3,gold);
 if(fabsf(slip)>.19f)label(139,226,"DRIFT",1,gold);else label(139,226,quality?"HQ":"FAST",1,white);
 if(finished){rect(65,85,190,55,dark);label(118,92,"FINISH",2,gold);label(82,119,"3 TO RESTART",1,white);}
}
int game_triangles(void){return triangles;}
int game_track(void){return track;}

int game_finished(void){return finished;}
float game_lane(void){return lane;}
