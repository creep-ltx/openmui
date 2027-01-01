/* Graph.mcc: reads, draws, resets. arg 1 two curves, text; 2 one average curve; 3 reset and many values; 4 bare */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libraries/mui.h>
#define STACKED
#define MUIB_AROS 0x90470000
#define IPTR ULONG
#define MUIOBJMACRO_START(x) 0
#include "../../../workbench/classes/zune/graph/graph.h"
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[400]; static LONG reads, big;
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static ULONG saw(register struct Hook*h __asm("a0"),register ULONG*v __asm("a2"),register APTR d __asm("a1")){static ULONG n;reads++;n=(n+17)%(big?300:97);*v=n;return 0;}
static ULONG up(register struct Hook*h __asm("a0"),register ULONG*v __asm("a2"),register APTR d __asm("a1")){static ULONG n;n=(n+(ULONG)d)%90;*v=n;return 0;}
static struct Hook hs={{0},(HOOKFUNC)saw},hu={{0},(HOOKFUNC)up,0,(APTR)6};
static ULONG red[3]={0xffffffff,0,0},blue[3]={0,0,0xffffffff},pink[3]={0xffffffff,0xaaaaaaaa,0xaaaaaaaa};
static void all(const char*w,Object*o){static const ULONG a[]={MUIA_Graph_EntryCount,MUIA_Graph_PeriodInterval,MUIA_Graph_ValueCeiling};int i;SAY("%s:",w);for(i=0;i<3;i++){ULONG v=0xdead;LONG r=GetAttr(a[i],o,&v);SAY(" %ld/%ld",r,v);}SAY(" reads %ld\n",reads);}
static void wait(Object*app,int n){ULONG s;while(n--){DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);Delay(2);}}
int main(int c,char**v){int k=c>1?atoi(v[1]):1;Object*w,*app,*g;ULONG s1,s2;LONG m0;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",19);
 SAY("case %ld\n",(LONG)k);
 g=k==4?MUI_NewObject("Graph.mcc",TAG_DONE):MUI_NewObject("Graph.mcc",MUIA_Graph_InfoText,(ULONG)"Load\nsecond line",MUIA_Graph_ValueCeiling,100,MUIA_Graph_ValueStep,20,MUIA_Graph_PeriodCeiling,6000,MUIA_Graph_PeriodStep,1000,MUIA_Graph_Aggregate,k==2,MUIA_Graph_PeriodInterval,200,TAG_DONE);
 SAY("graph %s\n",g?"yes":"NO");if(!g){SAY("up\nok\n");Close(f);return 0;}
 if(k!=4){s1=DoMethod(g,MUIM_Graph_GetSourceHandle,0);DoMethod(g,MUIM_Graph_SetSourceAttrib,s1,MUIV_Graph_Source_PenSrc,(ULONG)red);if(k!=3)DoMethod(g,MUIM_Graph_SetSourceAttrib,s1,MUIV_Graph_Source_FillPenSrc,(ULONG)pink);DoMethod(g,MUIM_Graph_SetSourceAttrib,s1,MUIV_Graph_Source_ReadHook,(ULONG)&hs);
  if(k!=3){s2=DoMethod(g,MUIM_Graph_GetSourceHandle,1);DoMethod(g,MUIM_Graph_SetSourceAttrib,s2,MUIV_Graph_Source_PenSrc,(ULONG)blue);DoMethod(g,MUIM_Graph_SetSourceAttrib,s2,MUIV_Graph_Source_ReadHook,(ULONG)&hu);SAY("handle stays %ld\n",(LONG)(s1==DoMethod(g,MUIM_Graph_GetSourceHandle,0)));}}
 w=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"Graph",MUIA_Window_Width,300,MUIA_Window_Height,150,MUIA_Window_RootObject,(ULONG)MUI_NewObject(MUIC_Group,MUIA_Group_Child,(ULONG)g,TAG_DONE),TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"GRAPHT",MUIA_Application_Window,(ULONG)w,TAG_DONE);
 all("new",g);set(w,MUIA_Window_Open,TRUE);wait(app,20);m0=AvailMem(0);all("open",g);wait(app,150);all("later",g);
 if(k==3){DoMethod(g,MUIM_Graph_Reset);all("reset",g);big=1;set(g,MUIA_Graph_PeriodInterval,40);set(g,MUIA_Graph_PeriodCeiling,40000);wait(app,120);all("fast",g);set(g,MUIA_Graph_EntryCount,20);wait(app,20);all("20",g);set(g,MUIA_Graph_PeriodInterval,0);reads=0;wait(app,20);all("stopped",g);set(g,MUIA_Graph_PeriodInterval,100);wait(app,60);all("again",g);}
 SAY("memory %ld\n",(LONG)(AvailMem(0)-m0));
 SAY("up\n");wait(app,60);set(w,MUIA_Window_Open,FALSE);wait(app,20);set(w,MUIA_Window_Open,TRUE);wait(app,20);MUI_DisposeObject(app);SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
