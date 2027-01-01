/* Is the render info still there after the superclass's MUIM_Cleanup, and
 * gone once the window has closed (a class that releases pens late). MUI 3.8 first. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[200];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static LONG n,after,fail;
static ULONG __saveds disp(struct IClass*c __asm("a0"),Object*o __asm("a2"),Msg m __asm("a1")){
 if(m->MethodID==MUIM_Cleanup){ULONG r=DoSuperMethodA(c,o,m);n++;if(muiRenderInfo(o))after++;return r;}
 if(m->MethodID==MUIM_Setup&&fail){DoSuperMethodA(c,o,m);{struct{ULONG id;}x={MUIM_Cleanup};DoSuperMethodA(c,o,(Msg)&x);}return 0;}
 return DoSuperMethodA(c,o,m);}
int main(void){Object*app,*win,*o,*g;struct MUI_CustomClass*mc;int k;ULONG s=0;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",19);
 mc=MUI_CreateCustomClass(0,MUIC_Text,0,4,(APTR)disp);
 o=NewObject(mc->mcc_Class,0,MUIA_Text_Contents,(ULONG)"pens",TAG_DONE);
 g=MUI_NewObject(MUIC_Group,MUIA_Group_Child,(ULONG)o,TAG_DONE);
 win=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"cleanup",MUIA_Window_RootObject,(ULONG)g,TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"CLN",MUIA_Application_Window,(ULONG)win,TAG_DONE);
 set(win,MUIA_Window_Open,TRUE);for(k=0;k<4;k++)DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);
 SAY("open: info %s\n",muiRenderInfo(o)?"yes":"no");set(win,MUIA_Window_Open,FALSE);
 SAY("cleanups %ld, info after the superclass %ld, closed: info %s\n",n,after,muiRenderInfo(o)?"yes":"no");
 fail=1;set(win,MUIA_Window_Open,TRUE);SAY("setup fails: cleanups %ld, info %s\n",n,muiRenderInfo(o)?"yes":"no");
 SAY("up\n");MUI_DisposeObject(app);MUI_DeleteCustomClass(mc);SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
