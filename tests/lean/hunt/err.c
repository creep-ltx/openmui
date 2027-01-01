/* MUI_Error: the cause of a failure (MUI 3.8 and 5 always answer 0) */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
struct Library *MUIMasterBase; static BPTR f; static char t[400];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static Object *app(void){return MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"ERRP",MUIA_Application_SingleTask,TRUE,TAG_DONE);}
int main(int c,char**v){Object*o,*a,*b;struct MUI_CustomClass*m;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",c>1?atoi(v[1]):21);
 SAY("start %ld\n",MUI_Error());o=MUI_NewObject("Nosuch.mcc",TAG_DONE);SAY("missing class %ld",MUI_Error());SAY(", again %ld\n",MUI_Error());
 m=MUI_CreateCustomClass(0,"Nosuch.mcc",0,4,(APTR)main);SAY("custom class %ld\n",MUI_Error());
 o=MUI_NewObject(MUIC_Text,TAG_DONE);SAY("text %ld\n",MUI_Error());MUI_DisposeObject(o);
 a=app();SAY("first %s %ld\n",a?"made":"no",MUI_Error());b=app();SAY("second %s %ld\n",b?"made":"no",MUI_Error());if(a)MUI_DisposeObject(a);
 o=MUI_NewObject(MUIC_Group,MUIA_Group_Child,(ULONG)MUI_NewObject("Nosuch.mcc",TAG_DONE),TAG_DONE);SAY("group with it %s %ld\n",o?"made":"no",MUI_Error());
 SAY("up\nok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
