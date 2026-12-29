/* List_First set at run time in a long list; the public screen list (version 21) */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#define SEL 0x8042fe58
struct Library *MUIMasterBase; static BPTR f; static char t[600];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static Object *app,*win,*l,*win2,*l2; static LONG hv[8],hn;
static LONG __saveds hf(struct Hook*h __asm("a0"),Object*o __asm("a2"),LONG*p __asm("a1")){if(hn<8)hv[hn]=*p;hn++;return 0;}
static struct Hook hk={{0,0},(HOOKFUNC)hf,0,0};
static void drain(void){int k;ULONG s=0;for(k=0;k<4;k++)DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);}
static LONG g(Object*o,ULONG a){ULONG v=0xdead;return GetAttr(a,o,&v)?(LONG)v:-9999;}
static void st(const char*n,ULONG a,LONG v){int i;hn=0;set(l,a,v);drain();SAY(" %s %ld -> first %ld top %ld n%ld",n,v,g(l,MUIA_List_First),g(l,0x80429df3),hn);for(i=0;i<hn&&i<4;i++)SAY(",%ld",hv[i]);SAY("\n");}
int main(int c,char**v){int i,ver=c>1?atoi(v[1]):21;ULONG x;static char s[100][12],*p[101]; f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",ver);
 for(i=0;i<100;i++){sprintf(s[i],"entry %ld",(LONG)i);p[i]=s[i];}
 l=MUI_NewObject(MUIC_List,MUIA_Frame,MUIV_Frame_InputList,MUIA_List_SourceArray,(ULONG)p,TAG_DONE);
 win=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"w",MUIA_Window_LeftEdge,10,MUIA_Window_TopEdge,20,MUIA_Window_Width,250,MUIA_Window_Height,120,MUIA_Window_RootObject,(ULONG)MUI_NewObject(MUIC_Listview,MUIA_Listview_List,(ULONG)l,TAG_DONE),TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"LF",MUIA_Application_Window,(ULONG)win,TAG_DONE);
 set(win,MUIA_Window_Open,TRUE);drain();
 SAY("visible %ld entries %ld total %ld vis %ld lineheight %ld\n",g(l,MUIA_List_Visible),g(l,MUIA_List_Entries),g(l,0x8042a8f5),g(l,0x8042982d+0),g(l,0x8042bcb8));
 DoMethod(l,MUIM_Notify,MUIA_List_First,MUIV_EveryTime,(ULONG)MUIV_Notify_Self,3,MUIM_CallHook,(ULONG)&hk,MUIV_TriggerValue);
 st("first",MUIA_List_First,10);st("first",MUIA_List_First,10);st("first",MUIA_List_First,12);st("first",MUIA_List_First,97);st("first",MUIA_List_First,1000);st("first",MUIA_List_First,-1);st("first",MUIA_List_First,50);st("first",MUIA_List_First,0);
 st("top",0x80429df3,30);st("top",0x80429df3,24);st("top",0x80429df3,5000);st("top",0x80429df3,0);
 if(ver>20){static const ULONG a[]={MUIA_List_Entries,MUIA_List_Active,MUIA_List_InsertPosition,MUIA_List_DragType,MUIA_List_AutoVisible,MUIA_List_MinLineHeight,MUIA_List_AdjustWidth,MUIA_List_AdjustHeight,0};
  l2=MUI_NewObject("Pubscreenlist.mui",TAG_DONE);SAY("pubscreenlist %s\n",l2?"yes":"NO");
  if(l2){win2=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"p",MUIA_Window_LeftEdge,300,MUIA_Window_TopEdge,20,MUIA_Window_Width,250,MUIA_Window_Height,120,MUIA_Window_RootObject,(ULONG)MUI_NewObject(MUIC_Listview,MUIA_Listview_List,(ULONG)l2,TAG_DONE),TAG_DONE);
   for(i=0;a[i];i++)SAY(" %08lx=%ld",a[i],g(l2,a[i]));x=0;GetAttr(MUIA_List_Format,l2,&x);SAY(" format %s",x?(char*)x:"NULL");x=0xdead;i=GetAttr(SEL,l2,&x);SAY(" sel %ld/%s\n",(LONG)i,!x?"NULL":x==0xdead?"?":(char*)x);
   DoMethod(app,OM_ADDMEMBER,(ULONG)win2);set(win2,MUIA_Window_Open,TRUE);drain();
   for(i=0;a[i];i++)SAY(" %08lx=%ld",a[i],g(l2,a[i]));x=0;GetAttr(MUIA_List_Format,l2,&x);SAY(" format %s",x?(char*)x:"NULL");x=0xdead;i=GetAttr(SEL,l2,&x);SAY(" sel %ld/%s\n",(LONG)i,!x?"NULL":x==0xdead?"?":(char*)x);
   for(i=0;i<4;i++){char*e=0;DoMethod(l2,MUIM_List_GetEntry,i,(ULONG)&e);if(!e)break;SAY(" entry %ld bytes",(LONG)i);{int k;for(k=0;k<24;k++)SAY(" %02lx",(ULONG)(UBYTE)e[k]);}SAY(" \"%.20s\"\n",e);}
   set(l2,MUIA_List_Active,0);drain();x=0xdead;i=GetAttr(SEL,l2,&x);SAY(" active 0: sel %ld/%s\n",(LONG)i,!x?"NULL":x==0xdead?"?":(char*)x);
   i=DoMethod(l2,MUIM_NoNotifySet,SEL,(ULONG)"Workbench");set(l2,MUIA_List_Active,-1);set(l2,SEL,(ULONG)"Workbench");SAY(" set sel: active %ld\n",g(l2,MUIA_List_Active));set(l2,MUIA_List_Active,0);drain();
  }}
 SAY("up\n");for(i=0;i<12;i++){ULONG s=0;DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);Delay(25);}
 set(win,MUIA_Window_Open,FALSE);MUI_DisposeObject(app);SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
