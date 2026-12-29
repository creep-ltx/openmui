/* a list jumped, scrolled or given an active row before its window opens: where it opens; sorted single inserts and the active row */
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
static void st(const char*w){LONG a=0,fi=0,vi=0,i;get(o,MUIA_List_Active,&a);get(o,MUIA_List_First,&fi);get(o,MUIA_List_Visible,&vi);SAY("%s: act %ld first %ld vis %ld",w,a,fi,vi);for(i=0;i<n;i++)SAY(" n%ld",hv[i]);n=0;SAY("\n");}
static char nm[60][8];static STRPTR big[61];
int main(void){int k,i;char w[60];f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",11);
 for(i=0;i<60;i++){sprintf(nm[i],"r%ld",(LONG)i);big[i]=nm[i];}
 for(k=0;k<13;k++){
 o=MUI_NewObject(MUIC_List,InputListFrame,k==12?MUIA_List_Active:TAG_IGNORE,30,TAG_DONE);lv=MUI_NewObject(MUIC_Listview,MUIA_Listview_List,(ULONG)o,TAG_DONE);
 win=MUI_NewObject(MUIC_Window,MUIA_Window_Height,MUIV_Window_Height_Visible(40),MUIA_Window_RootObject,(ULONG)lv,TAG_DONE);app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"INS",MUIA_Application_Window,(ULONG)win,TAG_DONE);
 DoMethod(o,MUIM_List_Insert,(ULONG)big,k==10?3:60,MUIV_List_Insert_Bottom);n=0;
 DoMethod(o,MUIM_Notify,MUIA_List_Active,MUIV_EveryTime,(ULONG)o,3,MUIM_CallHook,(ULONG)&hk,MUIV_TriggerValue);
 switch(k){case 1:DoMethod(o,MUIM_List_Jump,30);break;case 2:DoMethod(o,MUIM_List_Jump,MUIV_List_Jump_Bottom);break;case 3:set(o,MUIA_List_Active,30);break;case 4:set(o,MUIA_List_First,30);break;
 case 5:set(o,MUIA_List_Active,MUIV_List_Active_Bottom);break;case 6:DoMethod(o,MUIM_List_Jump,1);break;case 7:set(o,MUIA_List_Active,30);DoMethod(o,MUIM_List_Jump,MUIV_List_Jump_Active);break;
 case 8:DoMethod(o,MUIM_List_Jump,30);DoMethod(o,MUIM_List_Jump,0);break;case 9:DoMethod(o,MUIM_List_Jump,59);DoMethod(o,MUIM_List_Jump,20);break;case 10:DoMethod(o,MUIM_List_Jump,2);break;case 11:set(o,MUIA_List_Active,30);DoMethod(o,MUIM_List_Jump,0);break;}
 sprintf(w,"%ld closed",(LONG)k);st(w);set(win,MUIA_Window_Open,TRUE);Delay(10);st("  open");DoMethod(o,MUIM_List_Jump,30);st("  jump 30");DoMethod(o,MUIM_List_Jump,MUIV_List_Jump_Bottom);st("  jump bottom");
 set(win,MUIA_Window_Open,FALSE);st("  closed");DoMethod(o,MUIM_List_Jump,10);st("  closed jump 10");set(win,MUIA_Window_Open,TRUE);st("  reopened");set(win,MUIA_Window_Open,FALSE);MUI_DisposeObject(app);}
 {static STRPTR base2[]={"b","d","f",NULL};static STRPTR one[]={"c","a","g","d"};int op;for(op=0;op<2;op++){o=MUI_NewObject(MUIC_List,TAG_DONE);lv=MUI_NewObject(MUIC_Listview,MUIA_Listview_List,(ULONG)o,TAG_DONE);win=MUI_NewObject(MUIC_Window,MUIA_Window_RootObject,(ULONG)lv,TAG_DONE);app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"INS",MUIA_Application_Window,(ULONG)win,TAG_DONE);if(op)set(win,MUIA_Window_Open,TRUE);
 DoMethod(o,MUIM_Notify,MUIA_List_Active,MUIV_EveryTime,(ULONG)o,3,MUIM_CallHook,(ULONG)&hk,MUIV_TriggerValue);
 for(i=0;i<4;i++){DoMethod(o,MUIM_List_Clear);DoMethod(o,MUIM_List_Insert,(ULONG)base2,3,MUIV_List_Insert_Bottom);set(o,MUIA_List_Active,1);n=0;DoMethod(o,MUIM_List_InsertSingle,(ULONG)one[i],MUIV_List_Insert_Sorted);sprintf(w,"sorted %s op %ld",one[i],(LONG)op);st(w);}
 DoMethod(o,MUIM_List_Clear);DoMethod(o,MUIM_List_Insert,(ULONG)base2,3,MUIV_List_Insert_Bottom);set(o,MUIA_List_Active,1);n=0;DoMethod(o,MUIM_List_Insert,(ULONG)one,3,MUIV_List_Insert_Sorted);st("sorted 3");
 set(win,MUIA_Window_Open,FALSE);MUI_DisposeObject(app);}}
 SAY("ok\n");Close(f);return 0;}
