/* Register without MUIA_Register_Titles, with and without a Title object: which are made, how big, what they answer */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#ifndef MUIC_Title
#define MUIC_Title "Title.mui"
#endif
struct Library *MUIMasterBase; static BPTR f; static char t[300];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static STRPTR none[]={NULL},two[]={"one","two",NULL};
static Object *tx(const char*s){return MUI_NewObject(MUIC_Text,MUIA_Text_Contents,(ULONG)s,TAG_DONE);}
static Object *ti(void){return MUI_NewObject(MUIC_Title,MUIA_Group_Child,(ULONG)tx("t1"),MUIA_Group_Child,(ULONG)tx("t2"),TAG_DONE);}
static Object *mk(int i){Object*a=tx("page 1"),*b=tx("page 2, wider");
#define P MUIA_Group_Child,(ULONG)a,MUIA_Group_Child,(ULONG)b,TAG_DONE
 switch(i){
 case 0:return MUI_NewObject(MUIC_Register,P);
 case 1:return MUI_NewObject(MUIC_Register,MUIA_Register_Titles,(ULONG)none,P);
 case 2:return MUI_NewObject(MUIC_Register,MUIA_Group_Child,(ULONG)ti(),P);
 case 3:return MUI_NewObject(MUIC_Register,MUIA_Register_Frame,FALSE,MUIA_Group_Child,(ULONG)ti(),P);
 case 4:return MUI_NewObject(MUIC_Register,MUIA_Register_Frame,TRUE,MUIA_Group_Child,(ULONG)ti(),P);
 case 5:return MUI_NewObject(MUIC_Group,MUIA_Group_PageMode,TRUE,MUIA_Group_Child,(ULONG)ti(),P);
 case 6:return MUI_NewObject(MUIC_Register,MUIA_Register_Titles,(ULONG)two,MUIA_Group_Child,(ULONG)ti(),P);
 case 7:return MUI_NewObject(MUIC_Register,MUIA_Register_Titles,(ULONG)two,P);}
 return 0;}
int main(int c,char**v){Object*app,*win[8],*o[8];ULONG s=0,x,y;int i,k,ver=c>1?atoi(v[1]):21; f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",ver);
 SAY("version %ld\n",(LONG)ver);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"REG",TAG_DONE);
 for(i=0;i<8;i++){win[i]=0;if(ver<20&&i>1&&i<7)continue;o[i]=mk(i);SAY("%ld made %s\n",(LONG)i,o[i]?"yes":"NO");if(!o[i])continue;
  win[i]=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"w",MUIA_Window_LeftEdge,10+(i%4)*155,MUIA_Window_TopEdge,20+(i/4)*100,MUIA_Window_RootObject,(ULONG)o[i],TAG_DONE);
  DoMethod(app,OM_ADDMEMBER,(ULONG)win[i]);set(win[i],MUIA_Window_Open,TRUE);for(k=0;k<4;k++)DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);
  SAY("  size %ldx%ld",(LONG)_width(o[i]),(LONG)_height(o[i]));
  x=0xdead;y=get(o[i],MUIA_Register_Titles,&x);SAY(" titles %s",!y?"-":x==0?"0":x==(ULONG)two?"two":x==(ULONG)none?"none":"other");
  x=0xdead;y=GetAttr(MUIA_Register_Frame,o[i],&x);SAY(" frame %ld/%ld",y,(LONG)x);
  x=0xdead;y=GetAttr(MUIA_Group_ChildCount,o[i],&x);SAY(" count %ld/%ld",y,(LONG)x);
  x=0xdead;y=GetAttr(MUIA_Frame,o[i],&x);SAY(" Frame %ld/%ld",y,(LONG)x);
  x=0xdead;y=GetAttr(MUIA_Group_PageMode,o[i],&x);SAY(" pagemode %ld/%ld",y,(LONG)x);
  set(o[i],MUIA_Group_ActivePage,1);x=77;get(o[i],MUIA_Group_ActivePage,&x);SAY(" active %ld a %ld b\n",(LONG)x,(LONG)0);
 }
 SAY("up\n");for(i=0;i<12;i++){DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);Delay(25);}
 for(i=0;i<8;i++)if(win[i])set(win[i],MUIA_Window_Open,FALSE);
 MUI_DisposeObject(app);SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
