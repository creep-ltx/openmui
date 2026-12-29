/* empty names: base (port, settings file), titles, window id 0, class names; NULL and "" */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[400];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static const char*q(ULONG x){return x?(const char*)x:"(NULL)";}
static ULONG __saveds disp(struct IClass*cl __asm("a0"),Object*o __asm("a2"),Msg m __asm("a1")){return DoSuperMethodA(cl,o,m);}
static void ports(void){struct Node*n;char b[5][40];int k=0,i;Forbid();for(n=SysBase->PortList.lh_Head;n->ln_Succ&&k<5;n=n->ln_Succ)if(((struct MsgPort*)n)->mp_SigTask==FindTask(0)){strncpy(b[k],n->ln_Name?n->ln_Name:"(NULL)",39);b[k++][39]=0;}Permit();SAY(" ports");for(i=0;i<k;i++)SAY(" [%s]",b[i]);}
static void dir(const char*d){BPTR l=Lock(d,ACCESS_READ);struct FileInfoBlock*fib=AllocDosObject(DOS_FIB,0);if(l){if(Examine(l,fib))while(ExNext(l,fib))SAY(" [%s/%s %ld]",d,fib->fib_FileName,fib->fib_Size);UnLock(l);}FreeDosObject(DOS_FIB,fib);}
static void wtitle(Object*w){struct Window*i=0;get(w,MUIA_Window_Window,&i);SAY(" intuition title %s",!i?"no window":!i->Title?"(NULL)":(char*)i->Title);}
int main(int c,char**v){int i,k,ver=c>1?atoi(v[1]):21;ULONG x,s;static const char*nm[]={0,"","RAWCON"};struct MUI_CustomClass*mc;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",ver);
 for(i=0;i<3;i++){Object*w,*a,*str;
  str=MUI_NewObject(MUIC_String,MUIA_String_Contents,(ULONG)"kept",MUIA_ObjectID,77,TAG_DONE);
  w=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"w",MUIA_Window_ID,0x41424344,MUIA_Window_RootObject,(ULONG)str,TAG_DONE);
  a=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)nm[i],MUIA_Application_Window,(ULONG)w,TAG_DONE);
  SAY("base %s: %s",q((ULONG)nm[i]),a?"made":"NO");if(a){x=0;get(a,MUIA_Application_Base,&x);SAY(" reads [%s]",q(x));ports();set(w,MUIA_Window_Open,TRUE);for(k=0;k<3;k++)DoMethod(a,MUIM_Application_NewInput,(ULONG)&s);
   DoMethod(a,MUIM_Application_Save,(ULONG)MUIV_Application_Save_ENV);set(str,MUIA_String_Contents,(ULONG)"changed");DoMethod(a,MUIM_Application_Load,(ULONG)MUIV_Application_Load_ENV);x=0;get(str,MUIA_String_Contents,&x);SAY(" load gives [%s]",q(x));
   set(w,MUIA_Window_Open,FALSE);MUI_DisposeObject(a);}SAY("\n");}
 SAY("files");dir("ENV:MUI");dir("ENV:OpenMUI");SAY("\n");
 for(i=0;i<3;i++){Object*w,*a;w=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)nm[i],MUIA_Window_ID,i==2?0x41424344:0,MUIA_Window_RootObject,(ULONG)MUI_NewObject(MUIC_Text,MUIA_Text_Contents,(ULONG)"x",TAG_DONE),TAG_DONE);
  a=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"NAMES",MUIA_Application_Title,(ULONG)nm[i],MUIA_Application_Window,(ULONG)w,TAG_DONE);
  SAY("titles %s: %s",q((ULONG)nm[i]),a?"made":"NO");if(a){x=0xdead;get(a,MUIA_Application_Title,&x);SAY(" app title [%s]",q(x));x=0xdead;get(w,MUIA_Window_Title,&x);SAY(" window title [%s]",q(x));set(w,MUIA_Window_Open,TRUE);wtitle(w);
   set(w,MUIA_Window_Title,(ULONG)"set");wtitle(w);set(w,MUIA_Window_Title,(ULONG)nm[i]);wtitle(w);ports();set(w,MUIA_Window_Open,FALSE);MUI_DisposeObject(a);}SAY("\n");}
 SAY("class \"\": object ");{Object*o=MUI_NewObject("",TAG_DONE);SAY("%s",o?"MADE":"NULL");}SAY(" getclass %s",MUI_GetClass("")?"MADE":"NULL");
 mc=MUI_CreateCustomClass(0,"",0,4,disp);SAY(" custom %s err %ld\n",mc?"MADE":"NULL",MUI_Error());if(mc)MUI_DeleteCustomClass(mc);
 SAY("class NULL: custom, all super arguments 0 ");mc=MUI_CreateCustomClass(0,0,0,4,disp);SAY("%s err %ld\n",mc?"MADE":"NULL",MUI_Error());if(mc)MUI_DeleteCustomClass(mc);
 SAY("getclass NULL ");SAY("%s\n",MUI_GetClass(0)?"MADE":"NULL");
 SAY("newobject NULL ");{Object*o=MUI_NewObject(0,TAG_DONE);SAY("%s\n",o?"MADE":"NULL");}
 SAY("up\nok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
