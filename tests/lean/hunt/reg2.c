/* MUI 5's tab row: places of the tabs, children counted, plain groups' ActivePage */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#ifndef MUIM_Group_GetChild
#define MUIM_Group_GetChild 0x8042556c
#define MUIV_Group_GetChild_Last -1
#endif
#ifndef MUIC_Title
#define MUIC_Title "Title.mui"
#endif
struct Library *MUIMasterBase; static BPTR f; static char t[300];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static Object *tx(const char*s){return MUI_NewObject(MUIC_Text,MUIA_Text_Contents,(ULONG)s,TAG_DONE);}
static Object *tb[4],*ti,*pg[3],*app,*win[4],*g;
static ULONG closable;
static Object *title(void){return ti=MUI_NewObject(MUIC_Title,closable?MUIA_Title_Closable:TAG_IGNORE,TRUE,MUIA_Group_Child,(ULONG)(tb[0]=tx("A")),MUIA_Group_Child,(ULONG)(tb[1]=tx("Medium one")),MUIA_Group_Child,(ULONG)(tb[2]=tx("A really long title")),TAG_DONE);}
static Object *pages(const char*cl){return MUI_NewObject(cl,cl[0]=='G'?MUIA_Group_PageMode:TAG_IGNORE,TRUE,MUIA_Group_Child,(ULONG)title(),MUIA_Group_Child,(ULONG)(pg[0]=tx("page 1")),MUIA_Group_Child,(ULONG)(pg[1]=tx("page 2")),MUIA_Group_Child,(ULONG)(pg[2]=tx("page 3")),TAG_DONE);}
static void drain(void){int k;ULONG s=0;for(k=0;k<4;k++)DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);}
static void place(const char*n,Object*o,Object*r){SAY("  %s x %ld y %ld w %ld h %ld\n",n,(LONG)(_left(o)-_left(r)),(LONG)(_top(o)-_top(r)),(LONG)_width(o),(LONG)_height(o));}
static LONG count(Object*o,ULONG a){struct List*l=0;Object*c;APTR s;LONG n=0;if(!GetAttr(a,o,(ULONG*)&l)||!l)return -1;s=l->lh_Head;while((c=NextObject(&s)))n++;return n;}
int main(void){int i;ULONG x; f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",21);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"REG",TAG_DONE);
 for(i=0;i<4;i++){closable=i==3;g=pages(i&1?MUIC_Register:MUIC_Group);SAY("%ld %s made %s\n",(LONG)i,i&1?"Register":"Group",g?"yes":"NO");win[i]=0;if(!g)continue;
  win[i]=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"w",MUIA_Window_LeftEdge,i<2?10:i==2?10:230,MUIA_Window_TopEdge,20+(i<2?i*60:140),i<2?MUIA_Window_Width:TAG_IGNORE,500,MUIA_Window_RootObject,(ULONG)g,TAG_DONE);
  DoMethod(app,OM_ADDMEMBER,(ULONG)win[i]);set(win[i],MUIA_Window_Open,TRUE);drain();
  SAY(" size %ldx%ld min %ldx%ld title min %ld\n",(LONG)_width(g),(LONG)_height(g),(LONG)_minwidth(g),(LONG)_minheight(g),(LONG)_minwidth(ti));
  place("title",ti,g);place("tab1",tb[0],g);place("tab2",tb[1],g);place("tab3",tb[2],g);place("page",pg[0],g);
  x=99;GetAttr(MUIA_Group_ChildCount,g,&x);SAY(" ChildCount %ld ChildList %ld",x,count(g,MUIA_Group_ChildList));
  x=DoMethod(g,MUIM_Group_GetChild,0);SAY(" GetChild0 %s",x==(ULONG)pg[0]?"page1":x==(ULONG)ti?"title":x?"?":"0");
  x=DoMethod(g,MUIM_Group_GetChild,1);SAY(" 1 %s",x==(ULONG)pg[0]?"page1":x==(ULONG)pg[1]?"page2":x?"?":"0");
  x=DoMethod(g,MUIM_Group_GetChild,MUIV_Group_GetChild_Last);SAY(" last %s\n",x==(ULONG)pg[2]?"page3":x?"?":"0");
  set(ti,MUIA_Group_ActivePage,2);drain();x=99;GetAttr(MUIA_Group_ActivePage,g,&x);SAY(" set on title: group %ld",x);x=99;GetAttr(MUIA_Group_ActivePage,ti,&x);SAY(" title %ld",x);
  set(g,MUIA_Group_ActivePage,1);drain();x=99;GetAttr(MUIA_Group_ActivePage,ti,&x);SAY("; set on group: title %ld\n",x);
 }
 SAY("up\n");for(i=0;i<12;i++){ULONG s=0;DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);Delay(25);}
 for(i=0;i<4;i++)if(win[i])set(win[i],MUIA_Window_Open,FALSE);
 MUI_DisposeObject(app);SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
