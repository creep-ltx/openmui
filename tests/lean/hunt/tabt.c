/* time of a page switch in a page group with a Title of eight tabs (EClock), and the screen after it */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <devices/timer.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>
#include <proto/timer.h>
#include <clib/alib_protos.h>
#ifndef MUIC_Title
#define MUIC_Title "Title.mui"
#endif
struct Library *MUIMasterBase; struct Device *TimerBase; static struct timerequest tr; static BPTR f; static char t[300];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static Object *tx(const char*s){return MUI_NewObject(MUIC_Text,MUIA_Text_Contents,(ULONG)s,TAG_DONE);}
static ULONG sum(struct Window*w){ULONG h=5381;int x,y;for(y=0;y<w->Height;y++)for(x=0;x<w->Width;x++)h=h*33+ReadPixel(w->RPort,x,y);return h;}
int main(void){static const char*n[]={"One","Two","Three","Four","Five","Six","Seven","Eight"};Object*app,*win,*g,*ti;ULONG s=0;int i,k,r;struct EClockVal a,b;ULONG e=0;struct Window*w;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",21);OpenDevice("timer.device",UNIT_ECLOCK,(struct IORequest*)&tr,0);TimerBase=tr.tr_node.io_Device;
 ti=MUI_NewObject(MUIC_Title,TAG_DONE);for(i=0;i<8;i++)DoMethod(ti,OM_ADDMEMBER,(ULONG)tx(n[i]));
 g=MUI_NewObject(MUIC_Group,MUIA_Group_PageMode,TRUE,MUIA_Group_Child,(ULONG)ti,TAG_DONE);for(i=0;i<8;i++)DoMethod(g,OM_ADDMEMBER,(ULONG)tx(n[7-i]));
 win=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"w",MUIA_Window_LeftEdge,10,MUIA_Window_TopEdge,20,MUIA_Window_Width,600,MUIA_Window_RootObject,(ULONG)g,TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"TABT",MUIA_Application_Window,(ULONG)win,TAG_DONE);
 set(win,MUIA_Window_Open,TRUE);for(k=0;k<4;k++)DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);
 for(r=0;r<5;r++){ReadEClock(&a);for(i=0;i<16;i++)set(g,MUIA_Group_ActivePage,(i*3+1)&7);e=ReadEClock(&b);SAY("switch %ld us\n",(LONG)((b.ev_lo-a.ev_lo)*125/(e/500)*4/16*1));}
 get(win,MUIA_Window_Window,&w);
 for(i=0;i<8;i++){ULONG h1,h2;set(g,MUIA_Group_ActivePage,(i*5+2)&7);h1=sum(w);MUI_Redraw(ti,MADF_DRAWOBJECT);h2=sum(w);SAY("page %ld %s %08lx\n",(LONG)((i*5+2)&7),h1==h2?"same as redrawn":"DIFFERENT",h1);}
 SAY("up\n");for(i=0;i<12;i++){DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);Delay(25);}
 set(win,MUIA_Window_Open,FALSE);MUI_DisposeObject(app);SAY("ok\n");CloseDevice((struct IORequest*)&tr);Close(f);CloseLibrary(MUIMasterBase);return 0;}
