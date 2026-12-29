/* an Application with MUIA_Application_Base given as NULL, empty, absent or with odd characters */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[300];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
int main(int c,char**v){static const char*b[]={0,"","A B","NORMAL","x"};int i,ver=c>1?atoi(v[1]):21;ULONG x;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",ver);
 for(i=0;i<6;i++){Object*w,*a;struct MsgPort*p;
  w=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"w",MUIA_Window_RootObject,(ULONG)MUI_NewObject(MUIC_Text,MUIA_Text_Contents,(ULONG)"hello",TAG_DONE),TAG_DONE);
  a=MUI_NewObject(MUIC_Application,i==5?TAG_IGNORE:MUIA_Application_Base,(ULONG)(i<5?b[i]:0),MUIA_Application_Title,(ULONG)"MyTitle",MUIA_Application_Window,(ULONG)w,TAG_DONE);
  SAY("%s: %s",i==5?"absent":!b[i]?"NULL":b[i],a?"made":"NO");
  if(a){x=0xdead;GetAttr(MUIA_Application_Base,a,&x);SAY(" base \"%s\"",x==0xdead?"?":x?(char*)x:"NULL");
   x=0;GetAttr(0x8042dbce,a,&x);p=(struct MsgPort*)x;SAY(" port \"%s\"",p&&p->mp_Node.ln_Name?p->mp_Node.ln_Name:"-");
   set(w,MUIA_Window_Open,TRUE);x=0;get(w,MUIA_Window_Open,&x);SAY(" window %ld",x);set(w,MUIA_Window_Open,FALSE);MUI_DisposeObject(a);}
  SAY("\n");}
 SAY("up\nok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
