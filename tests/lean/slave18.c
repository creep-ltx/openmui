/* slave18: Slave.mui: methods on the slave's process and back, a custom signal, a timer handler added by the slave,
 * what is still queued given to MUIM_Slave_Error (needs muimaster.library 20; the same on MUI 5 and OpenMUI).
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o slave18 tests/lean/slave18.c
 * SYS:T16/slave.log */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#define C_Slave "Slave.mui"
#define M_Cleanup 0x80425e72
#define M_Dispatch 0x8042361f
#define M_Error 0x8042e544
#define M_Setup 0x80429faa
#define M_Signals 0x8042d21a
#define A_Class 0x80420f8c
#define A_Object 0x804202ab
#define X_Work 0xfade0001
#define X_Back 0xfade0002
#define X_Tick 0xfade0003
#define X_Slow 0xfade0004
static FILE *lf;
#define P(...) (fprintf(lf, __VA_ARGS__), fflush(lf))
static Object *app, *win, *me, *slave; static struct Task *mt; static volatile LONG setups, cleanups, works, workbad, backs, backbad, sum, sigs, ticks, errors, tasks; static BYTE sb = -1; static struct MUI_InputHandlerNode ih;
static ULONG __attribute__((noinline)) disp(struct IClass *cl __asm("a0"), Object *o __asm("a2"), Msg m __asm("a1"))
{
    ULONG *p = (ULONG *)m; struct Task *t = FindTask(0);
    switch (m->MethodID)
    {
    case M_Setup: setups++; if (t == mt) tasks++; ih.ihn_Object = o; ih.ihn_Method = X_Tick; ih.ihn_Flags = MUIIHNF_TIMER; ih.ihn_Millis = 100; DoMethod(app, MUIM_Application_AddInputHandler, &ih); sb = AllocSignal(-1); return 1L << sb;
    case M_Cleanup: cleanups++; if (t == mt) tasks++; DoMethod(app, MUIM_Application_RemInputHandler, &ih); FreeSignal(sb); return 0;
    case M_Signals: if (p[1] & (1L << sb)) sigs++; if (t == mt) tasks++; return 0;
    case M_Error: errors++; if (((ULONG *)p[1])[0] != X_Work && ((ULONG *)p[1])[0] != X_Back) workbad++; return 0;
    case X_Work: works++; if (t == mt || p[2] != p[1] * 3) workbad++; DoMethod(slave, M_Dispatch, 0, 2, X_Back, p[1]); return 0;
    case X_Slow: Delay(p[1]); return 0;
    case X_Back: backs++; if (t != mt) backbad++; sum += p[1]; return 0;
    case X_Tick: ticks++; if (t != mt) tasks++; return 0;
    }
    return DoSuperMethodA(cl, o, m);
}
static void pump(int n) { ULONG z = 0; while (n--) { DoMethod(app, MUIM_Application_NewInput, &z); if (z) SetSignal(0, z); Delay(1); } }
static LONG now(void) { struct DateStamp d; DateStamp(&d); return d.ds_Minute * 3000 + d.ds_Tick; }
int main(void)
{
    struct MUI_CustomClass *mcc; LONG i, t, ok = 0, mem, round;
    lf = fopen("SYS:T16/slave.log", "w"); if (!lf) return 20; mt = FindTask(0);
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 20))) { P("no 20\n"); return 20; }
    if (!(mcc = MUI_CreateCustomClass(0, MUIC_Text, 0, 4, (APTR)disp))) return 20;
    app = ApplicationObject, MUIA_Application_Base, "SLAVE18", MUIA_Application_Title, "slave18", SubWindow, win = WindowObject, MUIA_Window_Title, "slave18", MUIA_Window_ID, 0, WindowContents, VGroup, Child, me = NewObject(mcc->mcc_Class, 0, MUIA_Text_Contents, "slave", TAG_DONE), End, End, End;
    if (!app) { P("no app\n"); return 20; }
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(3);
    for (round = 0; round < 3; round++)
    {
        mem = AvailMem(0); setups = cleanups = works = workbad = backs = backbad = sum = sigs = ticks = errors = tasks = ok = 0;
        slave = MUI_NewObject(C_Slave, A_Class, mcc->mcc_Class, A_Object, me, MUIA_Process_Name, "slave18 process", TAG_DONE);
        if (!slave) { P("no slave %ld\n", MUI_Error()); break; }
        for (i = 1; i <= 50; i++) ok += !!DoMethod(slave, M_Dispatch, 0, 3, X_Work, i, i * 3);
        for (i = 51; i <= 60; i++) ok += !!DoMethod(slave, X_Work, i, i * 3);
        Forbid(); { struct Task *k = FindTask("slave18 process"); P("process %s\n", k ? "there" : "missing"); } Permit();
        pump(60); DoMethod(slave, MUIM_Process_Signal, 1L << sb); pump(5);
        P("round %ld: sent %ld, setup %ld, on slave %ld (bad %ld), back %ld (bad %ld) sum %ld of 1830, signals %ld, ticks %s, wrong process %ld\n", round, ok, setups, works, workbad, backs, backbad, sum, sigs, ticks > 5 ? "yes" : "NO", tasks);
        DoMethod(slave, X_Slow, 10); for (i = 1; i <= 5; i++) DoMethod(slave, X_Work, i, i * 3); Delay(2);
        t = now(); MUI_DisposeObject(slave); t = now() - t; i = ticks; pump(15);
        P("  gone in %s, cleanup %ld, errors %ld of 5, ticks after %ld, back %ld, memory %ld\n", t < 25 ? "under half a second" : "MORE than half a second", cleanups, errors, ticks - i, backs, mem - (LONG)AvailMem(0));
    }
    MUI_DisposeObject(app); MUI_DeleteCustomClass(mcc); P("ready\n"); CloseLibrary(MUIMasterBase); return 0;
}
