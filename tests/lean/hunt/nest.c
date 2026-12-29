/* two MUI_Requests of one program open at once: a click in the outer (first) one must not answer the inner.
 * The outer's second button is pressed by a pushed method while the inner waits; then the inner's. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[100]; static Object *app,*win; static LONG inner=-9,state;
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static Object *button(const char*title,LONG k){struct List*l;Object*st,*o,*r=0;APTR root;struct List*c;Object*s2,*g;LONG i=0;STRPTR n; get(app,MUIA_Application_WindowList,&l);st=(Object*)l->lh_Head;
 while((o=NextObject(&st))){n=0;get(o,MUIA_Window_Title,&n);if(n&&!strcmp(n,title)){get(o,MUIA_Window_RootObject,&root);get((Object*)root,MUIA_Group_ChildList,&c);s2=(Object*)c->lh_Head;NextObject(&s2);g=NextObject(&s2);get(g,MUIA_Group_ChildList,&c);s2=(Object*)c->lh_Head;while((o=NextObject(&s2))){ULONG cc=0;get(o,MUIA_CycleChain,&cc);if(cc&&i++==k)r=o;}break;}}
 return r;}
static void hit(const char*w,LONG k){Object*b=button(w,k);SAY("press %s %ld: %s\n",w,k,b?"found":"no");if(b){DoMethod(app,MUIM_Application_PushMethod,(ULONG)b,3,MUIM_Set,MUIA_Pressed,TRUE);DoMethod(app,MUIM_Application_PushMethod,(ULONG)b,3,MUIM_Set,MUIA_Pressed,FALSE);}}
static LONG __saveds step(void){ state++; if(state==1){hit("outer",1);return 0;} if(state==2){SAY("inner still open: %s\n",inner==-9?"yes":"no");hit("inner",0);} return 0;}
static struct Hook st={{0,0},(HOOKFUNC)step,0,0};
static LONG __saveds in(void){static LONG once;if(once++)return 0;DoMethod(app,MUIM_Application_PushMethod,(ULONG)app,2,MUIM_CallHook,(ULONG)&st);DoMethod(app,MUIM_Application_PushMethod,(ULONG)app,2,MUIM_CallHook,(ULONG)&st);inner=MUI_Request(app,win,0,"inner","A|B|C","inner?",NULL);SAY("inner %ld\n",inner);return 0;}
static struct Hook ih={{0,0},(HOOKFUNC)in,0,0};
int main(void){LONG r;f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",11);
 win=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"main",MUIA_Window_RootObject,(ULONG)MUI_NewObject(MUIC_Rectangle,MUIA_FixWidth,80,MUIA_FixHeight,30,TAG_DONE),TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"NEST",MUIA_Application_Window,(ULONG)win,TAG_DONE);set(win,MUIA_Window_Open,TRUE);
 DoMethod(app,MUIM_Application_PushMethod,(ULONG)app,2,MUIM_CallHook,(ULONG)&ih);r=MUI_Request(app,win,0,"outer","X|Y|Z","outer?",NULL);SAY("outer %ld\nok\n",r);
 set(win,MUIA_Window_Open,FALSE);MUI_DisposeObject(app);Close(f);CloseLibrary(MUIMasterBase);return 0;}
