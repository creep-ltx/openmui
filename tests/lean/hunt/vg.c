/* a Virtgroup's offset set before its window opens; hooks reading the new offset; two groups and two lists tied together */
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
static Object *seen; static ULONG seena; static LONG n; static LONG got;
static LONG __saveds hf(void){ULONG v=77;get(seen,seena,&v);got=v;n++;return 0;}
static struct Hook hk={{0,0},(HOOKFUNC)hf,0,0};
static STRPTR few[]={"one","two","three","four","five",NULL};
static Object *vg(void){return MUI_NewObject(MUIC_Virtgroup,MUIA_Group_Child,(ULONG)MUI_NewObject(MUIC_Rectangle,MUIA_FixWidth,600,MUIA_FixHeight,400,TAG_DONE),TAG_DONE);}
static Object *lv(void){return MUI_NewObject(MUIC_Listview,MUIA_Listview_List,(ULONG)MUI_NewObject(MUIC_List,MUIA_List_SourceArray,(ULONG)few,TAG_DONE),TAG_DONE);}
static void tie(Object*a,Object*b,ULONG at){DoMethod(a,MUIM_Notify,at,MUIV_EveryTime,(ULONG)b,3,MUIM_Set,at,MUIV_TriggerValue);DoMethod(b,MUIM_Notify,at,MUIV_EveryTime,(ULONG)a,3,MUIM_Set,at,MUIV_TriggerValue);}
int main(void){Object*app,*win,*a,*b,*l,*m;ULONG v,s=0;int i; f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",11);
 a=vg();b=vg();l=lv();m=lv(); set(a,MUIA_Virtgroup_Top,50); v=99;get(a,MUIA_Virtgroup_Top,&v);SAY("before open %ld ",v);
 win=MUI_NewObject(MUIC_Window,MUIA_Window_LeftEdge,0,MUIA_Window_TopEdge,20,MUIA_Window_Width,300,MUIA_Window_Height,200,MUIA_Window_RootObject,(ULONG)MUI_NewObject(MUIC_Group,MUIA_Group_Child,a,MUIA_Group_Child,b,MUIA_Group_Child,l,MUIA_Group_Child,m,TAG_DONE),TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"VG",MUIA_Application_Window,(ULONG)win,TAG_DONE);
 set(win,MUIA_Window_Open,TRUE);for(i=0;i<5;i++){DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);} get(a,MUIA_Virtgroup_Top,&v);SAY("after open %ld\n",v);
 DoMethod(a,MUIM_Notify,MUIA_Virtgroup_Top,MUIV_EveryTime,(ULONG)a,2,MUIM_CallHook,(ULONG)&hk);seen=a;seena=MUIA_Virtgroup_Top;set(a,MUIA_Virtgroup_Top,30);SAY("hook saw %ld (%ld calls)\n",got,n);
 DoMethod(l,MUIM_Notify,MUIA_List_Active,MUIV_EveryTime,(ULONG)l,2,MUIM_CallHook,(ULONG)&hk);seen=l;seena=MUIA_List_Active;n=0;set(l,MUIA_List_Active,2);SAY("list hook saw %ld (%ld calls)\n",got,n);
 SAY("tie groups ");tie(a,b,MUIA_Virtgroup_Top);seen=a;seena=MUIA_Virtgroup_Top;n=0;set(b,MUIA_Virtgroup_Top,60);get(a,MUIA_Virtgroup_Top,&v);SAY("a %ld calls %ld\n",v,n);
 SAY("tie lists ");tie(l,m,MUIA_List_Active);n=0;set(m,MUIA_List_Active,3);get(l,MUIA_List_Active,&v);SAY("l %ld calls %ld\n",v,n);
 SAY("tie disabled ");tie(l,m,MUIA_Disabled);set(m,MUIA_Disabled,TRUE);get(l,MUIA_Disabled,&v);SAY("l %ld\n",v);
 set(win,MUIA_Window_Open,FALSE);MUI_DisposeObject(app);SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
