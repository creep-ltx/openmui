/* several entries inserted at once: their order, by position and list; what a removed active row tells */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[200]; static LONG hv[20],n,rr;
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static LONG hf(void){register LONG*m __asm("a1");if(n<20)hv[n++]=m[0];return 0;}
static struct Hook hk={{0,0},(HOOKFUNC)hf,0,0};
static STRPTR base[]={"1","2","3","4",NULL},abc[]={"a","b","c",NULL};
static Object*app,*win,*o,*lv;
static void show(const char*w){LONG i,e=0,a=0,ins=0;APTR x;get(o,MUIA_List_Entries,&e);get(o,MUIA_List_Active,&a);get(o,MUIA_List_InsertPosition,&ins);SAY("%s:",w);for(i=0;i<e;i++){DoMethod(o,MUIM_List_GetEntry,i,(ULONG)&x);SAY(" %s",(char*)x);}SAY(" | act %ld ins %ld",a,ins);for(i=0;i<n;i++)SAY(" n%ld",hv[i]);n=0;SAY("\n");}
static void reset(LONG act){DoMethod(o,MUIM_List_Clear);DoMethod(o,MUIM_List_Insert,(ULONG)base,4,MUIV_List_Insert_Bottom);set(o,MUIA_List_Active,act);n=0;}
int main(int c,char**v){int k;char w[60];ULONG s=0;LONG p;f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",11);
 for(k=0;k<2;k++){
 o=MUI_NewObject(MUIC_List,TAG_DONE);lv=MUI_NewObject(MUIC_Listview,MUIA_Listview_List,(ULONG)o,TAG_DONE);
 win=MUI_NewObject(MUIC_Window,MUIA_Window_RootObject,(ULONG)lv,TAG_DONE);app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"INS",MUIA_Application_Window,(ULONG)win,TAG_DONE);
 if(k)set(win,MUIA_Window_Open,TRUE);SAY("-- %s\n",k?"open":"closed");DoMethod(o,MUIM_Notify,MUIA_List_Active,MUIV_EveryTime,(ULONG)o,3,MUIM_CallHook,(ULONG)&hk,MUIV_TriggerValue);
 {static const LONG ps[]={0,1,4,9,-1,-2,-3};int i;for(i=0;i<7;i++){reset(1);rr=DoMethod(o,MUIM_List_Insert,(ULONG)abc,3,ps[i]);sprintf(w,"3 at %ld (ret %ld)",ps[i],rr);show(w);reset(1);rr=DoMethod(o,MUIM_List_Insert,(ULONG)abc,-1,ps[i]);sprintf(w,"-1 at %ld (ret %ld)",ps[i],rr);show(w);}}
 DoMethod(o,MUIM_List_Clear);DoMethod(o,MUIM_List_Insert,(ULONG)abc,3,0);show("empty, 3 at 0");
 reset(1);DoMethod(o,MUIM_List_InsertSingle,(ULONG)"x",0);show("single at 0");
 reset(1);DoMethod(o,MUIM_List_InsertSingle,(ULONG)"x",3);show("single at 3");
 reset(1);DoMethod(o,MUIM_List_Remove,1);show("remove active 1");reset(3);DoMethod(o,MUIM_List_Remove,3);show("remove active last");
 reset(2);DoMethod(o,MUIM_List_Remove,0);show("remove before active");reset(1);DoMethod(o,MUIM_List_Remove,3);show("remove after active");
 reset(1);DoMethod(o,MUIM_List_Remove,MUIV_List_Remove_Active);show("remove Active");reset(1);DoMethod(o,MUIM_List_Clear);show("clear");
 reset(1);DoMethod(o,MUIM_List_Exchange,1,3);show("exchange 1 3");reset(1);DoMethod(o,MUIM_List_Move,1,3);show("move 1 3");reset(1);DoMethod(o,MUIM_List_Move,3,0);show("move 3 0");
 reset(1);DoMethod(o,MUIM_List_Sort);show("sort");reset(1);set(o,MUIA_List_Quiet,TRUE);DoMethod(o,MUIM_List_Remove,1);set(o,MUIA_List_Quiet,FALSE);show("quiet remove");
 set(win,MUIA_Window_Open,FALSE);MUI_DisposeObject(app);} SAY("ok\n");Close(f);return 0;}
