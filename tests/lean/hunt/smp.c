/* Screenmodepanel: what it reads and looks like. arg: version*10+case. 1 bare, 2 all Do tags and a mode, 3 limits, 4 MUI_AslRequest (cancelled by a timer: needs a key), 5 setting */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <graphics/modeid.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[400];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static struct{const char*n;ULONG a;}at[]={{"ID",ASLSM_InitialDisplayID},{"W",ASLSM_InitialDisplayWidth},{"H",ASLSM_InitialDisplayHeight},{"D",ASLSM_InitialDisplayDepth},{"Os",ASLSM_InitialOverscanType},{"AS",ASLSM_InitialAutoScroll},{"DoW",ASLSM_DoWidth},{"DoH",ASLSM_DoHeight},{"DoD",ASLSM_DoDepth},{"DoO",ASLSM_DoOverscanType},{"DoA",ASLSM_DoAutoScroll},{"PF",ASLSM_PropertyFlags},{"PM",ASLSM_PropertyMask},{"minW",ASLSM_MinWidth},{"maxW",ASLSM_MaxWidth},{"minH",ASLSM_MinHeight},{"maxH",ASLSM_MaxHeight},{"minD",ASLSM_MinDepth},{"maxD",ASLSM_MaxDepth},{"filt",ASLSM_FilterFunc},{"list",ASLSM_CustomSMList},{"ud",ASLSM_UserData}};
static void all(const char*w,Object*o){int i;SAY("%s:",w);for(i=0;i<22;i++){ULONG v=0xdead;LONG r=GetAttr(at[i].a,o,&v);if(r)SAY(" %s=%lx",at[i].n,v);else SAY(" %s-",at[i].n);}SAY("\n");}
static void kids(Object*o,int d){struct List*l=0;struct Node*n;struct IClass*c=OCLASS(o);SAY("%*s",0,"");{int i;for(i=0;i<d;i++)SAY("  ");}
 SAY("%s %ld,%ld %ldx%ld show %ld",c->cl_ID?(char*)c->cl_ID:"?",(LONG)_left(o),(LONG)_top(o),(LONG)_width(o),(LONG)_height(o),(LONG)({ULONG v=9;get(o,MUIA_ShowMe,&v);v;}));{char*s=0;if(GetAttr(MUIA_Text_Contents,o,(ULONG*)&s)&&s)SAY(" \"%.60s\"",s);}{ULONG v=0;if(GetAttr(MUIA_List_Entries,o,&v)&&v)SAY(" entries %ld",v);}SAY("\n");
 if(d<6&&GetAttr(MUIA_Group_ChildList,o,(ULONG*)&l)&&l){struct Node*n=l->lh_Head;Object*k;while((k=NextObject(&n)))kids(k,d+1);}}
int main(int c,char**v){int i,a=c>1?atoi(v[1]):211,k=a%10;ULONG s;Object*w,*app,*p;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",a/10);SAY("case %ld\n",k);
 if(k==4){struct ScreenModeRequester*r;app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"SMPR",TAG_DONE);r=MUI_AllocAslRequestTags(ASL_ScreenModeRequest,ASLSM_TitleText,(ULONG)"Pick",ASLSM_DoWidth,TRUE,ASLSM_DoDepth,TRUE,ASLSM_InitialDisplayID,HIRES_KEY,TAG_DONE);
  SAY("req %s\nup\n",r?"yes":"NO");i=MUI_AslRequestTags(r,TAG_DONE);SAY("answer %ld id %lx w %ld h %ld d %ld\nok\n",i,r->sm_DisplayID,r->sm_DisplayWidth,r->sm_DisplayHeight,r->sm_DisplayDepth);MUI_FreeAslRequest(r);MUI_DisposeObject(app);Close(f);return 0;}
 p=k==2||k==5?MUI_NewObject("Screenmodepanel.mui",ASLSM_DoWidth,TRUE,ASLSM_DoHeight,TRUE,ASLSM_DoDepth,TRUE,ASLSM_DoOverscanType,TRUE,ASLSM_DoAutoScroll,TRUE,ASLSM_InitialDisplayID,HIRES_KEY,ASLSM_InitialDisplayWidth,700,ASLSM_InitialDisplayHeight,300,ASLSM_InitialDisplayDepth,3,ASLSM_InitialOverscanType,OSCAN_STANDARD,ASLSM_InitialAutoScroll,TRUE,TAG_DONE)
  :k==3?MUI_NewObject("Screenmodepanel.mui",ASLSM_DoWidth,TRUE,ASLSM_DoDepth,TRUE,ASLSM_MinWidth,640,ASLSM_MinDepth,4,ASLSM_PropertyFlags,0,ASLSM_PropertyMask,DIPF_IS_LACE,TAG_DONE):MUI_NewObject("Screenmodepanel.mui",TAG_DONE);
 SAY("panel %s\n",p?"yes":"NO");if(!p){SAY("up\nok\n");Close(f);return 0;}
 all("new",p);
 w=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"Screenmodepanel",MUIA_Window_RootObject,(ULONG)MUI_NewObject(MUIC_Group,MUIA_Group_Child,(ULONG)p,TAG_DONE),TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"SMP",MUIA_Application_Window,(ULONG)w,TAG_DONE);
 set(w,MUIA_Window_Open,TRUE);for(i=0;i<20;i++){DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);Delay(5);}all("open",p);kids(p,0);
 if(k==5){SetAttrs(p,ASLSM_InitialDisplayID,LORES_KEY,TAG_DONE);all("set id",p);SetAttrs(p,ASLSM_InitialDisplayWidth,400,ASLSM_InitialDisplayDepth,2,TAG_DONE);all("set w d",p);SetAttrs(p,ASLSM_InitialDisplayDepth,99,ASLSM_InitialDisplayWidth,20,TAG_DONE);all("set far",p);SetAttrs(p,ASLSM_InitialAutoScroll,0,ASLSM_InitialOverscanType,OSCAN_TEXT,TAG_DONE);all("set as os",p);SetAttrs(p,ASLSM_InitialDisplayID,0x12345678,TAG_DONE);all("set bad id",p);}
 SAY("up\n");Delay(150);MUI_DisposeObject(app);SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
