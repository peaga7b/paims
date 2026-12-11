// P'Aims (ex-MiraLab) v3.1 — treino de mira estilo Aim Lab para CS2 (raylib)
#include "raylib.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "updater.h"
#define APPVER "3.8.0"

#define D2R 0.017453292f
#define R2D 57.29578f
#define RDIST 20.0f
#define MAXP 60000
#define MAXL 200000
#define MAXS 500
#define NM 9

/* tema preto e azul */
static const Color BG={6,8,12,255},SIDE={10,13,19,255},PANEL={13,17,24,255},CARD={18,24,34,255},LINEC={30,40,56,255},
 INK={230,237,243,255},MUTE={125,140,160,255},BLU={47,129,247,255},BLU2={124,196,255,255},BAD={255,128,128,255},FIELD={8,11,16,255};
static const Color XPAL[8]={{0,229,255,255},{255,255,255,255},{50,250,50,255},{250,250,50,255},{255,61,245,255},{250,50,50,255},{124,196,255,255},{47,129,247,255}};
/* ids salvos: 0 grid 1 six 2 micro 3 track 4 microgrid 5 headshot */
static const char*MNAME[NM]={"Gridshot","Sixshot","Microshot","Tracking","Microgrid","Headshot","Movshot","Flick 180","Switch"};
static const char*MTAG[NM]={"Flick e velocidade","Flick com precisão","Microajuste","Rastreio","Micro click","Linha da cabeça","Clique em movimento","Flick largo","Troca de alvo"};
static const char*MDESC[NM]={"3 alvos numa grade 5x5. Mate o mais rápido possível.","6 alvos espalhados. Velocidade sem errar.","Alvo minúsculo perto da mira. Ajuste fino.",
 "Alvo em strafe. Segure a mira em cima.","3 alvos pequenos e colados. Matou um, nasce outro.","Boneco na altura da cabeça. Flick só na horizontal.",
 "4 alvos andando pela parede. Clique neles em movimento.","Um alvo por vez, até 90° pros lados. Vire e clique.","3 alvos andando. Segure o tiro em cima até cair e troque."};
static const int ORD[NM]={0,1,7,4,2,6,5,3,8};
static const char*MABB[NM]={"G","6","m","T","mg","H","mv","180","sw"};

typedef struct{float sens;int dpi;int xr,xg,xb,xa;float xl,xw,xgap;int xref,xo,xd,xt,fps,rest;}Cfg;
typedef struct{long long t;int id,mode;float sens,score,acc,f,conf,ttk;int kills;float tp;int sig;}Sess;
typedef struct{long long t;float A,B,diff,lo,hi;int n;float pr[8];int pm[8];}TRec;
typedef struct{int phase;float baseSens,trialSens,sugSens;int baseStart,trialStart,cooldown,lastDir,lastKept;float vPerf,vCalB,vCalT;}Adv;
typedef struct{long long t;float from,to,perf;int kept;}Change;
typedef struct{long long t;int done;float min;int tot;}PlRun;
static Cfg C={1.0f,800,0,229,255,255,6,2,1,1080,1,0,0,1,1};
static Sess SS[MAXS];static int ns,totalS;
static Adv A={0};
static Change CH[20];static int nch;
static PlRun PR[20];static int npr;
static TRec TR[30];static int ntr;static long long lockUntil,decidedT;
static int best[NM]={-1,-1,-1,-1,-1,-1,-1,-1,-1};
static char cfgPath[1024];

static void SaveCfg(void){FILE*f=fopen(cfgPath,"w");if(!f)return;
 fprintf(f,"cfg3 %f %d %d %d %d %d %f %f %f %d %d %d %d %d %d\n",C.sens,C.dpi,C.xr,C.xg,C.xb,C.xa,C.xl,C.xw,C.xgap,C.xref,C.xo,C.xd,C.xt,C.fps,C.rest);
 fprintf(f,"best");for(int i=0;i<NM;i++)fprintf(f," %d",best[i]);fprintf(f,"\n");
 fprintf(f,"adv %d %f %f %f %d %d %d %d %d %f %f %f %d\n",A.phase,A.baseSens,A.trialSens,A.sugSens,A.baseStart,A.trialStart,A.cooldown,A.lastDir,A.lastKept,A.vPerf,A.vCalB,A.vCalT,totalS);
 for(int i=0;i<nch;i++)fprintf(f,"ch %lld %f %f %f %d\n",CH[i].t,CH[i].from,CH[i].to,CH[i].perf,CH[i].kept);
 for(int i=0;i<npr;i++)fprintf(f,"pl %lld %d %f %d\n",PR[i].t,PR[i].done,PR[i].min,PR[i].tot);
 for(int i=0;i<ns;i++){Sess*s=&SS[i];fprintf(f,"s %lld %d %d %f %f %f %f %f %f %d %f %d\n",s->t,s->id,s->mode,s->sens,s->score,s->acc,s->f,s->conf,s->ttk,s->kills,s->tp,s->sig);}
 fprintf(f,"lock %lld %lld\n",lockUntil,decidedT);
 for(int i=0;i<ntr;i++){TRec*r=&TR[i];fprintf(f,"tr %lld %f %f %f %f %f %d",r->t,r->A,r->B,r->diff,r->lo,r->hi,r->n);for(int k=0;k<8;k++)fprintf(f," %f %d",r->pr[k],r->pm[k]);fprintf(f,"\n");}
 fclose(f);}
static void LoadCfg(void){FILE*f=fopen(cfgPath,"r");if(!f){A.baseSens=C.sens;return;}char ln[512];
 while(fgets(ln,sizeof ln,f)){char tag[16];if(sscanf(ln,"%15s",tag)!=1)continue;const char*r=ln+strlen(tag);
  if(!strcmp(tag,"cfg3"))sscanf(r,"%f %d %d %d %d %d %f %f %f %d %d %d %d %d %d",&C.sens,&C.dpi,&C.xr,&C.xg,&C.xb,&C.xa,&C.xl,&C.xw,&C.xgap,&C.xref,&C.xo,&C.xd,&C.xt,&C.fps,&C.rest);
  else if(!strcmp(tag,"cfg"))sscanf(r,"%f %d",&C.sens,&C.dpi);
  else if(!strcmp(tag,"best")){const char*p=r;for(int i=0;i<NM;i++){int o2=0;if(sscanf(p,"%d%n",&best[i],&o2)<1)break;p+=o2;}}
  else if(!strcmp(tag,"adv"))sscanf(r,"%d %f %f %f %d %d %d %d %d %f %f %f %d",&A.phase,&A.baseSens,&A.trialSens,&A.sugSens,&A.baseStart,&A.trialStart,&A.cooldown,&A.lastDir,&A.lastKept,&A.vPerf,&A.vCalB,&A.vCalT,&totalS);
  else if(!strcmp(tag,"ch")&&nch<20){if(sscanf(r,"%lld %f %f %f %d",&CH[nch].t,&CH[nch].from,&CH[nch].to,&CH[nch].perf,&CH[nch].kept)==5)nch++;}
  else if(!strcmp(tag,"pl")&&npr<20){PR[npr].tot=24;if(sscanf(r,"%lld %d %f %d",&PR[npr].t,&PR[npr].done,&PR[npr].min,&PR[npr].tot)>=3){if(PR[npr].tot<1||PR[npr].tot>24)PR[npr].tot=24;npr++;}}
  else if(!strcmp(tag,"s")&&ns<MAXS){Sess*s=&SS[ns];s->tp=0;s->sig=0;if(sscanf(r,"%lld %d %d %f %f %f %f %f %f %d %f %d",&s->t,&s->id,&s->mode,&s->sens,&s->score,&s->acc,&s->f,&s->conf,&s->ttk,&s->kills,&s->tp,&s->sig)>=10&&s->mode>=0&&s->mode<NM)ns++;}
  else if(!strcmp(tag,"lock"))sscanf(r,"%lld %lld",&lockUntil,&decidedT);
  else if(!strcmp(tag,"tr")&&ntr<30){TRec*q=&TR[ntr];memset(q,0,sizeof *q);int off=0;if(sscanf(r,"%lld %f %f %f %f %f %d%n",&q->t,&q->A,&q->B,&q->diff,&q->lo,&q->hi,&q->n,&off)>=7){const char*p=r+off;for(int k=0;k<8;k++){int o2=0;if(sscanf(p,"%f %d%n",&q->pr[k],&q->pm[k],&o2)<2)break;p+=o2;}if(q->n>8)q->n=8;ntr++;}}}
 fclose(f);
 if(C.sens<=0)C.sens=1;
 if(C.dpi<=0)C.dpi=800;
 if(C.xref<240)C.xref=1080;
 if(ns&&totalS<=SS[ns-1].id)totalS=SS[ns-1].id+1;
 if(A.baseSens<=0)A.baseSens=C.sens;}
static void PushSess(Sess s){if(ns==MAXS){memmove(SS,SS+1,sizeof(Sess)*(MAXS-1));ns--;}SS[ns++]=s;}
static void PushCh(Change c){if(nch==20){memmove(CH,CH+1,sizeof(Change)*19);nch--;}CH[nch++]=c;}
static void PushPl(PlRun p){if(npr==20){memmove(PR,PR+1,sizeof(PlRun)*19);npr--;}PR[npr++]=p;}
static int SameS(float a,float b){return fabsf(a-b)<1e-4f;}

/* ---------- código de mira do CS ---------- */
static const char*DICT="ABCDEFGHJKLMNOPQRSTUVWXYZabcdefhijkmnopqrstuvwxyz23456789";
static int B57(const char*s,int n,unsigned char*out,int bl){memset(out,0,bl);
 for(int i=n-1;i>=0;i--){if(!s[i])return 0;const char*p=strchr(DICT,s[i]);if(!p)return 0;int carry=(int)(p-DICT);
  for(int k=bl-1;k>=0;k--){int v=out[k]*57+carry;out[k]=v&255;carry=v>>8;}if(carry)return 0;}return 1;}
static int Csum(unsigned char*b,int bl){int s=0;for(int i=1;i<bl;i++)s+=b[i];return (s&255)==b[0];}
static char impMsg[200];static Color impCol;
static int ImportCode(const char*raw){
 char s[128];int n=0;for(const char*p=raw;p&&*p&&n<127;p++)if(*p!=' '&&*p!='\n'&&*p!='\r'&&*p!='\t'&&*p!='"')s[n++]=*p;s[n]=0;
 unsigned char b[32];
 if(n==46&&s[0]=='C'&&s[1]=='S'&&strncmp(s,"CSGO-",5)){
  if(!B57(s+2,44,b,32)||!Csum(b,32)||b[1]!=1)return 0;int h=b[2]|(b[3]<<8);if(!h)return 0;if(h<240)h=240;
  int style=b[4]&0x1f;C.xd=(b[4]&0x40)?1:0;C.xt=(b[4]&0x80)?1:0;C.xr=b[5];C.xg=b[6];C.xb=b[7];C.xa=b[8];
  C.xo=(b[13]>>6)?1:0;C.xw=(float)(b[13]&0x3f);short g=(short)(b[14]|(b[15]<<8));C.xgap=g;C.xl=b[16];C.xref=h;
  if(style==6){C.xl=0;C.xd=1;}if(C.xw<1)C.xw=1;
  snprintf(impMsg,200,"Importado (CS2): tamanho %d, espessura %d, espaço %d, base %dp.",(int)C.xl,(int)C.xw,(int)C.xgap,h);return 1;}
 if(!strncmp(s,"CSGO",4)){char c[32];int m=0;for(int i=4;s[i]&&m<31;i++)if(s[i]!='-')c[m++]=s[i];c[m]=0;if(m!=25)return 0;
  if(!B57(c,25,b,18)||!Csum(b,18))return 0;
  if(b[1]==3||b[1]==4){int bits=b[10]|(b[11]<<8)|(b[12]<<16)|(b[13]<<24);int style=b[2]&0xf;
   C.xd=(b[2]&0x40)?1:0;C.xt=(b[2]&0x80)?1:0;C.xr=b[3];C.xg=b[4];C.xb=b[5];C.xa=b[6];C.xgap=b[7];C.xl=b[8];C.xw=(float)((bits>>23)&0x1f);
   int h=b[14]|(b[15]<<8);C.xref=h<240?1080:h;C.xo=b[1]==3?((b[2]&0x20)?1:0):(((b[13]>>4)&3)?1:0);
   if(style==6){C.xl=0;C.xd=1;}if(C.xw<1)C.xw=1;
   snprintf(impMsg,200,"Importado (CS2 antigo): tamanho %d, espessura %d, espaço %d.",(int)C.xl,(int)C.xw,(int)C.xgap);return 1;}
  if(b[1]==1){float gap=(signed char)b[2]/10.f,thk=b[12]/10.f,len=b[14]/10.f;int color=b[10]&7,ae=((b[13]>>4)&4)==4;
   static const unsigned char pre[5][3]={{250,50,50},{50,250,50},{250,250,50},{50,50,250},{50,250,250}};
   if(color<5){C.xr=pre[color][0];C.xg=pre[color][1];C.xb=pre[color][2];}else{C.xr=b[4];C.xg=b[5];C.xb=b[6];}
   C.xa=ae?b[7]:255;C.xo=(b[10]&8)?1:0;C.xd=((b[13]>>4)&1);C.xt=((b[13]>>4)&8)?1:0;
   /* unidades do CS:GO valem pixels numa tela de 480 de altura */
   C.xref=480;C.xl=len;C.xw=thk<.5f?.5f:thk;C.xgap=4+gap-C.xw/2;
   snprintf(impMsg,200,"Importado (CS:GO): tamanho %.1f, espessura %.1f, espaço %.1f.",len,thk,gap);return 1;}}
 return 0;}

/* ---------- conselheiro de sensibilidade ---------- */
typedef struct{int n;float w,f,cons;}Agg;
static Agg Collect(void){Agg g={0};float acc=0;int cnt=0;float fs[10];
 for(int i=ns-1;i>=0&&cnt<10;i--){Sess*s=&SS[i];if(s->id<A.baseStart)break;if(SameS(s->sens,C.sens)&&s->f>0){g.w+=s->conf;acc+=s->conf*logf(s->f);fs[cnt++]=s->f;}}
 g.n=cnt;g.f=g.w>0?expf(acc/g.w):1;int same=0;
 for(int i=0;i<cnt;i++)if((g.f>1&&fs[i]>1.01f)||(g.f<1&&fs[i]<.99f))same++;
 g.cons=cnt?(float)same/cnt:0;return g;}
static int TrialCount(void){int c=0;for(int i=0;i<ns;i++)if(SS[i].id>=A.trialStart&&SameS(SS[i].sens,A.trialSens))c++;return c;}
static void Verdict(void){
 int firstT=-1;for(int i=0;i<ns;i++)if(SS[i].id>=A.trialStart&&SameS(SS[i].sens,A.trialSens)){firstT=SS[i].id;break;}
 float wsum=0,rsum=0,cb=0,ct=0;int ncb=0,nct=0;
 for(int m=0;m<NM;m++){float sb=0,st=0;int nb=0,nt2=0;
  for(int i=ns-1;i>=0;i--){Sess*s=&SS[i];if(s->mode!=m)continue;
   if(s->id>=A.baseStart&&s->id<A.trialStart&&SameS(s->sens,A.baseSens)&&nb<10){sb+=s->score;nb++;}
   if(s->id>=A.trialStart&&s->id!=firstT&&SameS(s->sens,A.trialSens)){st+=s->score;nt2++;}}
  if(nb&&nt2&&sb>0){float w=(float)(nb<nt2?nb:nt2);rsum+=w*((st/nt2)/(sb/nb));wsum+=w;}}
 for(int i=0;i<ns;i++){Sess*s=&SS[i];if(s->f<=0)continue;
  if(s->id>=A.baseStart&&s->id<A.trialStart&&SameS(s->sens,A.baseSens)){cb+=fabsf(logf(s->f));ncb++;}
  if(s->id>=A.trialStart&&SameS(s->sens,A.trialSens)){ct+=fabsf(logf(s->f));nct++;}}
 A.vPerf=wsum>0?(rsum/wsum-1)*100:-999;A.vCalB=ncb?cb/ncb:0;A.vCalT=nct?ct/nct:0;}
static void AdvReset(void){A.phase=0;A.baseSens=C.sens;A.baseStart=totalS;}
static void AdvUpdate(void){
 if(A.phase==0){if(!SameS(A.baseSens,C.sens))AdvReset();
  Agg g=Collect();float pct=(g.f-1)*100;int dir=pct>0?1:-1;float thr=(A.lastKept==0&&A.lastDir==dir)?7:4;
  if(g.n>=6&&totalS>=A.cooldown&&fabsf(pct)>=thr&&g.cons>=.65f){float k=g.f;if(k>1.08f)k=1.08f;if(k<.92f)k=.92f;
   float s2=roundf(C.sens*k*100)/100;if(fabsf(s2-C.sens)<.01f)s2=C.sens+dir*.01f;A.sugSens=s2;A.phase=1;}}
 else if(A.phase==2){if(TrialCount()>=7){Verdict();A.phase=3;}}}
static void AdvAccept(void){A.trialSens=A.sugSens;A.trialStart=totalS;C.sens=A.sugSens;A.phase=2;SaveCfg();}
static void AdvLater(void){A.phase=0;A.cooldown=totalS+10;SaveCfg();}
static void AdvDecide(int keep){float from=A.baseSens,to=A.trialSens;PushCh((Change){(long long)time(NULL),from,to,A.vPerf,keep});
 A.lastDir=to>from?1:-1;A.lastKept=keep;C.sens=keep?to:from;AdvReset();A.cooldown=totalS+8;SaveCfg();}
static void AdvCancel(void){C.sens=A.baseSens;A.phase=0;A.cooldown=totalS+6;SaveCfg();}

/* ---------- texto / ui ---------- */
static Font F;static float U;static Vector2 M;static bool clicked;
static void Txt(const char*s,float x,float y,float fs,Color c){DrawTextEx(F,s,(Vector2){roundf(x),roundf(y)},fs,0,c);}
static float TW(const char*s,float fs){return MeasureTextEx(F,s,fs,0).x;}
static float Wrap(const char*s,float x,float y,float w,float fs,Color c){
 char line[512]="",word[128];const char*p=s;float yy=y;
 while(*p){int n=0;while(*p==' ')p++;while(*p&&*p!=' '&&n<127)word[n++]=*p++;word[n]=0;if(!n)break;
  char tryl[640];snprintf(tryl,640,"%s%s%s",line,line[0]?" ":"",word);
  if(TW(tryl,fs)>w&&line[0]){Txt(line,x,yy,fs,c);yy+=fs*1.35f;strcpy(line,word);}else{strncpy(line,tryl,511);line[511]=0;}}
 if(line[0]){Txt(line,x,yy,fs,c);yy+=fs*1.35f;}return yy-y;}
static bool Btn(Rectangle r,const char*l,Color bg,Color fg,float fs){bool h=CheckCollisionPointRec(M,r);
 DrawRectangleRounded(r,.25f,8,h?ColorBrightness(bg,.12f):bg);DrawRectangleRoundedLinesEx(r,.25f,8,1.5f*U,h?BLU:LINEC);
 Txt(l,r.x+(r.width-TW(l,fs))/2,r.y+(r.height-fs)/2,fs,fg);return h&&clicked;}
static void Panel(Rectangle r){DrawRectangleRounded(r,.035f,8,PANEL);DrawRectangleRoundedLinesEx(r,.035f,8,1.5f*U,LINEC);}
static int StepF(float x,float y,float w,const char*l,float*v,float mn,float mx,float st){float fs=22*U,h=44*U;
 Txt(l,x,y+(h-fs)/2,fs,MUTE);float bx=x+w-150*U;int ch=0;
 if(Btn((Rectangle){bx,y,44*U,h},"-",CARD,INK,26*U)&&*v>mn+1e-4f){*v-=st;if(*v<mn)*v=mn;ch=1;}
 const char*t=fabsf(*v-roundf(*v))<1e-3f?TextFormat("%d",(int)roundf(*v)):TextFormat("%.1f",*v);Txt(t,bx+75*U-TW(t,fs)/2,y+(h-fs)/2,fs,INK);
 if(Btn((Rectangle){bx+106*U,y,44*U,h},"+",CARD,INK,26*U)&&*v<mx-1e-4f){*v+=st;if(*v>mx)*v=mx;ch=1;}return ch;}
static int Toggle(float x,float y,const char*l,int*v){float s=30*U;Rectangle r={x,y,s,s};bool h=CheckCollisionPointRec(M,(Rectangle){x,y,s+TW(l,22*U)+14*U,s});
 DrawRectangleRounded(r,.3f,6,*v?BLU:CARD);DrawRectangleRoundedLinesEx(r,.3f,6,1.5f*U,h?BLU2:LINEC);
 if(*v){DrawLineEx((Vector2){x+7*U,y+15*U},(Vector2){x+13*U,y+22*U},3*U,INK);DrawLineEx((Vector2){x+13*U,y+22*U},(Vector2){x+23*U,y+8*U},3*U,INK);}
 Txt(l,x+s+10*U,y+(s-22*U)/2,22*U,INK);if(h&&clicked){*v=!*v;return 1;}return 0;}
static const char*DateS(long long t){time_t tt=(time_t)t;struct tm*lt=localtime(&tt);if(!lt)return "-";return TextFormat("%02d/%02d %02d:%02d",lt->tm_mday,lt->tm_mon+1,lt->tm_hour,lt->tm_min);}
static const char*ScoreS(int mode,float v){return mode==3?TextFormat("%d%%",(int)roundf(v)):TextFormat("%d",(int)roundf(v));}

/* mira em pixels, na altura de tela C.xref; escala pra altura real */
static void DrawX(float cx,float cy,float s,float zoom){
 Color col={(unsigned char)C.xr,(unsigned char)C.xg,(unsigned char)C.xb,(unsigned char)C.xa};Color ol={0,0,0,(unsigned char)C.xa};
 float L=roundf(C.xl*s)*zoom,W=fmaxf(1,roundf(C.xw*s))*zoom,G=roundf(C.xgap*s)*zoom,hw=floorf(W/2),o=fmaxf(1,roundf(s))*zoom;
 Rectangle r[5];int n=0;
 if(L>0){r[n++]=(Rectangle){cx+W-hw+G,cy-hw,L,W};r[n++]=(Rectangle){cx-hw-G-L,cy-hw,L,W};r[n++]=(Rectangle){cx-hw,cy+W-hw+G,W,L};if(!C.xt)r[n++]=(Rectangle){cx-hw,cy-hw-G-L,W,L};}
 if(C.xd)r[n++]=(Rectangle){cx-hw,cy-hw,W,W};
 if(C.xo)for(int i=0;i<n;i++)DrawRectangleRec((Rectangle){r[i].x-o,r[i].y-o,r[i].width+2*o,r[i].height+2*o},ol);
 for(int i=0;i<n;i++)DrawRectangleRec(r[i],col);}

/* ---------- jogo ---------- */
enum{S_MENU,S_COUNT,S_PLAY,S_PAUSE,S_RESULT,S_PLDONE,S_TESTDONE,S_REST};
static int state=S_MENU,mode=0,quit=0,page=0,progMode=0,progView=0;
static float yaw=0,pitch=2;
typedef struct{float y,p,rA,d;int cell;float vy,vp,hp,tn;}Tgt;static Tgt tg[8];static int nt;
typedef struct{double t;float x,y;}PS;static PS path[MAXP];static int np;
typedef struct{float e;int over,under,corr;}Flick;static Flick fl[4000];static int nfl;
static double tLeft,tCount,lastHit,onTime,totTime,startT,trev,sumVC,sumVT;static int hits,shots,skipF,bodyShots;static float pitchDev;
static float ttk[4000];static int nttk;static float*lead;static int nlead;
static float tv,tdir,tnext,tpy,prevYawT;static int onT;
static Sound sHit,sMiss;static int audioOK;
static float playSens=1,blockDur=60;static int testOn;
static float shA[4000],shE[4000],shT[4000];static int nshot;static double on8,tot8;
#define HEADR .25f

static Vector3 Dir(float y,float p){return (Vector3){sinf(y*D2R)*cosf(p*D2R),sinf(p*D2R),-cosf(y*D2R)*cosf(p*D2R)};}
static float Ang(float y1,float p1,float y2,float p2){Vector3 a=Dir(y1,p1),b=Dir(y2,p2);float d=a.x*b.x+a.y*b.y+a.z*b.z;if(d>1)d=1;if(d<-1)d=-1;return acosf(d)*R2D;}
static float Rnd(void){return (float)rand()/RAND_MAX;}
static void AddT(float y,float p,float rA,int cell,float d){if(nt<8)tg[nt++]=(Tgt){y,p,rA,d,cell};}
static void SpawnGrid(int skip){int used[25]={0};for(int i=0;i<nt;i++)if(tg[i].cell>=0)used[tg[i].cell]=1;int c;do c=rand()%25;while(used[c]||c==skip);
 if(mode==4)AddT(((c/5)-2)*2.3f,2+((c%5)-2)*2.1f,.5f,c,RDIST);else AddT(((c/5)-2)*6.5f,2+((c%5)-2)*5.0f,1.5f,c,RDIST);}
static void SpawnSix(void){float y,p;int ok,n=0;do{y=(Rnd()*2-1)*20;p=-6+Rnd()*18;ok=hypotf(yaw-y,pitch-p)>3;for(int i=0;i<nt;i++)if(hypotf(tg[i].y-y,tg[i].p-p)<5)ok=0;}while(!ok&&++n<60);AddT(y,p,1.1f,-1,RDIST);}
static void SpawnMicro(void){float a=Rnd()*6.2832f,d=1.6f+Rnd()*3.6f,y=yaw+cosf(a)*d,p=pitch+sinf(a)*d;if(fabsf(y)>18)y=yaw-cosf(a)*d;if(p<-6||p>12)p=pitch-sinf(a)*d;AddT(y,p,.55f,-1,RDIST);}
static void SpawnHead(void){float y;int n=0;do y=(Rnd()*2-1)*30;while(fabsf(y-yaw)<8&&++n<50);float d=14+Rnd()*12;AddT(y,0,atanf(HEADR/d)*R2D,-1,d);}
/* Movshot: 4 alvos andando pela parede, quicam nas bordas e mudam de direção de vez em quando */
static void MovVel(Tgt*t){float a=Rnd()*6.2832f,s=6+Rnd()*10;t->vy=cosf(a)*s;t->vp=sinf(a)*s*.6f;t->tn=.6f+Rnd()*1.2f;}
static void SpawnMov(void){float y,p;int ok,n=0;do{y=(Rnd()*2-1)*18;p=-4+Rnd()*15;ok=hypotf(yaw-y,pitch-p)>3;for(int i=0;i<nt;i++)if(hypotf(tg[i].y-y,tg[i].p-p)<4)ok=0;}while(!ok&&++n<60);
 AddT(y,p,1.0f,-1,RDIST);MovVel(&tg[nt-1]);}
static void StepMov(float dt){for(int i=0;i<nt;i++){Tgt*t=&tg[i];t->y+=t->vy*dt;t->p+=t->vp*dt;t->tn-=dt;
 if(t->y>20){t->y=20;t->vy=-fabsf(t->vy);}if(t->y<-20){t->y=-20;t->vy=fabsf(t->vy);}if(t->p>13){t->p=13;t->vp=-fabsf(t->vp);}if(t->p<-5){t->p=-5;t->vp=fabsf(t->vp);}
 if(t->tn<=0)MovVel(t);}}
/* Flick 180: um alvo por vez em até 90° pros lados, longe de onde a mira está */
static void SpawnWide(void){float y;int n=0;do y=(Rnd()*2-1)*90;while(fabsf(y-yaw)<25&&++n<50);AddT(y,-3+Rnd()*13,1.3f,-1,RDIST);}
/* Switch: 3 alvos em strafe; segurar o tiro em cima tira vida (0,55 s); caiu, nasce outro */
static int swOn=-1;
static void SwVel(Tgt*t){t->vy=(15+Rnd()*15)*(rand()%2?1:-1);t->tn=.5f+Rnd()*.9f;}
static void SpawnSw(void){float y,p;int ok,n=0;do{y=(Rnd()*2-1)*20;p=Rnd()*8;ok=fabsf(yaw-y)>4;for(int i=0;i<nt;i++)if(fabsf(tg[i].y-y)<8)ok=0;}while(!ok&&++n<60);
 AddT(y,p,1.2f,-1,RDIST);Tgt*t=&tg[nt-1];SwVel(t);t->hp=.55f;}
static void StepSwitch(float dt,double now){int fire=IsMouseButtonDown(MOUSE_BUTTON_LEFT);swOn=-1;
 for(int i=0;i<nt;i++){Tgt*t=&tg[i];t->tn-=dt;if(t->tn<=0||fabsf(t->y+t->vy*dt)>22){t->vy=-t->vy;t->tn=.5f+Rnd()*.9f;}t->y+=t->vy*dt;
  if(swOn<0&&Ang(yaw,pitch,t->y,t->p)<=t->rA)swOn=i;}
 if(fire){totTime+=dt;if(swOn>=0){onTime+=dt;Tgt*t=&tg[swOn];t->hp-=dt;
  if(t->hp<=0){hits++;if(nttk<4000)ttk[nttk++]=(float)((now-lastHit)*1000);lastHit=now;if(audioOK)PlaySound(sHit);tg[swOn]=tg[--nt];SpawnSw();swOn=-1;}}}}
static void ResetPath(void){np=0;path[np++]=(PS){GetTime(),yaw,pitch};}
static void Setup(void){nt=0;yaw=0;pitch=mode==5?0:2;hits=shots=0;nttk=0;nfl=0;onTime=totTime=0;tLeft=blockDur;nshot=0;on8=tot8=0;nlead=0;sumVC=sumVT=0;trev=-1;prevYawT=0;bodyShots=0;pitchDev=0;
 if(mode==0||mode==4)for(int i=0;i<3;i++)SpawnGrid(-1);else if(mode==1)for(int i=0;i<6;i++)SpawnSix();else if(mode==2)AddT(3,4,.55f,-1,RDIST);
 else if(mode==5)SpawnHead();else if(mode==6)for(int i=0;i<4;i++)SpawnMov();else if(mode==7)SpawnWide();else if(mode==8)for(int i=0;i<3;i++)SpawnSw();else{AddT(0,3,2.0f,-1,RDIST);tv=24;tdir=1;tnext=1.0f;tpy=0;}ResetPath();}

/* onde o primeiro movimento (balístico) parou em relação ao alvo */
static void AnalyzeFlick(float tx,float ty,float r){
 if(np<4||nfl>=4000)return;
 double T0=path[0].t,T1=path[np-1].t;if(T1-T0<.03)return;
 float dx=tx-path[0].x,dy=ty-path[0].y,D=hypotf(dx,dy);if(D<fmaxf(2.5f*r,1.2f))return;
 float ux=dx/D,uy=dy/D;int m=(int)((T1-T0)/.002)+1;if(m>5000)m=5000;if(m<12)return;
 static float qx[5000],qy[5000],v[5000];int j=0;
 for(int i=0;i<m;i++){double t=T0+i*.002;while(j<np-2&&path[j+1].t<t)j++;double a=path[j].t,b=path[j+1].t;float w=b>a?(float)((t-a)/(b-a)):0;if(w<0)w=0;if(w>1)w=1;
  qx[i]=path[j].x+(path[j+1].x-path[j].x)*w;qy[i]=path[j].y+(path[j+1].y-path[j].y)*w;}
 for(int i=0;i<m;i++){int a=i-3<0?0:i-3,b=i+3>=m?m-1:i+3;v[i]=b>a?hypotf(qx[b]-qx[a],qy[b]-qy[a])/((b-a)*.002f):0;}
 int pk=0;for(int i=1;i<m;i++)if(v[i]>v[pk])pk=i;
 if(v[pk]<25)return;
 float th=.25f*v[pk];int end=m-1;for(int i=pk+1;i<m;i++)if(v[i]<th){end=i;break;}
 int corr=0,below=1;for(int i=end+1;i<m;i++){if(below&&v[i]>th){corr++;below=0;}else if(v[i]<th*.6f)below=1;}
 float s1=(qx[end]-path[0].x)*ux+(qy[end]-path[0].y)*uy;fl[nfl++]=(Flick){(s1-D)/D,s1>D+r,s1<D-r,corr};}
static int OnBody(Tgt*t){float hy=fabsf(yaw-t->y),half=atanf(.5f/t->d)*R2D,top=-atanf(HEADR/t->d)*R2D,bot=-atanf(3.62f/t->d)*R2D;return hy<half&&pitch<top&&pitch>bot;}
static void Shoot(void){shots++;int bi=-1;float bd=1e9f;
 for(int i=0;i<nt;i++){float d=Ang(yaw,pitch,tg[i].y,tg[i].p);if(d<bd){bd=d;bi=i;}}
 if(bi>=0)AnalyzeFlick(tg[bi].y,tg[bi].p,tg[bi].rA);
 if(bi>=0&&GetTime()-startT>=(testOn?8:10)&&nshot<4000){float sx=path[0].x,sy=path[0].y,tx=tg[bi].y,ty=tg[bi].p,dx=tx-sx,dy=ty-sy,D=hypotf(dx,dy);
  if(D>.3f){float ux=dx/D,uy=dy/D;shA[nshot]=(yaw-sx)*ux+(pitch-sy)*uy;shE[nshot]=(yaw-tx)*ux+(pitch-ty)*uy;shT[nshot]=(float)(GetTime()-path[0].t);if(shT[nshot]>.05f&&shT[nshot]<5)nshot++;}}
 ResetPath();if(mode==5)pitchDev+=fabsf(pitch);
 if(bi>=0&&bd<=tg[bi].rA){hits++;double now=GetTime();if(nttk<4000)ttk[nttk++]=(float)((now-lastHit)*1000);lastHit=now;if(audioOK)PlaySound(sHit);
  int cell=tg[bi].cell;tg[bi]=tg[--nt];if(mode==0||mode==4)SpawnGrid(cell);else if(mode==1)SpawnSix();else if(mode==5)SpawnHead();else if(mode==6)SpawnMov();else if(mode==7)SpawnWide();else SpawnMicro();}
 else{if(mode==5&&bi>=0&&OnBody(&tg[bi]))bodyShots++;if(audioOK)PlaySound(sMiss);}}
static void StepTrack(float dt,double now){Tgt*t=&tg[0];tnext-=dt;
 if(tnext<=0||fabsf(t->y+tv*tdir*dt)>24){tdir=-tdir;tv=16+Rnd()*22;tnext=.6f+Rnd()*1.2f;trev=now;}
 float vT=tv*tdir;t->y+=vT*dt;tpy+=dt;t->p=3+sinf(tpy*1.1f)*1.5f;
 onT=Ang(yaw,pitch,t->y,t->p)<=t->rA;totTime+=dt;if(onT)onTime+=dt;if(now-startT>=8){tot8+=dt;if(onT)on8+=dt;}
 float dyaw=yaw-prevYawT;prevYawT=yaw;
 if(now-trev>.28&&now-startT>.5){float sg=vT>0?1.f:-1.f;sumVC+=dyaw*sg;sumVT+=fabsf(vT)*dt;if(nlead<MAXL)lead[nlead++]=(yaw-t->y)*sg/fabsf(vT)*1000;}}
static int cmpf(const void*a,const void*b){float x=*(const float*)a,y=*(const float*)b;return (x>y)-(x<y);}
static float Median(float*a,int n){if(!n)return 0;qsort(a,n,sizeof(float),cmpf);return a[n/2];}
static float ModeAvg(int m,int last,int skipNewest){float s=0;int c=0;for(int i=ns-1-skipNewest;i>=0&&c<last;i--)if(SS[i].mode==m){s+=SS[i].score;c++;}return c?s/c:-1;}

/* ---------- playlist: treinos de 5, 10, 15 e 30 min ----------
 aquecimento com alvo grande -> flick -> micro -> rastreio -> pico misturado -> fechamento */
/* 4 treinos: 5, 10, 15 e 30 min (exercícios de 60 s; minutos = exercícios x 1,25 contando as pausas).
 bs = início de cada um dos 6 blocos (bloco vazio quando bs[b]==bs[b+1]) */
typedef struct{const char*tag;int n;int ex[24];int bs[7];}PlDef;
static const PlDef PLS[4]={
 {"Super rápido",4,{0,5,4,3},{0,1,2,3,4,4,4}},
 {"Rápido",8,{0,3, 1,5, 4,2, 3, 5},{0,2,4,6,7,7,8}},
 {"Médio",12,{0,3,0, 5,7,1, 4,2,4, 3, 6,8},{0,3,6,9,10,12,12}},
 {"Completo",24,{0,3,0,5, 1,7,1,0, 4,2,4,2, 3,8, 6,5,7,0,2,6,3,1, 5,4},{0,4,8,12,14,22,24}}};
static int plCur=0;
#define PLN (PLS[plCur].n)
#define PL (PLS[plCur].ex)
#define PLMIN(n) ((n)*5/4)
#define PLCAP (PLN*75)
static const char*PLB[6]={"Aquecimento","Flick","Microajuste","Rastreio","Pico","Fechamento"};
static const char*PLBD[6]={"Alvos grandes e rastreio leve pra soltar o braço.","Velocidade em alvos médios e na linha da cabeça.","Alvos pequenos, cliques curtos e precisos.",
 "Controle contínuo da mira.","Tudo misturado, já aquecido, no seu ritmo máximo.","Cabeça e micro pra fixar a precisão."};
#define PLBS (PLS[plCur].bs)
static int plOn,plIdx,plRec,plDone;static double plElapsed,plAuto;static float plSc[24],plBase[NM];
static int PlBlock(int i){for(int b=0;b<6;b++)if(i<PLBS[b+1])return b;return 5;}
static void StartMode(int m){mode=m;playSens=C.sens;blockDur=60;Setup();state=S_COUNT;tCount=3;DisableCursor();skipF=3;}
static void StartPl(void){plOn=1;plIdx=0;plRec=0;plDone=0;plElapsed=0;for(int m=0;m<NM;m++)plBase[m]=ModeAvg(m,10,0);StartMode(PL[0]);}
static void EndPl(int finished){if(plDone>0)PushPl((PlRun){(long long)time(NULL),plDone,(float)(plElapsed/60),PLN});plOn=0;SaveCfg();state=finished?S_PLDONE:S_MENU;if(!finished)EnableCursor();}


/* throughput (ISO 9241-411): ID efetivo / tempo médio, largura efetiva = 4,133 x desvio do clique no eixo */
static float CalcTP(void){if(nshot<5)return 0;float ma=0,me=0,mt=0;for(int i=0;i<nshot;i++){ma+=shA[i];me+=shE[i];mt+=shT[i];}ma/=nshot;me/=nshot;mt/=nshot;
 float v=0;for(int i=0;i<nshot;i++)v+=(shE[i]-me)*(shE[i]-me);float sd=sqrtf(v/(nshot-1)),We=4.133f*sd;if(We<.05f)We=.05f;
 return mt>0?log2f(fabsf(ma)/We+1)/mt:0;}

/* ---------- leitura (alerta) ---------- */
typedef struct{int n,hi,lo;}Al;
static Al GetAlert(void){Al a={0};for(int i=ns-1;i>=0&&a.n<8;i--){Sess*s=&SS[i];if(!SameS(s->sens,C.sens)||s->t<lockUntil)break;if(s->f<=0)continue;a.n++;if(s->sig>0)a.hi++;else if(s->sig<0)a.lo++;}return a;}
static int AlertDir(void){Al a=GetAlert();if(a.n<8||(long long)time(NULL)<lockUntil)return 0;if(a.hi>=5)return -1;if(a.lo>=5)return 1;return 0;}
static const char*DayS(long long t){time_t tt=(time_t)t;struct tm*lt=localtime(&tt);if(!lt)return "-";return TextFormat("%02d/%02d",lt->tm_mday,lt->tm_mon+1);}
static void AlertLine(char*o,int n){Al a=GetAlert();int d=AlertDir();
 if((long long)time(NULL)<lockUntil)snprintf(o,n,"Sens %.2f em adaptação até %s. Sem alertas até lá.",C.sens,DayS(lockUntil));
 else if(a.n<8)snprintf(o,n,"Leitura da sens: %d de 8 sessões medidas com %.2f.",a.n,C.sens);
 else if(d<0)snprintf(o,n,"%d das últimas 8 sessões indicam sens alta. Vale um Teste de sens com uma mais baixa.",a.hi);
 else if(d>0)snprintf(o,n,"%d das últimas 8 sessões indicam sens baixa. Vale um Teste de sens com uma mais alta.",a.lo);
 else snprintf(o,n,"Sens %.2f sem sinal de problema nas últimas 8 sessões. Nada a testar agora.",C.sens);}

/* ---------- teste de sens: A x B, cego, ABBA BAAB, 8 blocos de 45 s ---------- */
static const char*TPAT="ABBABAAB";
static int tIdx,tLab1A,tPM[8],tResM[8],tResN,tModeN[NM],tPick=-1;static float tA,tB,tBm[16],tRes[8],tMean,tLo,tHi,tModeD[NM];
static float TBlockSens(int i){return i<0?tA:(TPAT[i]=='A'?tA:tB);}
static int TBlockMode(int i){return i<0?0:tPM[i/2];}
static int TBlockIsA(int i){return i<0||TPAT[i]=='A';}
static const char*TLabel(int i){if(i<0)return "Aquecimento";return TBlockIsA(i)==tLab1A?"Sens 1":"Sens 2";}
static void TestStartBlock(void){mode=TBlockMode(tIdx);playSens=TBlockSens(tIdx);blockDur=tIdx<0?60:45;Setup();state=S_COUNT;tCount=tIdx<0?3:4;DisableCursor();skipF=3;}
static void StartTest(float B){tA=C.sens;tB=B;testOn=1;tIdx=-1;tLab1A=rand()%2;int b[4]={4,1,5,3};
 for(int i=3;i>0;i--){int j=rand()%(i+1),t=b[i];b[i]=b[j];b[j]=t;}for(int p=0;p<4;p++)tPM[p]=b[p];TestStartBlock();}
static unsigned bseed=12345u;static float BR(void){bseed=bseed*1664525u+1013904223u;return (bseed>>8)/16777216.f;}
static int bootLoIdx=100,bootHiIdx=1899;
static void Boot(const float*r,int n,float*mean,float*lo,float*hi){float m=0;for(int i=0;i<n;i++)m+=r[i];m/=n;*mean=m;static float bm[2000];
 for(int b=0;b<2000;b++){float s2=0;for(int i=0;i<n;i++){int k=(int)(BR()*n);if(k>=n)k=n-1;s2+=r[k];}bm[b]=s2/n;}qsort(bm,2000,sizeof(float),cmpf);*lo=bm[bootLoIdx];*hi=bm[bootHiIdx];}
static void PushTR(TRec r){if(ntr==30){memmove(TR,TR+1,sizeof(TRec)*29);ntr--;}TR[ntr++]=r;}
static void TestFinish(void){testOn=0;tResN=0;for(int m=0;m<NM;m++){tModeD[m]=0;tModeN[m]=0;}
 for(int p=0;p<4;p++){int i=2*p,j=i+1;float a=TBlockIsA(i)?tBm[i]:tBm[j],b=TBlockIsA(i)?tBm[j]:tBm[i];
  if(a>0&&b>0){float r=b/a-1;tRes[tResN]=r;tResM[tResN]=tPM[p];tResN++;tModeD[tPM[p]]+=r;tModeN[tPM[p]]++;}}
 if(tResN>=3){Boot(tRes,tResN,&tMean,&tLo,&tHi);TRec R;memset(&R,0,sizeof R);R.t=(long long)time(NULL);R.A=tA;R.B=tB;R.diff=tMean;R.lo=tLo;R.hi=tHi;R.n=tResN;
  for(int k=0;k<tResN;k++){R.pr[k]=tRes[k];R.pm[k]=tResM[k];}PushTR(R);}
 playSens=C.sens;state=S_TESTDONE;EnableCursor();SaveCfg();}
static void TestBlockDone(void){if(tIdx>=0)tBm[tIdx]=mode==3?(tot8>0?(float)(on8/tot8*100):0):CalcTP();tIdx++;if(tIdx>=8)TestFinish();else TestStartBlock();}
static void TestAbort(void){testOn=0;playSens=C.sens;nt=0;state=S_MENU;EnableCursor();}
/* decisão juntando dias: troca só se a média >= +3% e a margem de 90% ficar toda acima de 0, em 2+ dias */
typedef struct{int tests,days,verdict,n;float mean,lo,hi;}Dec;
static int DayKey(long long t){time_t tt=(time_t)t;struct tm*l=localtime(&tt);return l?l->tm_year*400+l->tm_yday:0;}
static Dec Decide(float A,float B){Dec d;memset(&d,0,sizeof d);static float pool[64];int n=0,days[8],nd=0;
 for(int i=ntr-1;i>=0&&d.tests<6;i--){TRec*r=&TR[i];if(!SameS(r->A,A)||!SameS(r->B,B))continue;d.tests++;int k=DayKey(r->t),f=0;
  for(int j=0;j<nd;j++)if(days[j]==k)f=1;if(!f&&nd<8)days[nd++]=k;for(int q=0;q<r->n&&n<64;q++)pool[n++]=r->pr[q];}
 d.days=nd;d.n=n;if(n<4)return d;Boot(pool,n,&d.mean,&d.lo,&d.hi);
 /* decisão mais rígida que a margem mostrada: 97,5% unilateral */
 {float m2,l2,h2;bootLoIdx=50;bootHiIdx=1949;bseed=777u;Boot(pool,n,&m2,&l2,&h2);bootLoIdx=100;bootHiIdx=1899;
 if(nd>=2){if(l2>0&&d.mean>=.03f)d.verdict=1;else if(h2<0&&d.mean<=-.03f)d.verdict=-1;else if(nd>=3||(d.hi<.03f&&d.lo>-.03f))d.verdict=2;}}
 return d;}
static void DecideApply(int toB){TRec*L=&TR[ntr-1];Dec d=Decide(L->A,L->B);long long now=(long long)time(NULL);
 PushCh((Change){now,L->A,L->B,d.mean*100,toB});decidedT=L->t;if(toB){C.sens=L->B;lockUntil=now+14*86400;}SaveCfg();}

/* ---------- descanso ----------
 conta só o tempo jogando. 20 min seguidos -> pausa de 1 min (mão, olhos); 60 min -> pausa longa de 6 min (levantar e se mexer).
 ficar 3 min fora do jogo zera a conta curta; 10 min zera as duas. nunca interrompe um exercício nem o Teste de sens. */
#define RS_EVERY 1200
#define RL_EVERY 3600
static double rsShort,rsLong,rsLastPlay=-1,rsLeft,rsTotal;static int rsKind,rsAfter,rsMode;
static const char*RTIP1[4]={"Olhe pra algo a uns 6 m de distância por 20 s.","Solte o mouse: abra e feche as mãos, sacuda os dedos.","Gire os punhos devagar e alongue o antebraço (palma pra cima e pra baixo).","Pisque bastante e beba um gole de água."};
static const char*RTIP2[4]={"Levante da cadeira e ande um pouco.","Alongue punhos, antebraços, ombros e pescoço.","Deixe os olhos longe de telas.","Beba água."};
static int RestDue(void){if(!C.rest)return 0;if(rsLong>=RL_EVERY)return 2;if(rsShort>=RS_EVERY)return 1;return 0;}
static void RestIdle(double now){if(rsLastPlay<0)return;double idle=now-rsLastPlay;if(idle>=600){rsShort=rsLong=0;}else if(idle>=180)rsShort=0;}
static void StartRest(int kind,int after){rsKind=kind;rsAfter=after;rsTotal=rsLeft=kind==2?360:60;state=S_REST;EnableCursor();}
static void RestEnd(int full){
 if(full){rsShort=0;if(rsKind==2)rsLong=0;}
 else{rsShort=RS_EVERY-300;if(rsKind==2)rsLong=RL_EVERY-600;} /* pulou: lembra de novo em 5 min de jogo (10 min a longa) */
 if(rsAfter==1)StartMode(PL[plIdx]);else if(rsAfter==2)StartMode(rsMode);else if(rsAfter==3)StartPl();else{if(plOn)EndPl(0);state=S_MENU;EnableCursor();}}
static void Go(int m){int k=RestDue();if(k){rsMode=m;StartRest(k,2);}else StartMode(m);}
static int TodayMin(void){int c=0,k=DayKey((long long)time(NULL));for(int i=ns-1;i>=0;i--){if(DayKey(SS[i].t)!=k)break;c++;}return c;}

/* resultado */
static char rStat[6][48],rLab[6][48],rWhy[256],rRec[160],rCmp[120],rAdv[200];static int rN,rRecord;static Color rCol,rCmpCol;
static void AdvLine(char*o,int n){
 if(A.phase==0){Agg g=Collect();if(totalS<A.cooldown)snprintf(o,n,"Sensibilidade: sem trocas por enquanto. Avalio de novo em %d sessões.",A.cooldown-totalS);
  else if(g.n<6)snprintf(o,n,"Sensibilidade: coletando dados (%d/6 sessões medidas com %.2f).",g.n,C.sens);
  else snprintf(o,n,"Sensibilidade: %.2f está boa. Sem sugestão de troca.",C.sens);}
 else if(A.phase==1)snprintf(o,n,"Sensibilidade: tenho uma sugestão pra testar (%.2f). Veja na aba Sensibilidade.",A.sugSens);
 else if(A.phase==2)snprintf(o,n,"Teste da sens %.2f: %d/7 sessões.",A.trialSens,TrialCount());
 else snprintf(o,n,"Teste da sens %.2f terminou. Veja o resultado na aba Sensibilidade.",A.trialSens);}
static void Finish(void){
 if(testOn){TestBlockDone();return;}
 state=S_RESULT;EnableCursor();float f=0,conf=0,score=0,acc=-1,med=0;int sig=0;
 if(mode==3){float pct=totTime>0?(float)(onTime/totTime*100):0,g=sumVT>0?(float)(sumVC/sumVT):1,ld=Median(lead,nlead);
  float e=.5f*(g-1)+.5f*fmaxf(-.3f,fminf(.3f,ld/200));if(nlead>200){f=fmaxf(.85f,fminf(1.15f,1/(1+.6f*e)));conf=1;sig=(ld>25&&g>1.05f)?1:((ld<-80&&g<.9f)?-1:0);}
  if(ld<-40||g<.95f)snprintf(rWhy,256,"Você ficou atrás do alvo (atraso mediano %d ms, velocidade da mira %d%% da do alvo).",(int)-ld,(int)(g*100));
  else if(ld>15||g>1.05f)snprintf(rWhy,256,"Você passou à frente do alvo (adiantado %d ms, velocidade %d%% da do alvo).",(int)ld,(int)(g*100));
  else snprintf(rWhy,256,"Mira acompanhando bem o alvo.");
  score=pct;rN=3;snprintf(rStat[0],48,"%d%%",(int)roundf(pct));strcpy(rLab[0],"na mira");snprintf(rStat[1],48,"%d%%",(int)(g*100));strcpy(rLab[1],"vel. mira / alvo");
  snprintf(rStat[2],48,"%+d ms",(int)ld);strcpy(rLab[2],"adiantado / atrasado");}
 else{acc=mode==8?(totTime>0?(float)(onTime/totTime):0):(shots?(float)hits/shots:0);score=roundf(hits*100*powf(acc,1.5f));int ov=0,un=0;float corr=0,me=0;
  static float es[4000];for(int i=0;i<nfl;i++){es[i]=fl[i].e;ov+=fl[i].over;un+=fl[i].under;corr+=fl[i].corr;}
  if(nfl){qsort(es,nfl,sizeof(float),cmpf);int k=nfl/10,c=0;for(int i=k;i<nfl-k;i++){me+=es[i];c++;}me/=c?c:1;corr/=nfl;}
  if(nfl>=8){f=fmaxf(.85f,fminf(1.15f,1/(1+.6f*me)));conf=fminf(1,nfl/30.f);float ovs=(float)ov/nfl,uns=(float)un/nfl;sig=ovs>=.45f?1:((uns>=.8f&&ovs<=.1f)?-1:0);}
  if(nfl<8)snprintf(rWhy,256,"Poucos flicks medidos nesta sessão.");
  else snprintf(rWhy,256,"Passou do alvo em %d%% dos flicks, ficou curto em %d%%. Erro médio do primeiro movimento: %+.1f%%.",ov*100/nfl,un*100/nfl,me*100);
  if(nttk>1)med=Median(ttk+1,nttk-1);
  rN=6;snprintf(rStat[0],48,"%d",(int)score);strcpy(rLab[0],"pontos");snprintf(rStat[1],48,"%d",hits);strcpy(rLab[1],"kills");
  snprintf(rStat[2],48,"%d%%",(int)(acc*100));strcpy(rLab[2],"precisão");snprintf(rStat[3],48,"%.2f",hits/60.f);strcpy(rLab[3],"kills/s");
  if(nttk>1)snprintf(rStat[4],48,"%d ms",(int)med);else strcpy(rStat[4],"-");strcpy(rLab[4],"tempo por kill");
  if(mode==5){snprintf(rStat[5],48,"%d · %.1f°",bodyShots,shots?pitchDev/shots:0);strcpy(rLab[5],"tiros no corpo · desvio vertical");}
  else if(mode==8){snprintf(rStat[5],48,"%.0f s",totTime);strcpy(rLab[5],"tempo atirando");snprintf(rWhy,256,"Em cima do alvo durante %d%% do tempo em que segurou o tiro.",(int)(acc*100));}
  else{snprintf(rStat[5],48,"%.2f",corr);strcpy(rLab[5],"correções/alvo");}}
 float avg=ModeAvg(mode,10,0);
 if(avg>0){float d=(score/avg-1)*100;if(fabsf(d)<.5f){snprintf(rCmp,120,"Na sua média das últimas 10.");rCmpCol=MUTE;}else{snprintf(rCmp,120,"%+.0f%% vs sua média das últimas 10",d);rCmpCol=d>=0?BLU2:BAD;}}
 else{snprintf(rCmp,120,"Primeira sessão deste modo.");rCmpCol=MUTE;}
 rRecord=(int)roundf(score)>best[mode]&&best[mode]>=0;if((int)roundf(score)>best[mode])best[mode]=(int)roundf(score);
 PushSess((Sess){(long long)time(NULL),totalS++,mode,C.sens,score,acc,f,conf,med,hits,mode==3?0:CalcTP(),sig});
 if(f<=0){snprintf(rRec,160,"Poucos dados pra ler a sens nesta sessão.");rCol=MUTE;}
 else if(sig>0){snprintf(rRec,160,mode==3?"Leitura: mira adiantada e rápida demais (sinal de sens alta).":"Leitura: muitos flicks passaram do alvo (sinal de sens alta).");rCol=MUTE;}
 else if(sig<0){snprintf(rRec,160,mode==3?"Leitura: mira atrasada e lenta (sinal de sens baixa).":"Leitura: quase todo flick ficou curto e precisou de correção (sinal de sens baixa).");rCol=MUTE;}
 else{snprintf(rRec,160,"Leitura: sem sinal de sens errada nesta sessão.");rCol=BLU2;}
 if(plOn){plSc[plIdx]=score;plDone=plIdx+1;if(rRecord)plRec++;plAuto=10;}
 AlertLine(rAdv,200);SaveCfg();}

/* ---------- campos ---------- */
static int editF=-1;static char ebuf[16];
static void Field(float x,float y,float w,const char*l,int id,const char*val){float fs=22*U,h=44*U;Txt(l,x,y+(h-fs)/2,fs,MUTE);
 Rectangle r={x+w-160*U,y,160*U,h};bool hv=CheckCollisionPointRec(M,r);
 DrawRectangleRounded(r,.25f,8,FIELD);DrawRectangleRoundedLinesEx(r,.25f,8,1.5f*U,editF==id?BLU2:hv?BLU:LINEC);
 const char*t=editF==id?TextFormat("%s_",ebuf):val;Txt(t,r.x+12*U,y+(h-fs)/2,fs,INK);
 if(hv&&clicked){editF=id;ebuf[0]=0;clicked=0;}}
static void CommitEdit(void){if(editF<0)return;for(char*p=ebuf;*p;p++)if(*p==',')*p='.';
 if(editF==0){float v=(float)atof(ebuf);if(v>=.01f&&v<=50){v=roundf(v*1000)/1000;if(!SameS(v,C.sens)){C.sens=v;AdvReset();}}}
 else{int v=atoi(ebuf);if(v>=50&&v<=64000)C.dpi=v;}editF=-1;SaveCfg();}

/* ---------- gráficos ---------- */
static void Spark(Rectangle r,int m){float v[12];int n=0;for(int i=ns-1;i>=0&&n<12;i--)if(SS[i].mode==m)v[n++]=SS[i].score;
 if(n<2)return;float mn=v[0],mx=v[0];for(int i=0;i<n;i++){if(v[i]<mn)mn=v[i];if(v[i]>mx)mx=v[i];}if(mx-mn<1){mx+=.5f;mn-=.5f;}
 Vector2 pr={0};for(int k=0;k<n;k++){float val=v[n-1-k];Vector2 p={r.x+r.width*k/(n-1),r.y+r.height*(1-(val-mn)/(mx-mn))};if(k)DrawLineEx(pr,p,2.5f*U,BLU);pr=p;}
 DrawCircleV(pr,4*U,BLU2);}
static void Chart(Rectangle r,int m){
 DrawRectangleRounded(r,.03f,8,CARD);
 static float v[60],sv[60];static long long tt[60];int n=0;int idx[60];
 for(int i=ns-1;i>=0&&n<60;i--)if(SS[i].mode==m)idx[n++]=i;
 for(int k=0;k<n;k++){Sess*s=&SS[idx[n-1-k]];v[k]=s->score;sv[k]=s->sens;tt[k]=s->t;}
 if(n<2){Txt("Jogue pelo menos 2 sessões deste modo para ver o gráfico.",r.x+30*U,r.y+r.height/2-12*U,22*U,MUTE);return;}
 float mn=v[0],mx=v[0];for(int i=0;i<n;i++){if(v[i]<mn)mn=v[i];if(v[i]>mx)mx=v[i];}
 float pad=(mx-mn)*.15f+(m==3?2:20);mn-=pad;mx+=pad;if(mn<0)mn=0;
 Rectangle p={r.x+80*U,r.y+46*U,r.width-110*U,r.height-96*U};
 for(int g=0;g<=4;g++){float val=mn+(mx-mn)*g/4,y=p.y+p.height*(1-(float)g/4);DrawLineEx((Vector2){p.x,y},(Vector2){p.x+p.width,y},1,LINEC);
  const char*t=ScoreS(m,val);Txt(t,p.x-14*U-TW(t,18*U),y-9*U,18*U,MUTE);}
 #define XX(i) (p.x+p.width*(float)(i)/(n-1))
 #define YY(val) (p.y+p.height*(1-((val)-mn)/(mx-mn)))
 for(int i=1;i<n;i++)if(!SameS(sv[i],sv[i-1])){float x=XX(i)-p.width/(n-1)/2;for(float y=p.y;y<p.y+p.height;y+=12*U)DrawLineEx((Vector2){x,y},(Vector2){x,fminf(y+6*U,p.y+p.height)},2*U,(Color){90,110,140,255});
  const char*t=TextFormat("sens %.2f",sv[i]);Txt(t,x+6*U,p.y-30*U,17*U,BLU2);}
 if(n>=5){Vector2 pr={0};for(int i=0;i<n;i++){int a=i-2<0?0:i-2,b=i+2>=n?n-1:i+2;float s=0;for(int k=a;k<=b;k++)s+=v[k];s/=(b-a+1);Vector2 q={XX(i),YY(s)};if(i)DrawLineEx(pr,q,5*U,(Color){47,129,247,90});pr=q;}}
 for(int i=1;i<n;i++)DrawLineEx((Vector2){XX(i-1),YY(v[i-1])},(Vector2){XX(i),YY(v[i])},2.5f*U,BLU2);
 for(int i=0;i<n;i++)DrawCircleV((Vector2){XX(i),YY(v[i])},4*U,BLU2);
 Txt(DateS(tt[0]),p.x,p.y+p.height+14*U,17*U,MUTE);const char*le=DateS(tt[n-1]);Txt(le,p.x+p.width-TW(le,17*U),p.y+p.height+14*U,17*U,MUTE);
 Txt("linha grossa = média móvel · tracejado = troca de sens",p.x,r.y+14*U,17*U,MUTE);
 if(CheckCollisionPointRec(M,(Rectangle){p.x-10,p.y,p.width+20,p.height})){int i=(int)roundf((M.x-p.x)/p.width*(n-1));if(i<0)i=0;if(i>=n)i=n-1;
  float x=XX(i),y=YY(v[i]);DrawLineEx((Vector2){x,p.y},(Vector2){x,p.y+p.height},1.5f*U,(Color){124,196,255,90});DrawCircleV((Vector2){x,y},7*U,BLU2);
  const char*t1=ScoreS(m,v[i]);const char*t2=TextFormat("%s · sens %.2f",DateS(tt[i]),sv[i]);float bw=fmaxf(TW(t1,24*U),TW(t2,17*U))+28*U;
  float bx=x+14*U;if(bx+bw>p.x+p.width)bx=x-14*U-bw;Rectangle b={bx,y-70*U<p.y?y+10*U:y-70*U,bw,62*U};
  DrawRectangleRounded(b,.2f,8,BG);DrawRectangleRoundedLinesEx(b,.2f,8,1.5f*U,BLU);Txt(t1,b.x+14*U,b.y+6*U,24*U,INK);Txt(t2,b.x+14*U,b.y+36*U,17*U,MUTE);}
 #undef XX
 #undef YY
}
/* throughput (ou % na mira no Tracking) agrupado por sens: média e margem de 90% de cada sens */
typedef struct{float sens,mean,lo,hi;int n;long long last;}SGrp;
static void SensChart(Rectangle r,int m){
 DrawRectangleRounded(r,.03f,8,CARD);
 SGrp g[64];int ng=0;static float sum2[64];
 for(int i=0;i<ns;i++){Sess*s=&SS[i];if(s->mode!=m)continue;float v=m==3?s->score:s->tp;if(v<=0)continue;
  int k=-1;for(int j=0;j<ng;j++)if(SameS(g[j].sens,s->sens)){k=j;break;}
  if(k<0){if(ng==64)continue;k=ng++;g[k]=(SGrp){s->sens,0,0,0,0,0};sum2[k]=0;}
  g[k].mean+=v;sum2[k]+=v*v;g[k].n++;g[k].last=s->t;}
 if(!ng){Txt(m==3?"Jogue Tracking pra ver o resultado por sens.":"Sem throughput medido ainda neste modo.",r.x+30*U,r.y+r.height/2-12*U,22*U,MUTE);return;}
 for(int k=0;k<ng;k++){float n=(float)g[k].n,mu=g[k].mean/n;g[k].mean=mu;float var=g[k].n>1?fmaxf(0,(sum2[k]-n*mu*mu)/(n-1)):0,e=g[k].n>1?1.645f*sqrtf(var/n):0;g[k].lo=mu-e;g[k].hi=mu+e;}
 /* fica com as 8 sens mais jogadas, em ordem crescente */
 for(int a=0;a<ng;a++)for(int b=a+1;b<ng;b++)if(g[b].n>g[a].n){SGrp t=g[a];g[a]=g[b];g[b]=t;}if(ng>8)ng=8;
 for(int a=0;a<ng;a++)for(int b=a+1;b<ng;b++)if(g[b].sens<g[a].sens){SGrp t=g[a];g[a]=g[b];g[b]=t;}
 int cur=-1;for(int k=0;k<ng;k++)if(SameS(g[k].sens,C.sens))cur=k;
 float mn=g[0].lo,mx=g[0].hi;for(int k=0;k<ng;k++){if(g[k].lo<mn)mn=g[k].lo;if(g[k].hi>mx)mx=g[k].hi;}
 float pad=(mx-mn)*.2f+(m==3?3:.15f);mn-=pad;mx+=pad;if(mn<0)mn=0;
 Rectangle p={r.x+80*U,r.y+56*U,r.width-110*U,r.height-160*U};
 #define VS(v) (m==3?TextFormat("%d%%",(int)roundf(v)):TextFormat("%.2f",v))
 #define YY(val) (p.y+p.height*(1-((val)-mn)/(mx-mn)))
 for(int q=0;q<=4;q++){float val=mn+(mx-mn)*q/4,y=p.y+p.height*(1-(float)q/4);DrawLineEx((Vector2){p.x,y},(Vector2){p.x+p.width,y},1,LINEC);
  const char*t=VS(val);Txt(t,p.x-14*U-TW(t,18*U),y-9*U,18*U,MUTE);}
 Txt(m==3?"% na mira por sens · barra = margem de 90%":"throughput (bits/s) por sens · barra = margem de 90%",p.x,r.y+14*U,17*U,MUTE);
 float slot=p.width/ng;int hov=-1;
 for(int k=0;k<ng;k++){float x=p.x+slot*(k+.5f);SGrp*s=&g[k];Color c=k==cur?BLU2:(Color){90,140,200,255};
  if(CheckCollisionPointRec(M,(Rectangle){x-slot/2,p.y,slot,p.height+70*U}))hov=k;
  if(hov==k)DrawRectangleRec((Rectangle){x-slot/2+4*U,p.y,slot-8*U,p.height},(Color){124,196,255,18});
  if(s->n>1){DrawLineEx((Vector2){x,YY(s->hi)},(Vector2){x,YY(s->lo)},10*U,(Color){c.r,c.g,c.b,90});
   DrawLineEx((Vector2){x-10*U,YY(s->hi)},(Vector2){x+10*U,YY(s->hi)},2*U,c);DrawLineEx((Vector2){x-10*U,YY(s->lo)},(Vector2){x+10*U,YY(s->lo)},2*U,c);}
  DrawCircleV((Vector2){x,YY(s->mean)},(k==cur?8:6)*U,c);
  if(cur>=0&&k!=cur&&g[cur].mean>0){float d=(s->mean/g[cur].mean-1)*100;const char*t=TextFormat("%+.1f%%",d);Txt(t,x+20*U,YY(s->mean)-10*U,18*U,d>=0?BLU2:BAD);}
  const char*l1=TextFormat("%.2f",s->sens);Txt(l1,x-TW(l1,21*U)/2,p.y+p.height+12*U,21*U,k==cur?INK:MUTE);
  const char*l2=k==cur?TextFormat("atual · %d",s->n):TextFormat("%d sess.",s->n);Txt(l2,x-TW(l2,16*U)/2,p.y+p.height+40*U,16*U,k==cur?BLU2:MUTE);}
 Txt("Dias, cansaço e treino também mudam o número. Quem decide a troca é o Teste de sens.",p.x,r.y+r.height-28*U,17*U,MUTE);
 if(hov>=0){SGrp*s=&g[hov];float x=p.x+slot*(hov+.5f),y=YY(s->mean);
  /* TextFormat só guarda 4 textos de uma vez: copiar pra buffers próprios */
  char a1[32],a2[32],a3[32],t1[80],t2[120],t3[64];snprintf(a1,32,"%s",VS(s->mean));snprintf(a2,32,"%s",VS(s->lo));snprintf(a3,32,"%s",VS(s->hi));
  snprintf(t1,80,"sens %.2f · %s",s->sens,a1);
  if(s->n>1)snprintf(t2,120,"%d sessões · margem %s a %s",s->n,a2,a3);else snprintf(t2,120,"1 sessão · sem margem");
  snprintf(t3,64,"última: %s",DateS(s->last));
  float bw=fmaxf(TW(t1,22*U),fmaxf(TW(t2,17*U),TW(t3,17*U)))+28*U;float bx=x+18*U;if(bx+bw>p.x+p.width)bx=x-18*U-bw;
  Rectangle b={bx,y-90*U<p.y?y+10*U:y-90*U,bw,86*U};DrawRectangleRounded(b,.2f,8,BG);DrawRectangleRoundedLinesEx(b,.2f,8,1.5f*U,BLU);
  Txt(t1,b.x+14*U,b.y+8*U,22*U,INK);Txt(t2,b.x+14*U,b.y+38*U,17*U,MUTE);Txt(t3,b.x+14*U,b.y+60*U,17*U,MUTE);}
 #undef VS
 #undef YY
}

/* ---------- páginas ---------- */
static void H1(const char*t,const char*sub,float x,float y){Txt(t,x,y,44*U,INK);if(sub)Txt(sub,x,y+56*U,21*U,MUTE);}
static void PageTrain(float x,float y,float w,float h){
 H1("Treinar","60 segundos por exercício. Esc pausa.",x,y);y+=110*U;
 int rows=(NM+2)/3;float cw=(w-40*U)/3,chh=(h-110*U-150*U-rows*20*U)/rows;if(chh>330*U)chh=330*U;
 for(int k=0;k<NM;k++){int i=ORD[k];Rectangle r={x+(k%3)*(cw+20*U),y+(k/3)*(chh+20*U),cw,chh};bool hv=CheckCollisionPointRec(M,r);
  DrawRectangleRounded(r,.06f,8,hv?ColorBrightness(CARD,.08f):CARD);DrawRectangleRoundedLinesEx(r,.06f,8,1.5f*U,hv?BLU:LINEC);
  Txt(MTAG[i],r.x+22*U,r.y+16*U,18*U,BLU2);Txt(MNAME[i],r.x+22*U,r.y+40*U,34*U,INK);Wrap(MDESC[i],r.x+22*U,r.y+84*U,r.width-44*U,18*U,MUTE);
  float last=ModeAvg(i,1,0);
  Txt(best[i]>=0?TextFormat("Recorde  %s",ScoreS(i,(float)best[i])):"Sem recorde ainda",r.x+22*U,r.y+r.height-62*U,20*U,INK);
  if(last>=0)Txt(TextFormat("Última  %s",ScoreS(i,last)),r.x+22*U,r.y+r.height-34*U,18*U,MUTE);
  Spark((Rectangle){r.x+r.width*.55f,r.y+r.height-64*U,r.width*.4f,40*U},i);
  if(hv)Txt("Jogar",r.x+r.width-22*U-TW("Jogar",21*U),r.y+20*U,21*U,BLU2);
  if(hv&&clicked){Go(i);clicked=0;}}
 float sy=y+rows*(chh+20*U);Rectangle s={x,sy,w,130*U};Panel(s);char t[200];AlertLine(t,200);int ad=AlertDir();
 Txt("Sensibilidade",s.x+24*U,s.y+20*U,24*U,INK);Txt(TextFormat("%.2f",C.sens),s.x+24*U,s.y+56*U,44*U,INK);
 Wrap(t,s.x+200*U,s.y+24*U,w-460*U,21*U,ad?BLU2:MUTE);
 if(Btn((Rectangle){s.x+w-244*U,s.y+40*U,220*U,52*U},"Teste de sens",ad?BLU:CARD,ad?WHITE:INK,22*U))page=2;}
static void PagePlay(float x,float y,float w,float h){
 H1("Playlist","Sequências que passam sozinhas de um exercício pro outro.",x,y);y+=110*U;
 {float cw=(w-3*16*U)/4;for(int k=0;k<4;k++){Rectangle r={x+k*(cw+16*U),y,cw,96*U};bool hv=CheckCollisionPointRec(M,r);
  DrawRectangleRounded(r,.15f,8,plCur==k?(Color){20,40,72,255}:(hv?ColorBrightness(CARD,.08f):CARD));DrawRectangleRoundedLinesEx(r,.15f,8,(plCur==k?2.5f:1.5f)*U,plCur==k?BLU:(hv?BLU2:LINEC));
  const char*mt=TextFormat("%d min",PLMIN(PLS[k].n));Txt(mt,r.x+22*U,r.y+14*U,38*U,INK);
  Txt(PLS[k].tag,r.x+22*U,r.y+62*U,19*U,plCur==k?BLU2:MUTE);
  const char*ne=TextFormat("%d exercícios",PLS[k].n);Txt(ne,r.x+r.width-22*U-TW(ne,17*U),r.y+66*U,17*U,MUTE);
  if(hv&&clicked){plCur=k;clicked=0;}}}
 y+=112*U;
 Rectangle c={x,y,w,540*U};Panel(c);float ix=c.x+30*U,iw=w-60*U,yy=c.y+26*U;
 {const char*tt=TextFormat("Treino de %d min",PLMIN(PLN));float tw=TW(tt,40*U);Txt(tt,ix,yy,40*U,INK);
  Txt(TextFormat("%s · %d exercícios de 60 s",PLS[plCur].tag,PLN),ix+tw+20*U,yy+14*U,21*U,MUTE);}
 if(Btn((Rectangle){c.x+w-290*U,yy,260*U,56*U},"Começar treino",BLU,WHITE,23*U)){int k=RestDue();if(k)StartRest(k,3);else StartPl();clicked=0;}
 yy+=80*U;float segW=(iw-(PLN-1)*4*U)/PLN;
 for(int i=0;i<PLN;i++){int b=PlBlock(i);Color cc=b==0?(Color){40,70,120,255}:b==1?(Color){47,110,210,255}:b==2?(Color){47,129,247,255}:b==3?(Color){90,160,250,255}:b==4?(Color){124,196,255,255}:(Color){70,100,150,255};
  Rectangle sr={ix+i*(segW+4*U),yy,segW,46*U};DrawRectangleRounded(sr,.25f,6,cc);
  const char*ab=MABB[PL[i]];Txt(ab,sr.x+(segW-TW(ab,17*U))/2,sr.y+14*U,17*U,BG);}
 Txt("G Gridshot · 6 Sixshot · mg Microgrid · m Microshot · H Headshot · T Tracking",ix,yy+56*U,17*U,MUTE);yy+=100*U;
 int nb=0;for(int b=0;b<6;b++)if(PLBS[b+1]>PLBS[b])nb++;
 float bw=(iw-(nb-1)*20*U)/nb;int col=0;
 for(int b=0;b<6;b++){if(PLBS[b+1]<=PLBS[b])continue;float bx=ix+col*(bw+20*U);col++;Txt(PLB[b],bx,yy,23*U,INK);Txt(TextFormat("%d min",PLBS[b+1]-PLBS[b]),bx,yy+32*U,18*U,BLU2);
  float by=yy+62*U;by+=Wrap(PLBD[b],bx,by,bw,18*U,MUTE)+8*U;
  for(int i=PLBS[b];i<PLBS[b+1];i++){Txt(MNAME[PL[i]],bx,by,18*U,INK);by+=24*U;}}
 y+=560*U;Rectangle hb={x,y,w,fmaxf(140*U,GetScreenHeight()-y-30*U)};Panel(hb);
 Txt("Últimos treinos",x+24*U,y+20*U,24*U,INK);float ly=y+64*U;if(!npr)Txt("Nenhum ainda.",x+24*U,ly,20*U,MUTE);
 for(int i=npr-1;i>=0&&ly<hb.y+hb.height-30*U;i--){Txt(DateS(PR[i].t),x+24*U,ly,20*U,INK);Txt(TextFormat("Treino de %d min",PLMIN(PR[i].tot)),x+240*U,ly,20*U,INK);
  Txt(TextFormat("%d/%d exercícios · %.0f min",PR[i].done,PR[i].tot,PR[i].min),x+480*U,ly,20*U,PR[i].done>=PR[i].tot?BLU2:MUTE);ly+=34*U;}}
static void PageProg(float x,float y,float w,float h){
 H1("Progresso","Recordes, evolução e últimas sessões.",x,y);y+=110*U;
 float cx=x;for(int k=0;k<NM;k++){int i=ORD[k];float bw=TW(MNAME[i],19*U)+26*U;Rectangle r={cx,y,bw,46*U};
  if(Btn(r,MNAME[i],progMode==i?BLU:CARD,INK,19*U))progMode=i;cx+=bw+8*U;}
 {const char*vl[2]={"Evolução","Por sens"};float rx=x+w;for(int k=1;k>=0;k--){float bw=TW(vl[k],21*U)+36*U;rx-=bw;
  if(Btn((Rectangle){rx,y,bw,46*U},vl[k],progView==k?BLU:CARD,INK,21*U))progView=k;rx-=10*U;}}
 y+=64*U;float lw=w*.68f,rw=w-lw-20*U,chh=420*U;
 int m=progMode,cnt=0;float first5=0,last5=0;int nf=0,nl=0;for(int i=0;i<ns;i++)if(SS[i].mode==m){cnt++;if(nf<5){first5+=SS[i].score;nf++;}}
 for(int i=ns-1;i>=0&&nl<5;i--)if(SS[i].mode==m){last5+=SS[i].score;nl++;}
 if(progView)SensChart((Rectangle){x,y,lw,chh},m);else Chart((Rectangle){x,y,lw,chh},m);
 Rectangle sp={x+lw+20*U,y,rw,chh};Panel(sp);float yy=sp.y+22*U;
 Txt(MNAME[m],sp.x+24*U,yy,26*U,INK);yy+=50*U;
 Txt("Recorde",sp.x+24*U,yy,19*U,MUTE);Txt(best[m]>=0?ScoreS(m,(float)best[m]):"-",sp.x+24*U,yy+24*U,40*U,BLU2);yy+=84*U;
 Txt("Média das últimas 5",sp.x+24*U,yy,19*U,MUTE);Txt(nl?ScoreS(m,last5/nl):"-",sp.x+24*U,yy+24*U,36*U,INK);yy+=80*U;
 Txt("Evolução vs suas 5 primeiras",sp.x+24*U,yy,19*U,MUTE);
 if(cnt>=6&&first5>0){float d=((last5/nl)/(first5/nf)-1)*100;Txt(TextFormat("%+.0f%%",d),sp.x+24*U,yy+24*U,36*U,d>=0?BLU2:BAD);}else Txt("jogue 6+",sp.x+24*U,yy+28*U,26*U,MUTE);
 yy+=80*U;Txt(TextFormat("%d sessões no total",cnt),sp.x+24*U,yy,19*U,MUTE);
 y+=chh+20*U;
 Panel((Rectangle){x,y,w,fmaxf(200*U,GetScreenHeight()-y-30*U)});
 Txt("Últimas sessões",x+24*U,y+20*U,24*U,INK);float cols[5]={0,.22f,.44f,.62f,.80f};const char*hd[5]={"Data","Modo","Resultado","Precisão","Sens"};
 float ty=y+64*U,tx=x+24*U,tw=w-48*U;for(int c=0;c<5;c++)Txt(hd[c],tx+tw*cols[c],ty,18*U,MUTE);ty+=32*U;
 int rows=(int)((GetScreenHeight()-ty-40*U)/36/U);if(rows>10)rows=10;if(rows<1)rows=1;
 if(!ns)Txt("Nenhuma sessão ainda.",tx,ty,21*U,MUTE);
 for(int k=0;k<rows&&k<ns;k++){Sess*s=&SS[ns-1-k];DrawLineEx((Vector2){tx,ty-6*U},(Vector2){tx+tw,ty-6*U},1,LINEC);
  Txt(DateS(s->t),tx,ty,20*U,INK);Txt(MNAME[s->mode],tx+tw*cols[1],ty,20*U,INK);
  Txt(ScoreS(s->mode,s->score),tx+tw*cols[2],ty,20*U,(int)roundf(s->score)>=best[s->mode]?BLU2:INK);
  Txt(s->acc>=0?TextFormat("%d%%",(int)(s->acc*100)):"-",tx+tw*cols[3],ty,20*U,INK);Txt(TextFormat("%.2f",s->sens),tx+tw*cols[4],ty,20*U,INK);ty+=36*U;}}
static void CiBar(Rectangle r,float mean,float lo,float hi){float R=.15f;
 #define CX(v) (r.x+r.width*(fmaxf(-R,fminf(R,(v)))+R)/(2*R))
 DrawLineEx((Vector2){r.x,r.y+r.height/2},(Vector2){r.x+r.width,r.y+r.height/2},1.5f*U,LINEC);
 for(int k=-1;k<=1;k+=2){float x=CX(k*.03f);for(float y=r.y;y<r.y+r.height;y+=6*U)DrawLineEx((Vector2){x,y},(Vector2){x,fminf(y+3*U,r.y+r.height)},1.2f*U,(Color){90,110,140,255});}
 DrawLineEx((Vector2){CX(0),r.y},(Vector2){CX(0),r.y+r.height},2*U,MUTE);
 float x0=CX(lo),x1=CX(hi);Color bc=lo>0?BLU2:(hi<0?BAD:(Color){90,120,170,255});
 DrawRectangleRounded((Rectangle){x0,r.y+r.height*.3f,fmaxf(2,x1-x0),r.height*.4f},1,6,(Color){bc.r,bc.g,bc.b,120});
 DrawCircleV((Vector2){CX(mean),r.y+r.height/2},fmaxf(4,r.height*.22f),bc);
 #undef CX
}
static void PageSens(float x,float y,float w,float h){
 H1("Sensibilidade","Mesma conta do CS2: 0,022° por count, FOV 90 (4:3).",x,y);y+=110*U;
 float lw=w*.42f,rw=w-lw-20*U,ph=330*U;Rectangle l={x,y,lw,ph};Panel(l);float ix=l.x+24*U,iw=lw-48*U,yy=l.y+24*U;
 Field(ix,yy,iw,"Sens do CS2",0,TextFormat("%.3g",C.sens));yy+=58*U;Field(ix,yy,iw,"DPI do mouse",1,TextFormat("%d",C.dpi));yy+=66*U;
 Txt(TextFormat("eDPI %d",(int)roundf(C.sens*C.dpi)),ix,yy,24*U,INK);yy+=34*U;
 float cm=360/(.022f*C.sens*C.dpi)*2.54f;Txt(TextFormat("%.1f cm por 360°",cm),ix,yy,24*U,INK);yy+=40*U;
 Wrap(cm<30||cm>70?"Fora da faixa comum (30 a 70 cm/360°). Pode funcionar, mas teste com calma.":"Metade dos pros do CS2 joga entre 43 e 59 cm/360°.",ix,yy,iw,19*U,cm<30||cm>70?BAD:MUTE);
 Rectangle a={x+lw+20*U,y,rw,ph};Panel(a);float ax=a.x+28*U,aw=rw-56*U;yy=a.y+24*U;
 Txt("Leitura das sessões",ax,yy,26*U,INK);yy+=50*U;Al al=GetAlert();int ad=AlertDir();char t[200];AlertLine(t,200);
 float bw=(aw-20*U)/3;const char*lb[3]={"sens alta","sem sinal","sens baixa"};int vv[3]={al.hi,al.n-al.hi-al.lo,al.lo};
 for(int i=0;i<3;i++){Rectangle c={ax+i*(bw+10*U),yy,bw,84*U};DrawRectangleRounded(c,.15f,8,CARD);Txt(TextFormat("%d",vv[i]),c.x+16*U,c.y+8*U,40*U,i==1?INK:BLU2);Txt(lb[i],c.x+16*U,c.y+54*U,18*U,MUTE);}
 yy+=100*U;yy+=Wrap(t,ax,yy,aw,21*U,ad?BLU2:MUTE);
 if(Btn((Rectangle){ax,a.y+ph-76*U,260*U,52*U},"Abrir Teste de sens",ad?BLU:CARD,ad?WHITE:INK,22*U))page=2;
 y+=ph+20*U;Rectangle hb={x,y,w,fmaxf(200*U,GetScreenHeight()-y-30*U)};Panel(hb);
 Txt("Como funciona",x+24*U,y+20*U,24*U,INK);
 Wrap("Cada sessão vira um sinal: muitos flicks passando do alvo = sens alta; quase todos curtos com correção = sens baixa (ficar um pouco curto é normal e não conta). Quando 5 das últimas 8 sessões apontam pro mesmo lado, o app sugere um Teste de sens. Quem decide a troca é o teste, não a leitura.",x+24*U,y+60*U,w*.5f-48*U,20*U,MUTE);
 float lx=x+w*.5f+12*U;Txt("Trocas decididas",lx,y+20*U,24*U,INK);float ly=y+64*U;
 if(!nch)Txt("Nenhuma ainda.",lx,ly,20*U,MUTE);
 for(int i=nch-1;i>=0&&ly<hb.y+hb.height-30*U;i--){Change*c=&CH[i];
  Txt(TextFormat("%s   %.2f -> %.2f",DateS(c->t),c->from,c->to),lx,ly,20*U,INK);
  const char*r=c->kept?"trocou":"ficou";Txt(r,lx+w*.5f-150*U,ly,20*U,c->kept?BLU2:MUTE);
  if(c->perf>-900)Txt(TextFormat("%+.1f%%",c->perf),lx+w*.5f-270*U,ly,20*U,c->perf>=0?BLU2:BAD);ly+=34*U;}}
static void PageTest(float x,float y,float w,float h){
 H1("Teste de sens","Sua sens contra outra, às cegas, na mesma sessão. Decide em 2 dias.",x,y);y+=110*U;
 float lw=w*.48f,rw=w-lw-20*U,ph=500*U;Rectangle l={x,y,lw,ph};Panel(l);float ix=l.x+28*U,iw=lw-56*U,yy=l.y+24*U;
 long long now=(long long)time(NULL);int ad=AlertDir();int hasSwitch=0;for(int i=0;i<nch;i++)if(CH[i].kept)hasSwitch=1;
 Txt("Novo teste",ix,yy,26*U,INK);yy+=48*U;
 Txt("Sua sens (A)",ix,yy,19*U,MUTE);Txt(TextFormat("%.2f",C.sens),ix,yy+24*U,48*U,INK);yy+=92*U;
 Txt("Comparar com (B)",ix,yy,19*U,MUTE);yy+=30*U;
 float pc[4]={-.10f,-.05f,.05f,.10f};int rec=ad<0?(hasSwitch?1:0):ad>0?(hasSwitch?2:3):-1;if(tPick<0)tPick=rec>=0?rec:0;
 float ow=(iw-30*U)/4;for(int i=0;i<4;i++){float v=roundf(C.sens*(1+pc[i])*100)/100;Rectangle r={ix+i*(ow+10*U),yy,ow,78*U};bool hv=CheckCollisionPointRec(M,r);
  DrawRectangleRounded(r,.18f,8,tPick==i?BLU:(hv?ColorBrightness(CARD,.1f):CARD));DrawRectangleRoundedLinesEx(r,.18f,8,1.5f*U,hv?BLU2:LINEC);
  const char*t1=TextFormat("%.2f",v);Txt(t1,r.x+(ow-TW(t1,28*U))/2,r.y+10*U,28*U,INK);const char*t2=TextFormat("%+d%%",(int)roundf(pc[i]*100));Txt(t2,r.x+(ow-TW(t2,18*U))/2,r.y+46*U,18*U,tPick==i?INK:MUTE);
  if(i==rec){const char*sg="sugerido";Txt(sg,r.x+(ow-TW(sg,16*U))/2,r.y+r.height+6*U,16*U,BLU2);}
  if(hv&&clicked)tPick=i;}
 yy+=112*U;yy+=Wrap("7 min: 1 min de aquecimento + 8 blocos de 45 s. As duas sens se alternam (A B B A) sem dizer qual é qual; os 8 s iniciais de cada bloco não contam. Repita em outro dia: a decisão soma os testes.",ix,yy,iw,18*U,MUTE);
 if(now<lockUntil)Wrap(TextFormat("Você trocou há pouco. O ideal é esperar a adaptação até %s antes de testar de novo.",DayS(lockUntil)),ix,yy+6*U,iw,18*U,BAD);
 float B=roundf(C.sens*(1+pc[tPick])*100)/100;
 if(Btn((Rectangle){ix,l.y+ph-80*U,300*U,56*U},TextFormat("Começar teste (B = %.2f)",B),BLU,WHITE,22*U)){StartTest(B);clicked=0;return;}
 Rectangle d={x+lw+20*U,y,rw,ph};Panel(d);float dx=d.x+28*U,dw=rw-56*U;yy=d.y+24*U;
 Txt("Decisão",dx,yy,26*U,INK);yy+=50*U;
 if(!ntr){Wrap("Nenhum teste ainda. Faça um teste hoje e repita em outro dia: o app junta os dois e só manda trocar se B ganhar com folga (média de +3% ou mais e margem de erro toda acima de zero). Empate = fica com a sua.",dx,yy,dw,20*U,MUTE);}
 else{TRec*L=&TR[ntr-1];Dec q=Decide(L->A,L->B);
  Txt(TextFormat("A %.2f  x  B %.2f",L->A,L->B),dx,yy,30*U,INK);yy+=44*U;
  Txt(TextFormat("%d teste%s em %d dia%s · %d pares de blocos",q.tests,q.tests==1?"":"s",q.days,q.days==1?"":"s",q.n),dx,yy,19*U,MUTE);yy+=36*U;
  if(q.n>=4){Txt(TextFormat("B %+.1f%%",q.mean*100),dx,yy,40*U,q.lo>0?BLU2:(q.hi<0?BAD:INK));Txt(TextFormat("margem de 90%%: %+.1f%% a %+.1f%%",q.lo*100,q.hi*100),dx+200*U,yy+14*U,19*U,MUTE);yy+=56*U;
   CiBar((Rectangle){dx,yy,dw,36*U},q.mean,q.lo,q.hi);Txt("-15%",dx,yy+40*U,15*U,MUTE);Txt("0",dx+dw/2-4*U,yy+40*U,15*U,MUTE);Txt("+15%",dx+dw-TW("+15%",15*U),yy+40*U,15*U,MUTE);yy+=70*U;}
  int open=L->t>decidedT&&SameS(L->A,C.sens);const char*msg;
  if(!open)msg=SameS(L->A,C.sens)?"Decidido. Quando a leitura apontar de novo, faça outro teste.":"Esse teste foi com outra sens. Faça um teste novo com a sua sens atual.";
  else if(q.verdict==1)msg="B ganhou em 2 dias ou mais. Vale trocar. Depois da troca, 2 semanas sem mexer.";
  else if(q.verdict==-1)msg="A (sua) ganhou. Fique com a sua.";
  else if(q.verdict==2)msg="Empate: a diferença está dentro do ruído. Fique com a sua; trocar não compensa.";
  else msg=q.days<2?"Repita este teste em outro dia pra confirmar. Um dia só pode ser sorte.":"Ainda indefinido. Faça mais um dia de teste.";
  yy+=Wrap(msg,dx,yy,dw,20*U,open&&q.verdict==1?BLU2:INK);
  if(open){float by=d.y+ph-80*U;
   if(q.verdict==1){if(Btn((Rectangle){dx,by,240*U,56*U},TextFormat("Trocar para %.2f",L->B),BLU,WHITE,22*U))DecideApply(1);
    if(Btn((Rectangle){dx+254*U,by,220*U,56*U},TextFormat("Ficar com %.2f",L->A),CARD,INK,22*U))DecideApply(0);}
   else if(q.verdict!=0){if(Btn((Rectangle){dx,by,240*U,56*U},TextFormat("Ficar com %.2f",L->A),BLU,WHITE,22*U))DecideApply(0);}
   else if(Btn((Rectangle){dx,by,300*U,56*U},TextFormat("Repetir (B = %.2f)",L->B),BLU,WHITE,22*U)){StartTest(L->B);clicked=0;return;}}
  if(now<lockUntil){yy+=10*U;Wrap(TextFormat("Adaptação até %s: use a sens nova em tudo, inclusive no CS2. Os primeiros minutos de cada dia tendem a ser piores e isso passa. Faça os treinos da Playlist nesses dias.",DayS(lockUntil)),dx,yy,dw,18*U,MUTE);}}
 y+=ph+20*U;Rectangle hb={x,y,w,fmaxf(160*U,GetScreenHeight()-y-30*U)};Panel(hb);
 Txt("Histórico de testes",x+24*U,y+20*U,24*U,INK);float cols[6]={0,.16f,.27f,.38f,.52f,.9f};const char*hd[6]={"Data","A","B","Diferença de B","Margem de 90% (-15% a +15%)",""};
 float ty=y+62*U,tx=x+24*U,tw=w-48*U;for(int c=0;c<5;c++)Txt(hd[c],tx+tw*cols[c],ty,18*U,MUTE);ty+=32*U;
 if(!ntr)Txt("Nenhum teste ainda.",tx,ty,20*U,MUTE);
 for(int i=ntr-1;i>=0&&ty<hb.y+hb.height-36*U;i--){TRec*r=&TR[i];DrawLineEx((Vector2){tx,ty-6*U},(Vector2){tx+tw,ty-6*U},1,LINEC);
  Txt(DateS(r->t),tx,ty,20*U,INK);Txt(TextFormat("%.2f",r->A),tx+tw*cols[1],ty,20*U,INK);Txt(TextFormat("%.2f",r->B),tx+tw*cols[2],ty,20*U,INK);
  Txt(TextFormat("%+.1f%%",r->diff*100),tx+tw*cols[3],ty,20*U,r->lo>0?BLU2:(r->hi<0?BAD:INK));
  CiBar((Rectangle){tx+tw*cols[4],ty,tw*.42f,22*U},r->diff,r->lo,r->hi);ty+=36*U;}}
static void PageAim(float x,float y,float w,float h){
 H1("Mira","Cole o código de mira do CS2 ou ajuste aqui.",x,y);y+=110*U;Rectangle p={x,y,w,fminf(h-110*U,760*U)};Panel(p);
 float pv=300*U,px=p.x+30*U,py=p.y+30*U,shh=(float)GetScreenHeight();
 DrawRectangleRounded((Rectangle){px,py,pv,pv},.06f,8,(Color){22,30,44,255});
 BeginScissorMode((int)px,(int)py,(int)pv,(int)pv);DrawX(floorf(px+pv/2),floorf(py+pv/2),shh/C.xref,4);EndScissorMode();
 Txt("zoom 4x",px+12*U,py+8*U,16*U,MUTE);
 DrawRectangleRounded((Rectangle){px,py+pv+20*U,pv,pv*.5f},.1f,8,(Color){22,30,44,255});
 BeginScissorMode((int)px,(int)(py+pv+20*U),(int)pv,(int)(pv*.5f));DrawX(floorf(px+pv/2),floorf(py+pv+20*U+pv*.25f),shh/C.xref,1);EndScissorMode();
 Txt("tamanho real",px+12*U,py+pv+28*U,16*U,MUTE);
 float ix=px+pv+50*U,iw=fminf(p.width-pv-110*U,680*U),yy=py;
 Txt("Código de mira do CS2",ix,yy,22*U,INK);yy+=34*U;
 Wrap("No CS2: Configurações > Jogo > Mira > Compartilhar ou importar > Copiar. Depois clique abaixo.",ix,yy,iw,18*U,MUTE);yy+=54*U;
 if(Btn((Rectangle){ix,yy,300*U,52*U},"Colar código do CS2",BLU,WHITE,22*U)){const char*cb=GetClipboardText();
  if(cb&&ImportCode(cb)){impCol=BLU2;SaveCfg();}else{snprintf(impMsg,200,"Não reconheci o código. Copie de novo no CS2 (começa com CS ou CSGO-).");impCol=BAD;}}
 if(impMsg[0])Wrap(impMsg,ix+320*U,yy+4*U,iw-320*U,18*U,impCol);yy+=76*U;
 DrawLineEx((Vector2){ix,yy},(Vector2){ix+iw,yy},1.5f*U,LINEC);yy+=20*U;
 Txt("Cor",ix,yy,22*U,MUTE);yy+=34*U;
 for(int i=0;i<8;i++){Rectangle r={ix+i*56*U,yy,46*U,46*U};DrawRectangleRounded(r,.3f,6,XPAL[i]);
  if(C.xr==XPAL[i].r&&C.xg==XPAL[i].g&&C.xb==XPAL[i].b)DrawRectangleRoundedLinesEx((Rectangle){r.x-4*U,r.y-4*U,r.width+8*U,r.height+8*U},.3f,6,3*U,INK);
  if(CheckCollisionPointRec(M,r)&&clicked){C.xr=XPAL[i].r;C.xg=XPAL[i].g;C.xb=XPAL[i].b;SaveCfg();}}
 yy+=70*U;int ch=0;ch|=Toggle(ix,yy,"Ponto",&C.xd);ch|=Toggle(ix+iw*.33f,yy,"Contorno",&C.xo);ch|=Toggle(ix+iw*.68f,yy,"Estilo T",&C.xt);yy+=56*U;
 ch|=StepF(ix,yy,iw,"Tamanho",&C.xl,0,60,1);yy+=54*U;ch|=StepF(ix,yy,iw,"Espessura",&C.xw,.5f,20,.5f);yy+=54*U;
 ch|=StepF(ix,yy,iw,"Espaço",&C.xgap,-10,40,1);yy+=54*U;{float a=(float)C.xa;if(StepF(ix,yy,iw,"Opacidade (0-255)",&a,25,255,25)){C.xa=(int)a;ch=1;}}yy+=54*U;
 Txt(TextFormat("Medidas em pixels numa tela de %dp; escala pra sua tela de %dp.",C.xref,(int)shh),ix,yy+6*U,17*U,MUTE);yy+=40*U;
 ch|=Toggle(ix,yy,"Mostrar FPS no canto",&C.fps);ch|=Toggle(ix+iw*.5f,yy,"Lembrete de descanso",&C.rest);if(ch)SaveCfg();}

static void FakeData(void){srand(7);long long t0=(long long)time(NULL)-86400*12;
 for(int i=0;i<36;i++){int m=i%NM;float sens=i<20?1.0f:.94f;float base=m==3?55:m==0?7000:m==1?5200:m==4?4300:m==5?3900:m==6?4100:m==7?3300:m==8?2600:3800;float sc=base*(1+i*.012f+(Rnd()-.5f)*.12f);if(m==3)sc=fminf(sc,90);
  sc=roundf(sc);PushSess((Sess){t0+i*30000,totalS++,m,i<12?1.06f:sens,sc,m==3?-1:.8f+Rnd()*.15f,i<20?.94f:1.0f,.8f,300,80,m==3?0:(i<12?3.1f:i<20?3.4f:3.55f)*(1+(Rnd()-.5f)*.14f)});if((int)sc>best[m])best[m]=(int)sc;}
 C.sens=.94f;A.baseSens=1.0f;A.baseStart=0;A.trialSens=.94f;A.trialStart=20;A.phase=3;Verdict();
 PushCh((Change){t0+86400*3,1.1f,1.0f,4,1});A.phase=0;
 for(int i=ns-8;i<ns;i++){SS[i].sig=i%4==0?0:1;SS[i].f=1;SS[i].sens=.94f;}
 {float pr1[8]={.06f,.02f,.09f,-.01f,.05f,.07f,.03f,.04f},pr2[8]={.03f,.08f,.01f,.06f,.04f,-.02f,.07f,.05f};int pm[8]={4,1,5,3,4,1,5,3};
  TRec r;memset(&r,0,sizeof r);r.t=t0+86400*10;r.A=.94f;r.B=.85f;r.n=8;for(int k=0;k<8;k++){r.pr[k]=pr1[k];r.pm[k]=pm[k];}Boot(r.pr,8,&r.diff,&r.lo,&r.hi);PushTR(r);
  r.t=t0+86400*11;for(int k=0;k<8;k++)r.pr[k]=pr2[k];Boot(r.pr,8,&r.diff,&r.lo,&r.hi);PushTR(r);}PushPl((PlRun){t0+86400*5,24,29.6f,24});PushPl((PlRun){t0+86400*8,13,16.2f,24});PushPl((PlRun){t0+86400*9,4,5.1f,4});PushPl((PlRun){t0+86400*10,8,10.3f,8});}

/* tela de carregamento: logo, mira do usuário, barra e o que está fazendo */
static float splP;
static void Splash(float target,const char*msg){
 int sw=GetScreenWidth(),shh=GetScreenHeight();U=shh/1080.f;if(sw/1920.f<U)U=sw/1920.f;
 splP+=(target-splP)*.18f;if(target-splP<.002f)splP=target;
 BeginDrawing();ClearBackground(BG);float cx=sw/2.f,cy=shh/2.f;
 for(int i=0;i<3;i++){float r=(58+i*30)*U,a=(float)GetTime()*(.4f+i*.25f)*(i%2?-1:1);DrawRing((Vector2){cx,cy-70*U},r-2.5f*U,r,a*R2D,a*R2D+90,32,(Color){47,129,247,(unsigned char)(170-i*45)});}
 DrawX(floorf(cx),floorf(cy-70*U),shh/(float)C.xref,3);
 float fz=110*U;const char*p1="P\xE2\x80\x99";float w1=TW(p1,fz),w=w1+TW("Aims",fz);Txt(p1,cx-w/2,cy+60*U,fz,INK);Txt("Aims",cx-w/2+w1,cy+60*U,fz,BLU);
 const char*tg="Treino de mira para CS2";Txt(tg,cx-TW(tg,24*U)/2,cy+190*U,24*U,MUTE);
 Rectangle b={cx-240*U,cy+260*U,480*U,6*U};DrawRectangleRounded(b,1,8,CARD);DrawRectangleRounded((Rectangle){b.x,b.y,fmaxf(b.height,b.width*splP),b.height},1,8,BLU);
 Txt(msg,cx-TW(msg,18*U)/2,cy+282*U,18*U,MUTE);
 const char*v=TextFormat("v%s",APPVER);Txt(v,sw-TW(v,16*U)-24*U,shh-40*U,16*U,(Color){60,72,90,255});
 EndDrawing();}

int main(void){
 int test=getenv("MIRA_SHOT")!=NULL;
 /* tela cheia sem borda (Alt+Tab funciona); F11 ou Alt+Enter alterna pra janela */
 SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_RESIZABLE);
 if(test)InitWindow(1600,900,"P\xE2\x80\x99" "Aims");
 else{InitWindow(1280,720,"P\xE2\x80\x99" "Aims");int mon=GetCurrentMonitor();SetWindowPosition((GetMonitorWidth(mon)-1280)/2,(GetMonitorHeight(mon)-720)/2);ToggleBorderlessWindowed();}
 SetExitKey(0);SetTargetFPS(0);if(!test)UpdStart(APPVER);int updShown=0;
 snprintf(cfgPath,sizeof cfgPath,"%spaims.cfg",GetApplicationDirectory());
 {char old[1024];snprintf(old,sizeof old,"%smiralab.cfg",GetApplicationDirectory());if(!FileExists(cfgPath)&&FileExists(old))rename(old,cfgPath);}if(!test)LoadCfg();else{A.baseSens=C.sens;FakeData();}
 if(npr&&!test)for(int k=0;k<4;k++)if(PLS[k].n==PR[npr-1].tot)plCur=k; /* abre no último treino feito */
 lead=malloc(sizeof(float)*MAXL);srand((unsigned)time(NULL));
 int cps[300],nc=0;for(int c=32;c<256;c++)cps[nc++]=c;cps[nc++]=0x2019;
 const char*fonts[]={"C:/Windows/Fonts/segoeuib.ttf","C:/Windows/Fonts/arialbd.ttf","/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"};
 F=GetFontDefault();for(int i=0;i<3;i++)if(FileExists(fonts[i])){F=LoadFontEx(fonts[i],72,cps,nc);SetTextureFilter(F.texture,TEXTURE_FILTER_BILINEAR);break;}
 Splash(.2f,"Carregando áudio");
 InitAudioDevice();audioOK=IsAudioDeviceReady();
 if(audioOK){for(int k=0;k<2;k++){int n=4410;short*s=malloc(n*2);float fr=k?220:880;for(int i=0;i<n;i++){float env=expf(-i/700.f);s[i]=(short)(sinf(i*fr*6.2832f/44100)*env*7000);}
  Wave w={(unsigned)n,44100,16,1,s};Sound snd=LoadSoundFromWave(w);if(k)sMiss=snd;else sHit=snd;free(s);}}
 Splash(.45f,"Carregando gráficos");
 const char*vs="#version 330\nin vec3 vertexPosition;in vec3 vertexNormal;uniform mat4 mvp;uniform mat4 matModel;uniform mat4 matNormal;out vec3 fN;out vec3 fP;"
  "void main(){fP=vec3(matModel*vec4(vertexPosition,1.0));fN=normalize(vec3(matNormal*vec4(vertexNormal,0.0)));gl_Position=mvp*vec4(vertexPosition,1.0);}";
 const char*fs="#version 330\nin vec3 fN;in vec3 fP;uniform vec4 colDiffuse;uniform int grid;out vec4 o;"
  "void main(){vec3 n=normalize(fN);vec3 L=normalize(vec3(0.4,1.0,0.6));float d=abs(dot(n,L));vec3 c=colDiffuse.rgb*(0.5+0.6*d);"
  "if(grid==1){vec2 g=abs(n.y)>0.5?fP.xz:(abs(n.x)>0.5?fP.zy:fP.xy);vec2 f=abs(fract(g/4.0)-0.5);float w=fwidth(g.x/4.0)*1.5+0.012;float l=1.0-smoothstep(0.5-w,0.5,max(f.x,f.y));c=mix(vec3(0.10,0.17,0.29),c,l);}"
  "else if(grid==0){vec3 V=normalize(-fP);vec3 Hh=normalize(L+V);c+=pow(max(dot(n,Hh),0.0),40.0)*0.4;}o=vec4(c,1.0);}";
 Shader sh=LoadShaderFromMemory(vs,fs);int gridLoc=GetShaderLocation(sh,"grid");
 Model room=LoadModelFromMesh(GenMeshCube(80,36,70));room.materials[0].shader=sh;
 Model ball=LoadModelFromMesh(GenMeshSphere(1,32,32));ball.materials[0].shader=sh;
 Model box=LoadModelFromMesh(GenMeshCube(1,1,1));box.materials[0].shader=sh;
 /* segura a tela de load pelo menos 1,4 s e espera a checagem de atualização (até 3,5 s); qualquer tecla ou clique pula */
 {int shot=0;while(!WindowShouldClose()){double el=GetTime();int us=test?UPD_LATEST:UpdState();int chk=us==UPD_CHECKING||us==UPD_IDLE;
  int fin=el>=1.4&&(!chk||el>=3.5);const char*ms=chk&&!fin?"Procurando atualização":us==UPD_DOWNLOADING||us==UPD_READY?TextFormat("Nova versão %s encontrada",UpdRemote()):"Pronto";
  Splash(fin?1:(chk?.8f:.95f),ms);if(test&&!shot&&el>=.9){TakeScreenshot("w_splash.png");shot=1;}
  if(fin&&splP>=.995f)break;if(el>.3&&(GetKeyPressed()||IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))break;}}
 Camera3D cam={0};cam.up=(Vector3){0,1,0};cam.fovy=73.74f;cam.projection=CAMERA_PERSPECTIVE;
 int frameN=0;A.phase=0;

 while(!WindowShouldClose()&&!quit){
  double now=GetTime();float dt=GetFrameTime();if(dt>.05f)dt=.05f;frameN++;
  int sw=GetScreenWidth(),shh=GetScreenHeight();U=shh/1080.f;if(sw/1920.f<U)U=sw/1920.f;
  M=GetMousePosition();clicked=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
  if(IsKeyPressed(KEY_F11)||((IsKeyDown(KEY_LEFT_ALT)||IsKeyDown(KEY_RIGHT_ALT))&&(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)))){
   if(state==S_COUNT||state==S_PLAY){state=S_PAUSE;EnableCursor();}ToggleBorderlessWindowed();}
  if(state==S_COUNT||state==S_PLAY){Vector2 d=GetMouseDelta();if(skipF>0){skipF--;d=(Vector2){0,0};}
   float k=.022f*playSens;yaw+=d.x*k;pitch-=d.y*k;if(pitch>89)pitch=89;if(pitch<-89)pitch=-89;
   if(IsKeyPressed(KEY_ESCAPE)||(!IsWindowFocused()&&!test)){state=S_PAUSE;EnableCursor();clicked=0;}}
  else if(state!=S_PAUSE){yaw=sinf((float)now/4)*6;pitch=(mode==5&&state!=S_MENU?0:2)+sinf((float)now/5.2f)*2;}
  if(plOn&&(state==S_COUNT||state==S_PLAY||state==S_RESULT))plElapsed+=dt;
  if(state==S_COUNT){tCount-=dt;if(tCount<=0){RestIdle(now);state=S_PLAY;lastHit=now;startT=now;ResetPath();prevYawT=yaw;}}
  if(state==S_PLAY){tLeft-=dt;rsShort+=dt;rsLong+=dt;rsLastPlay=now;if(np<MAXP)path[np++]=(PS){now,yaw,pitch};
   if(mode==3)StepTrack(dt,now);else if(mode==8)StepSwitch(dt,now);else{if(mode==6)StepMov(dt);if(clicked)Shoot();}
   if(mode==2&&nt==0)SpawnMicro();
   if(tLeft<=0){Finish();clicked=0;}}
  if(state==S_RESULT&&plOn){plAuto-=dt;if(plAuto<=0||IsKeyPressed(KEY_SPACE)){plIdx++;if(plIdx>=PLN||plElapsed>=PLCAP)EndPl(1);else{int k=RestDue();if(k)StartRest(k,1);else StartMode(PL[plIdx]);}}}
  if(state==S_REST){rsLeft-=dt;if(rsLeft<0)rsLeft=0;if(IsKeyPressed(KEY_ESCAPE)||(rsLeft<=0&&IsKeyPressed(KEY_SPACE)))RestEnd(rsLeft<=0);}

  cam.position=(Vector3){0,0,0};cam.target=Dir(yaw,pitch);
  BeginDrawing();ClearBackground(BG);
  int inGame=state!=S_MENU;
  if(inGame){BeginMode3D(cam);int one=1,zero=0,flat=2;SetShaderValue(sh,gridLoc,&one,SHADER_UNIFORM_INT);rlDisableBackfaceCulling();
   DrawModel(room,(Vector3){0,5,-12},1,(Color){18,24,34,255});rlEnableBackfaceCulling();
   if(mode==5&&state!=S_PLDONE){DrawModelEx(box,(Vector3){0,-3.72f,-14},(Vector3){0,1,0},0,(Vector3){90,.2f,50},(Color){22,30,44,255});
    SetShaderValue(sh,gridLoc,&flat,SHADER_UNIFORM_INT);
    if(state!=S_RESULT)for(int i=0;i<nt;i++){Tgt*t=&tg[i];Vector3 c=Dir(t->y,0);c.x*=t->d;c.z*=t->d;Vector3 rt={cosf(t->y*D2R),0,sinf(t->y*D2R)};float ang=-t->y;Color bc={52,64,84,255};
     struct{float ox,oy,w,h,dp;}parts[6]={{0,-1.045f,.9f,1.35f,.45f},{-.58f,-1.05f,.22f,1.25f,.25f},{.58f,-1.05f,.22f,1.25f,.25f},{-.22f,-2.67f,.32f,1.9f,.35f},{.22f,-2.67f,.32f,1.9f,.35f},{0,-.3f,.18f,.12f,.18f}};
     for(int k=0;k<6;k++){Vector3 pp={c.x+rt.x*parts[k].ox,parts[k].oy,c.z+rt.z*parts[k].ox};DrawModelEx(box,pp,(Vector3){0,1,0},ang,(Vector3){parts[k].w,parts[k].h,parts[k].dp},bc);}}}
   SetShaderValue(sh,gridLoc,&zero,SHADER_UNIFORM_INT);
   if(state==S_COUNT||state==S_PLAY||state==S_PAUSE)for(int i=0;i<nt;i++){Vector3 p=Dir(tg[i].y,tg[i].p);float r=tg[i].d*tanf(tg[i].rA*D2R);
    DrawModelEx(ball,(Vector3){p.x*tg[i].d,p.y*tg[i].d,p.z*tg[i].d},(Vector3){0,1,0},0,(Vector3){r,r,r},((mode==3&&onT)||(mode==8&&i==swOn))?(Color){150,215,255,255}:(Color){40,130,255,255});}
   EndMode3D();}
  if(state==S_COUNT||state==S_PLAY){DrawX(floorf(sw/2.f),floorf(shh/2.f),shh/(float)C.xref,1);
   float fz=34*U;const char*a=TextFormat("%.1f",tLeft>0?tLeft:0);const char*b;const char*c="";
   if(mode==3)b=TextFormat("%d%% na mira",totTime>0?(int)(onTime/totTime*100):0);else{b=TextFormat("%d kills",hits);c=mode==8?(totTime>0?TextFormat("%d%%",(int)(onTime/totTime*100)):"-"):shots?TextFormat("%d%%",hits*100/shots):"-";}
   float x=sw/2.f-200*U;Txt(a,x,16*U,fz,INK);Txt(b,x+130*U,16*U,fz,INK);Txt(c,x+340*U,16*U,fz,MUTE);
   if(plOn)Txt(TextFormat("Treino de %d min · %d/%d · %s · %02d:%02d",PLMIN(PLN),plIdx+1,PLN,PLB[PlBlock(plIdx)],(int)plElapsed/60,(int)plElapsed%60),24*U,16*U,20*U,BLU2);
   if(testOn)Txt(tIdx<0?"Teste de sens · aquecimento (sua sens)":TextFormat("Teste de sens · bloco %d/8 · %s",tIdx+1,TLabel(tIdx)),24*U,16*U,20*U,BLU2);
   if(state==S_COUNT){const char*t=TextFormat("%d",(int)ceilf(tCount));Txt(t,sw/2.f-TW(t,140*U)/2,shh*.3f,140*U,INK);
    const char*nm=MNAME[mode];Txt(nm,sw/2.f-TW(nm,40*U)/2,shh*.3f+160*U,40*U,BLU2);
    if(testOn&&tIdx>=0){const char*lb=TLabel(tIdx);Txt(lb,sw/2.f-TW(lb,56*U)/2,shh*.3f-90*U,56*U,TBlockIsA(tIdx)==tLab1A?INK:BLU2);
     if(tIdx==0||TBlockIsA(tIdx)!=TBlockIsA(tIdx-1)){const char*tc="troca de sens";Txt(tc,sw/2.f-TW(tc,24*U)/2,shh*.3f+214*U,24*U,MUTE);}}}}

  if(state==S_MENU){
   if(clicked&&editF>=0)CommitEdit();
   if(editF>=0){int ch;while((ch=GetCharPressed())>0){int l=strlen(ebuf);if(l<10&&((ch>='0'&&ch<='9')||ch=='.'||ch==',')){ebuf[l]=(char)ch;ebuf[l+1]=0;}}
    if(IsKeyPressed(KEY_BACKSPACE)&&ebuf[0])ebuf[strlen(ebuf)-1]=0;
    if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER))CommitEdit();
    if(IsKeyPressed(KEY_ESCAPE))editF=-1;}
   float sb=280*U;DrawRectangle(0,0,(int)sb,shh,SIDE);DrawLineEx((Vector2){sb,0},(Vector2){sb,(float)shh},1.5f*U,LINEC);
   Txt("P\xE2\x80\x99",32*U,36*U,46*U,INK);Txt("Aims",32*U+TW("P\xE2\x80\x99",46*U),36*U,46*U,BLU);
   const char*nav[6]={"Treinar","Playlist","Teste de sens","Progresso","Sensibilidade","Mira"};
   for(int i=0;i<6;i++){Rectangle r={16*U,130*U+i*62*U,sb-32*U,52*U};bool hv=CheckCollisionPointRec(M,r);
    if(page==i||hv)DrawRectangleRounded(r,.25f,8,page==i?CARD:(Color){14,19,27,255});if(page==i)DrawRectangleRounded((Rectangle){r.x,r.y+12*U,5*U,r.height-24*U},1,4,BLU);
    Txt(nav[i],r.x+24*U,r.y+(r.height-24*U)/2,24*U,page==i?INK:MUTE);
    if(i==2&&AlertDir())DrawCircleV((Vector2){r.x+r.width-22*U,r.y+r.height/2},6*U,BLU2);
    if(hv&&clicked){page=i;editF=-1;}}
   Txt("Sens atual",32*U,shh-200*U,19*U,MUTE);Txt(TextFormat("%.2f",C.sens),32*U,shh-174*U,40*U,INK);
   Txt(TextFormat("%d DPI · eDPI %d",C.dpi,(int)roundf(C.sens*C.dpi)),32*U,shh-124*U,18*U,MUTE);
   {int us=UpdState();const char*ut=us==UPD_CHECKING?"procurando atualização":us==UPD_DOWNLOADING?TextFormat("baixando %s",UpdRemote()):us==UPD_READY?TextFormat("instalando %s",UpdRemote()):us==UPD_LATEST?"atualizado":us==UPD_FAIL?"sem conexão p/ atualizar":"";
    Txt(TextFormat("v%s · %s",APPVER,ut),32*U,shh-230*U,16*U,us==UPD_READY||us==UPD_DOWNLOADING?BLU2:MUTE);
    if(us==UPD_READY){if(updShown>2){SaveCfg();if(UpdApplyAndRestart())quit=1;}updShown++;}}
   Txt("F11: janela / tela cheia",32*U,shh-104*U,15*U,MUTE);
   if(Btn((Rectangle){24*U,shh-80*U,sb-48*U,50*U},"Sair",CARD,INK,22*U))quit=1;
   float cx=sb+48*U,cw=fminf(sw-sb-96*U,1500*U),cy=40*U,ch2=shh-70*U;
   if(page==0)PageTrain(cx,cy,cw,ch2);else if(page==1)PagePlay(cx,cy,cw,ch2);else if(page==2)PageTest(cx,cy,cw,ch2);else if(page==3)PageProg(cx,cy,cw,ch2);else if(page==4)PageSens(cx,cy,cw,ch2);else PageAim(cx,cy,cw,ch2);}
  if(C.fps){const char*t=TextFormat("%d fps",GetFPS());Txt(t,sw-TW(t,20*U)-16*U,10*U,20*U,MUTE);}

  if(state==S_PAUSE){DrawRectangle(0,0,sw,shh,(Color){0,0,0,120});float W=640*U,h=230*U,x=(sw-W)/2,y=(shh-h)/2;Panel((Rectangle){x,y,W,h});
   Txt("Pausado",x+28*U,y+24*U,34*U,INK);Txt(testOn?"Menu cancela o teste de sens.":plOn?"Menu encerra o treino.":"Continuar trava o mouse de novo.",x+28*U,y+72*U,21*U,MUTE);
   Txt("F11 ou Alt+Enter: janela / tela cheia · Alt+Tab também funciona",x+28*U,y+104*U,17*U,MUTE);
   if(Btn((Rectangle){x+28*U,y+140*U,190*U,56*U},"Continuar",BLU,WHITE,22*U)){state=S_COUNT;tCount=1;skipF=3;trev=now+1;DisableCursor();}
   else if(Btn((Rectangle){x+232*U,y+140*U,170*U,56*U},"Reiniciar",CARD,INK,22*U)){if(testOn)TestStartBlock();else StartMode(mode);}
   else if(Btn((Rectangle){x+416*U,y+140*U,190*U,56*U},"Menu",CARD,INK,22*U)){nt=0;if(testOn){TestAbort();page=2;}if(plOn)EndPl(0);state=S_MENU;}}
  if(state==S_RESULT){DrawRectangle(0,0,sw,shh,(Color){0,0,0,140});float W=800*U,h=plOn?700*U:640*U,x=(sw-W)/2,y=(shh-h)/2;Panel((Rectangle){x,y,W,h});
   Txt(MNAME[mode],x+28*U,y+24*U,38*U,INK);
   if(rRecord){const char*t="NOVO RECORDE";float bw=TW(t,18*U)+28*U;Rectangle b={x+W-28*U-bw,y+30*U,bw,36*U};DrawRectangleRounded(b,.5f,8,BLU);Txt(t,b.x+14*U,b.y+8*U,18*U,WHITE);}
   Txt(rCmp,x+28*U,y+72*U,21*U,rCmpCol);
   float sw3=(W-56*U-20*U)/3;for(int i=0;i<rN;i++){Rectangle r={x+28*U+(i%3)*(sw3+10*U),y+112*U+(i/3)*100*U,sw3,90*U};
    DrawRectangleRounded(r,.12f,8,CARD);DrawRectangleRoundedLinesEx(r,.12f,8,1.5f*U,LINEC);
    Txt(rStat[i],r.x+16*U,r.y+10*U,38*U,i==0?BLU2:INK);Txt(rLab[i],r.x+16*U,r.y+56*U,i==5&&mode==5?16*U:19*U,MUTE);}
   float yy=y+112*U+((rN+2)/3)*100*U+14*U;yy+=Wrap(rWhy,x+28*U,yy,W-56*U,21*U,INK)+4*U;
   Txt(rRec,x+28*U,yy,20*U,rCol);yy+=40*U;DrawLineEx((Vector2){x+28*U,yy},(Vector2){x+W-28*U,yy},1.5f*U,LINEC);yy+=16*U;
   Wrap(rAdv,x+28*U,yy,W-56*U,21*U,AlertDir()?BLU2:MUTE);
   if(plOn){int last=plIdx+1>=PLN||plElapsed>=PLCAP;float py=y+h-150*U;
    Rectangle pb={x+28*U,py,W-56*U,8*U};DrawRectangleRounded(pb,1,8,CARD);DrawRectangleRounded((Rectangle){pb.x,pb.y,pb.width*(plIdx+1)/(float)PLN,pb.height},1,8,BLU);
    Txt(last?TextFormat("Treino de %d min · %d/%d · último exercício. Fechando em %ds.",PLMIN(PLN),plIdx+1,PLN,(int)ceilf(plAuto)):
     TextFormat("Treino de %d min · %d/%d · próximo: %s (%s) em %ds",PLMIN(PLN),plIdx+1,PLN,MNAME[PL[plIdx+1]],PLB[PlBlock(plIdx+1)],(int)ceilf(plAuto)),x+28*U,py+20*U,21*U,BLU2);
    if(Btn((Rectangle){x+28*U,y+h-84*U,260*U,56*U},last?"Ver resumo":"Próximo agora (Espaço)",BLU,WHITE,21*U))plAuto=0;
    else if(Btn((Rectangle){x+302*U,y+h-84*U,200*U,56*U},"Parar treino",CARD,INK,22*U)){EndPl(0);state=S_MENU;}}
   else{if(Btn((Rectangle){x+28*U,y+h-84*U,230*U,56*U},"Jogar de novo",BLU,WHITE,22*U))Go(mode);
    else if(Btn((Rectangle){x+272*U,y+h-84*U,170*U,56*U},"Menu",CARD,INK,22*U)){state=S_MENU;if(AlertDir())page=2;}}}
  if(state==S_TESTDONE){DrawRectangle(0,0,sw,shh,(Color){0,0,0,150});float W=880*U,h=700*U,x=(sw-W)/2,y=(shh-h)/2;Panel((Rectangle){x,y,W,h});
   Txt("Teste de sens concluído",x+28*U,y+24*U,38*U,INK);
   float s1=tLab1A?tA:tB,s2=tLab1A?tB:tA;
   Txt(TextFormat("Sens 1 era %.2f%s · Sens 2 era %.2f%s",s1,tLab1A?" (a sua)":"",s2,tLab1A?"":" (a sua)"),x+28*U,y+76*U,22*U,BLU2);
   float yy=y+130*U;
   if(tResN<3)Wrap("Teste incompleto: poucos blocos com dados. Tente de novo.",x+28*U,yy,W-56*U,22*U,BAD);
   else{Txt(TextFormat("B (%.2f) %+.1f%% vs A (%.2f)",tB,tMean*100,tA),x+28*U,yy,34*U,tLo>0?BLU2:(tHi<0?BAD:INK));yy+=48*U;
    Txt(TextFormat("margem de 90%%: %+.1f%% a %+.1f%% · %d pares de blocos",tLo*100,tHi*100,tResN),x+28*U,yy,19*U,MUTE);yy+=36*U;
    CiBar((Rectangle){x+28*U,yy,W-56*U,40*U},tMean,tLo,tHi);yy+=58*U;
    for(int k=0;k<NM;k++){int m=ORD[k];if(!tModeN[m])continue;Txt(MNAME[m],x+28*U,yy,21*U,INK);float dm=tModeD[m]/tModeN[m]*100;Txt(TextFormat("%+.1f%%",dm),x+260*U,yy,21*U,dm>=0?BLU2:BAD);
     Txt(m==3?"% na mira":"throughput",x+400*U,yy,18*U,MUTE);yy+=34*U;}
    yy+=8*U;Dec q=Decide(tA,tB);const char*msg;
    if(tLo>0&&tMean>=.03f)msg="Hoje a B foi melhor. Repita em outro dia pra confirmar antes de trocar.";
    else if(tHi<0&&tMean<=-.03f)msg="Hoje a sua sens (A) foi melhor.";
    else msg="Empate hoje: a diferença ficou dentro do ruído.";
    yy+=Wrap(msg,x+28*U,yy,W-56*U,21*U,INK);
    if(q.days>=2)Wrap(q.verdict==1?"Somando os dias: B ganhou. Veja a aba Teste de sens pra trocar.":q.verdict==-1?"Somando os dias: a sua ganhou.":q.verdict==2?"Somando os dias: empate. Fique com a sua.":"Somando os dias: ainda indefinido.",x+28*U,yy+6*U,W-56*U,21*U,BLU2);}
   if(Btn((Rectangle){x+28*U,y+h-84*U,240*U,56*U},"Ver decisão",BLU,WHITE,22*U)){state=S_MENU;page=2;}
   else if(Btn((Rectangle){x+282*U,y+h-84*U,170*U,56*U},"Menu",CARD,INK,22*U)){state=S_MENU;}}
  if(state==S_PLDONE){DrawRectangle(0,0,sw,shh,(Color){0,0,0,150});float W=860*U,h=660*U,x=(sw-W)/2,y=(shh-h)/2;Panel((Rectangle){x,y,W,h});
   Txt(TextFormat("Treino de %d min concluído",PLMIN(PLN)),x+28*U,y+24*U,38*U,INK);
   Txt(TextFormat("%d exercícios · %d:%02d min · %d recorde%s",plDone,(int)plElapsed/60,(int)plElapsed%60,plRec,plRec==1?"":"s"),x+28*U,y+76*U,22*U,BLU2);
   float yy=y+130*U;const char*hd[3]={"Modo","Média no treino","vs sua média antes"};float cx3[3]={0,.4f,.7f};
   for(int c=0;c<3;c++)Txt(hd[c],x+28*U+(W-56*U)*cx3[c],yy,18*U,MUTE);yy+=34*U;
   for(int k=0;k<NM;k++){int m=ORD[k];float s=0;int c=0;for(int i=0;i<plDone;i++)if(PL[i]==m){s+=plSc[i];c++;}if(!c)continue;s/=c;
    DrawLineEx((Vector2){x+28*U,yy-6*U},(Vector2){x+W-28*U,yy-6*U},1,LINEC);
    Txt(MNAME[m],x+28*U,yy,21*U,INK);Txt(ScoreS(m,s),x+28*U+(W-56*U)*.4f,yy,21*U,INK);
    if(plBase[m]>0){float d=(s/plBase[m]-1)*100;Txt(TextFormat("%+.0f%%",d),x+28*U+(W-56*U)*.7f,yy,21*U,d>=0?BLU2:BAD);}else Txt("primeira vez",x+28*U+(W-56*U)*.7f,yy,21*U,MUTE);yy+=40*U;}
   Wrap("O aquecimento puxa a média pra baixo; compare treinos do mesmo tamanho na aba Playlist e o progresso de cada modo na aba Progresso.",x+28*U,yy+10*U,W-56*U,19*U,MUTE);
   if(Btn((Rectangle){x+28*U,y+h-84*U,200*U,56*U},"Menu",BLU,WHITE,22*U)){state=S_MENU;page=1;}}
  if(state==S_REST){DrawRectangle(0,0,sw,shh,(Color){0,0,0,170});float W=780*U,h=600*U,x=(sw-W)/2,y=(shh-h)/2;Panel((Rectangle){x,y,W,h});
   int lg=rsKind==2;Txt(lg?"Pausa longa":"Descanse um pouco",x+28*U,y+24*U,38*U,INK);
   Wrap(lg?"Já foi 1 hora de mira. Levante e se mexa uns minutos: mão, punho e olhos agradecem.":"20 minutos jogando sem parar. Um minuto de pausa alivia mão e olhos, e a mira tende a voltar melhor.",x+28*U,y+76*U,W-56*U,21*U,MUTE);
   int s=(int)ceilf((float)rsLeft);const char*ct=rsLeft>0?TextFormat("%d:%02d",s/60,s%60):"Pronto!";Txt(ct,x+28*U,y+150*U,72*U,rsLeft>0?BLU2:INK);
   Rectangle pb={x+28*U,y+248*U,W-56*U,8*U};DrawRectangleRounded(pb,1,8,CARD);DrawRectangleRounded((Rectangle){pb.x,pb.y,pb.width*(float)(1-rsLeft/rsTotal),pb.height},1,8,BLU);
   float yy=y+284*U;const char**tp=lg?RTIP2:RTIP1;for(int i=0;i<4;i++){DrawCircleV((Vector2){x+36*U,yy+11*U},4*U,BLU2);yy+=Wrap(tp[i],x+52*U,yy,W-80*U,20*U,INK)+6*U;}
   Txt(TextFormat("Hoje: %d min de treino",TodayMin()),x+28*U,y+h-128*U,18*U,MUTE);
   const char*nx=rsAfter==1?"Continuar treino":rsAfter==3?"Começar treino":rsAfter==2?TextFormat("Jogar %s",MNAME[rsMode]):"Continuar";
   if(rsLeft<=0){if(Btn((Rectangle){x+28*U,y+h-84*U,280*U,56*U},TextFormat("%s (Espaço)",nx),BLU,WHITE,21*U))RestEnd(1);}
   else if(Btn((Rectangle){x+28*U,y+h-84*U,220*U,56*U},"Pular (Esc)",CARD,INK,22*U))RestEnd(0);
   if(state==S_REST&&Btn((Rectangle){x+W-28*U-170*U,y+h-84*U,170*U,56*U},"Menu",CARD,INK,22*U)){rsAfter=0;RestEnd(rsLeft<=0);}}
  EndDrawing();

  if(test){
   if(frameN==20)TakeScreenshot("w_train.png");
   if(frameN==21)page=1;
   if(frameN==24)TakeScreenshot("w_play.png");
   if(frameN==25){page=5;ImportCode("CSvbPubOq37zTGqtsPTP5QTrp5CB4xFXiKRLfzJsm49ZRe");impCol=BLU2;}
   if(frameN==28)TakeScreenshot("w_aim.png");
   if(frameN==29){mode=5;Setup();state=S_PLAY;tLeft=40;for(int i=0;i<1;i++){}}
   if(frameN==32)TakeScreenshot("w_head.png");
   if(frameN==33){mode=4;Setup();state=S_PLAY;}
   if(frameN==36)TakeScreenshot("w_microgrid.png");
   if(frameN==37){plCur=3;plOn=1;plIdx=4;plElapsed=301;plDone=0;for(int m=0;m<NM;m++)plBase[m]=ModeAvg(m,10,0);mode=1;Setup();state=S_PLAY;hits=70;shots=80;Finish();plAuto=7;}
   if(frameN==40)TakeScreenshot("w_plres.png");
   if(frameN==41){for(int i=0;i<PLN;i++)plSc[i]=ModeAvg(PL[i],10,0)*1.03f;plDone=PLN;plElapsed=PLCAP-35;plRec=2;state=S_PLDONE;plOn=0;}
   if(frameN==44)TakeScreenshot("w_pldone.png");
   if(frameN==45){state=S_MENU;page=2;}
   if(frameN==48)TakeScreenshot("x_test.png");
   if(frameN==49)page=4;
   if(frameN==52)TakeScreenshot("x_sens.png");
   if(frameN==53){StartTest(.85f);tIdx=2;TestStartBlock();}
   if(frameN==56)TakeScreenshot("x_count.png");
   if(frameN==57){for(int i=0;i<8;i++)tBm[i]=TBlockIsA(i)?3.0f:3.0f*(1.04f+.03f*((i*7)%5-2)/2);tIdx=7;mode=3;TestFinish();}
   if(frameN==60)TakeScreenshot("x_done.png");
   if(frameN==61){state=S_MENU;page=3;progMode=0;progView=1;}
   if(frameN==64)TakeScreenshot("x_sensprog.png");
   if(frameN==65)progMode=3;
   if(frameN==68)TakeScreenshot("x_sensprog_track.png");
   if(frameN==69){page=1;plCur=2;}
   if(frameN==72)TakeScreenshot("x_play15.png");
   if(frameN==73)plCur=3;
   if(frameN==76)TakeScreenshot("x_play30.png");
   if(frameN==77){plOn=0;rsMode=0;StartRest(1,2);rsLeft=37;}
   if(frameN==80)TakeScreenshot("x_rest.png");
   if(frameN==81){StartRest(2,1);plOn=1;plCur=3;plIdx=12;rsLeft=0;}
   if(frameN==84)TakeScreenshot("x_rest_long.png");
   if(frameN==85){state=S_MENU;plOn=0;page=0;}
   if(frameN==88)TakeScreenshot("x_train9.png");
   if(frameN==89){mode=6;Setup();state=S_PLAY;tLeft=42;}
   if(frameN==100)TakeScreenshot("x_movshot.png");
   if(frameN==101){mode=8;Setup();state=S_PLAY;tLeft=42;}
   if(frameN==104)TakeScreenshot("x_switch.png");
   if(frameN==105){mode=7;Setup();yaw=tg[0].y-6;state=S_PLAY;}
   if(frameN==108)TakeScreenshot("x_flick180.png");
   if(frameN==109){state=S_MENU;page=3;progMode=6;progView=0;}
   if(frameN==112)TakeScreenshot("x_prog9.png");
   if(frameN==113)break;}
 }
 if(!test)SaveCfg();CloseWindow();return 0;}
