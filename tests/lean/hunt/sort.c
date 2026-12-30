/* (MUI 3.8 and 5: as many as the list has, or nothing happens)
   MUIM_Group_Sort / MUIM_Family_Sort with not all children, and with a child of another group.
   arg: version*10 + case. 1 part of its own, 2 own + other group's (PhotoFolio), 3 the same object twice, 4 none, 5 Family,
   6 as many as it has but one a stranger, 7 all and a stranger, 8 all, 9 all and one twice, 0 all, in a group with a Title */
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
static Object*ob[8];static const char*nm="xyzLAG";static int su[8],cu[8],dr[8],di[8];
static int id(Object*o){int i;for(i=0;i<6;i++)if(ob[i]==o)return i;return 7;}
static char nam(Object*o){int i=id(o);return !o?'0':i<6?nm[i]:'?';}
static ULONG __saveds disp(struct IClass*cl __asm("a0"),Object*o __asm("a2"),Msg m __asm("a1")){int i=id(o);
 switch(m->MethodID){case MUIM_Setup:su[i]++;break;case MUIM_Cleanup:cu[i]++;break;case MUIM_Draw:dr[i]++;break;case OM_DISPOSE:di[i]++;break;}
 return DoSuperMethodA(cl,o,m);}
static void list(const char*w,Object*g,ULONG at){struct List*l=0;struct Node*n;int k=0;ULONG c=99;get(g,at,&l);SAY("  %s:",w);if(!l){SAY(" nolist\n");return;}
 for(n=l->lh_Head;n->ln_Succ&&k<9;n=n->ln_Succ,k++)SAY(" %lc",nam(BASEOBJECT(n)));SAY(" | back");
 for(k=0,n=l->lh_TailPred;n->ln_Pred&&k<9;n=n->ln_Pred,k++)SAY(" %lc",nam(BASEOBJECT(n)));
 if(at==MUIA_Group_ChildList){get(g,MUIA_Group_ChildCount,&c);SAY(" | count %ld",c);}SAY("\n");}
static void par(void){int i;SAY("  parents:");for(i=0;i<5;i++){Object*p=0;if(ob[i]){get(ob[i],MUIA_Parent,&p);SAY(" %lc>%lc",nm[i],nam(p));}}SAY("\n");}
static void cnt(const char*w){int i;SAY("  %s setup/cleanup/draw/dispose:",w);for(i=0;i<4;i++)SAY(" %lc %ld/%ld/%ld/%ld",nm[i],su[i],cu[i],dr[i],di[i]);SAY("\n");}
int main(int c,char**v){int i,a=c>1?atoi(v[1]):211,k=a%10;ULONG r,s;struct MUI_CustomClass*mc;Object*w,*app;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",a/10);SAY("case %ld\n",k);
 if(k==5){Object*F=MUI_NewObject(MUIC_Family,TAG_DONE),*F2=MUI_NewObject(MUIC_Family,TAG_DONE);
  for(i=0;i<4;i++){ob[i]=MUI_NewObject(MUIC_Menuitem,MUIA_Menuitem_Title,(ULONG)"m",TAG_DONE);DoMethod(i<3?F:F2,OM_ADDMEMBER,(ULONG)ob[i]);}
  ob[4]=F;ob[5]=F2;list("F",F,MUIA_Family_List);r=DoMethod(F,MUIM_Family_Sort,(ULONG)ob[2],(ULONG)ob[0],0);SAY(" sort z x = %ld\n",r);list("F",F,MUIA_Family_List);par();
  r=DoMethod(F,MUIM_Family_Sort,(ULONG)ob[0],(ULONG)ob[3],0);SAY(" sort x L = %ld\n",r);list("F",F,MUIA_Family_List);list("F2",F2,MUIA_Family_List);par();
  r=DoMethod(F,MUIM_Family_Sort,(ULONG)ob[2],(ULONG)ob[0],(ULONG)ob[1],0);SAY(" sort z x y = %ld\n",r);list("F",F,MUIA_Family_List);
  r=DoMethod(F,MUIM_Family_Sort,(ULONG)ob[1],(ULONG)ob[3],(ULONG)ob[0],0);SAY(" sort y L x = %ld\n",r);list("F",F,MUIA_Family_List);list("F2",F2,MUIA_Family_List);par();
  SAY("up\nok\n");Close(f);return 0;}
 mc=MUI_CreateCustomClass(0,MUIC_Text,0,4,disp);
 for(i=0;i<4;i++)ob[i]=NewObject(mc->mcc_Class,0,MUIA_Frame,MUIV_Frame_Text,MUIA_Text_Contents,(ULONG)(i==0?"x xxxx":i==1?"y yyyy":i==2?"z zzzz":"L LLLL"),TAG_DONE);
 ob[4]=MUI_NewObject(MUIC_Group,MUIA_Frame,MUIV_Frame_Group,MUIA_FrameTitle,(ULONG)"A",k?TAG_IGNORE:MUIA_Group_Child,k?0:(ULONG)MUI_NewObject("Title.mui",MUIA_Group_Child,(ULONG)MUI_NewObject(MUIC_Text,MUIA_Text_Contents,(ULONG)"t",TAG_DONE),TAG_DONE),TAG_DONE);
 ob[5]=MUI_NewObject(MUIC_Group,MUIA_Frame,MUIV_Frame_Group,MUIA_Group_Child,(ULONG)ob[4],MUIA_Group_Child,(ULONG)ob[3],TAG_DONE);
 for(i=0;i<3;i++)DoMethod(ob[4],OM_ADDMEMBER,(ULONG)ob[i]);
 w=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"sort",MUIA_Window_RootObject,(ULONG)ob[5],TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"SORT",MUIA_Application_Window,(ULONG)w,TAG_DONE);
 list("A",ob[4],MUIA_Group_ChildList);list("G",ob[5],MUIA_Group_ChildList);
 switch(k){case 1:r=DoMethod(ob[4],MUIM_Group_Sort,(ULONG)ob[2],(ULONG)ob[0],0);break;
  case 2:r=DoMethod(ob[4],MUIM_Group_Sort,(ULONG)ob[1],(ULONG)ob[3],0);break;
  case 3:r=DoMethod(ob[4],MUIM_Group_Sort,(ULONG)ob[1],(ULONG)ob[1],(ULONG)ob[0],0);break;
  case 6:r=DoMethod(ob[4],MUIM_Group_Sort,(ULONG)ob[1],(ULONG)ob[3],(ULONG)ob[0],0);break;
  case 7:r=DoMethod(ob[4],MUIM_Group_Sort,(ULONG)ob[2],(ULONG)ob[1],(ULONG)ob[0],(ULONG)ob[3],0);break;
  case 0:case 8:r=DoMethod(ob[4],MUIM_Group_Sort,(ULONG)ob[2],(ULONG)ob[0],(ULONG)ob[1],0);break;
  case 9:r=DoMethod(ob[4],MUIM_Group_Sort,(ULONG)ob[2],(ULONG)ob[1],(ULONG)ob[0],(ULONG)ob[1],0);break;
  default:r=DoMethod(ob[4],MUIM_Group_Sort,0);}
 SAY(" sorted = %ld\n",r);list("A",ob[4],MUIA_Group_ChildList);list("G",ob[5],MUIA_Group_ChildList);par();
 SAY(" opening\n");set(w,MUIA_Window_Open,TRUE);for(i=0;i<4;i++)DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);cnt("open");
 SAY("up\n");Delay(150);
 set(w,MUIA_Window_Open,FALSE);cnt("shut");SAY(" disposing\n");MUI_DisposeObject(app);cnt("gone");
 SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
