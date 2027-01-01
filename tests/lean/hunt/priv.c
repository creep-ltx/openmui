/* The private functions programs by MUI's authors call: memory (-132/-138,
 * -144/-150), does a box meet a rectangle (-246), is a setting allowed (-270),
 * images (-204/-210). MUI 3.8 first, then ours. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[200];
#define SAY(...) (sprintf(t,__VA_ARGS__),Write(f,t,strlen(t)))
typedef ULONG (*FN)(ULONG __asm("d0"),APTR __asm("a0"),APTR __asm("a1"),APTR __asm("a6"));
static ULONG lvo(LONG o,ULONG d0,APTR a0,APTR a1){return ((FN)((char*)MUIMasterBase+o))(d0,a0,a1,MUIMasterBase);}
static void mem(LONG a,LONG fr){UBYTE*m=(UBYTE*)lvo(a,300,0,0);int i,z=1;if(!m){SAY("%ld none\n",a);return;}for(i=0;i<300;i++)if(m[i])z=0;
 memset(m,0xa5,300);lvo(fr,0,0,m);SAY("%ld %s\n",a,z?"cleared":"dirty");}
int main(void){Object*app,*win,*o;LONG r[4];APTR im;int k;ULONG s=0;
 f=Open("SYS:b.log",MODE_NEWFILE);MUIMasterBase=OpenLibrary("muimaster.library",19);
 mem(-132,-138);mem(-144,-150);SAY("-270 %ld\n",lvo(-270,0x80420000,0,0)&0xffff);
 o=MUI_NewObject(MUIC_Text,MUIA_Text_Contents,(ULONG)"box",TAG_DONE);
 win=MUI_NewObject(MUIC_Window,MUIA_Window_Title,(ULONG)"priv",MUIA_Window_RootObject,(ULONG)o,TAG_DONE);
 app=MUI_NewObject(MUIC_Application,MUIA_Application_Base,(ULONG)"PRIV",MUIA_Application_Window,(ULONG)win,TAG_DONE);
 set(win,MUIA_Window_Open,TRUE);for(k=0;k<4;k++)DoMethod(app,MUIM_Application_NewInput,(ULONG)&s);
 r[0]=_left(o);r[1]=_top(o);r[2]=_right(o);r[3]=_bottom(o);SAY("-246 own box %ld",lvo(-246,0,o,r)&0xffff?1L:0L);
 r[0]=_right(o);r[1]=_bottom(o);r[2]=r[0]+9;r[3]=r[1]+9;SAY(", corner %ld",lvo(-246,0,o,r)&0xffff?1L:0L);
 r[0]++;SAY(", beside %ld\n",lvo(-246,0,o,r)&0xffff?1L:0L);
 im=(APTR)lvo(-204,0,muiRenderInfo(o),"6:19");SAY("-204 %s\n",im?"image":"none");if(im)lvo(-210,0,0,im);
 SAY("up\n");set(win,MUIA_Window_Open,FALSE);MUI_DisposeObject(app);SAY("ok\n");Close(f);CloseLibrary(MUIMasterBase);return 0;}
