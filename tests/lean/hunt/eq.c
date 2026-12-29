/* several entries inserted at once: their order, by position and list; what a removed active row tells */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[200]; static LONG hv[20],n,rr;
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
static LONG hf(void){register LONG*m __asm("a1");if(n<20)hv[n++]=m[0];return 0;}
static struct Hook hk={{0,0},(HOOKFUNC)hf,0,0};

static LONG cmpf(void){register char*a __asm("a1");register char*b __asm("a2");return (LONG)b[0]-(LONG)a[0];}
static struct Hook ck={{0,0},(HOOKFUNC)cmpf,0,0};
static char nm[40][6];static STRPTR arr[41];
static void show(Object*o,const char*w){LONG i,e=0,a=0,ins=0;APTR x;get(o,MUIA_List_Entries,&e);get(o,MUIA_List_Active,&a);get(o,MUIA_List_InsertPosition,&ins);SAY("%s:",w);for(i=0;i<e;i++){DoMethod(o,MUIM_List_GetEntry,i,(ULONG)&x);SAY(" %s",(char*)x);}SAY(" | act %ld ins %ld\n",a,ins);}
int main(void){int k,i;ULONG r=7;char w[30];Object*o;f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",11);
 for(k=0;k<6;k++){r=k*17+7;for(i=0;i<20;i++){r=(r*1103+12345)&0xffff;sprintf(nm[i],"%s%ld",k==5?"a":(r>>5)%3==0?"a":(r>>5)%3==1?"b":"c",(LONG)i);arr[i]=nm[i];}arr[20]=0;
 o=MUI_NewObject(MUIC_List,MUIA_List_CompareHook,(ULONG)&ck,TAG_DONE);
 for(i=0;i<20;i++){DoMethod(o,MUIM_List_InsertSingle,(ULONG)arr[i],MUIV_List_Insert_Sorted);if(k==0){sprintf(w,"s%ld",(LONG)i);show(o,w);}}show(o,"singles");
 DoMethod(o,MUIM_List_Clear);DoMethod(o,MUIM_List_Insert,(ULONG)arr,20,MUIV_List_Insert_Sorted);show(o,"array");
 DoMethod(o,MUIM_List_Clear);DoMethod(o,MUIM_List_Insert,(ULONG)arr,20,MUIV_List_Insert_Bottom);DoMethod(o,MUIM_List_Sort);show(o,"sort");
 MUI_DisposeObject(o);}
 SAY("ok\n");Close(f);return 0;}
