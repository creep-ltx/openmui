/* wbreset: Workbench's screen reset under MUI programs (screennotify.library).
 *   wbreset app [off] [busy]  a program with two windows; off:
 *                             MUIA_Application_UseScreenNotify FALSE
 *   wbreset [ticks]           CloseWorkBench(), the windows that are left,
 *                             Delay(ticks), OpenWorkBench()
 * CloseWorkBench() answers 1 only when no window is left on the screen.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o wbreset tests/lean/wbreset.c
 */
#define NO_INLINE_STDARG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <intuition/screens.h>

#define MO(name, ...) \
    ({ ULONG tags[] = {__VA_ARGS__}; MUI_NewObjectA(name, (struct TagItem *)tags); })
#define T(a) (ULONG)(a)
#define A_ScreenNotify 0x80420861

struct Library *MUIMasterBase;
ULONG __stack = 32768;

static Object *window(const char *title, ULONG id)
{
    return MO(MUIC_Window, MUIA_Window_Title, T(title), MUIA_Window_ID, id,
        MUIA_Window_RootObject, T(MO(MUIC_Group,
            MUIA_Group_Child, T(MO(MUIC_Text, MUIA_Text_Contents, T(title),
                TAG_DONE)),
            MUIA_Group_Child, T(MO(MUIC_String, MUIA_Frame,
                MUIV_Frame_String, MUIA_String_Contents, T("text"),
                TAG_DONE)), TAG_DONE)), TAG_DONE);
}

static int app(BOOL off)
{
    Object *a, *w1, *w2, *w3;
    ULONG sigs = 0, set[] = { MUIA_Window_Open, TRUE, TAG_DONE };

    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19)))
        return 20;
    a = MO(MUIC_Application, MUIA_Application_Title, T("wbreset"),
        MUIA_Application_Base, T("WBRESET"),
        off ? A_ScreenNotify : TAG_IGNORE, FALSE,
        MUIA_Application_Window, T(w1 = window("WB one", 1)),
        MUIA_Application_Window, T(w2 = window("WB two", 2)),
        MUIA_Application_Window, T(w3 = window("WB closed", 3)), TAG_DONE);
    if (a)
    {
        SetAttrsA(w1, (struct TagItem *)set);
        SetAttrsA(w2, (struct TagItem *)set);
        while (DoMethod(a, MUIM_Application_NewInput, (ULONG)&sigs)
            != (ULONG)MUIV_Application_ReturnID_Quit)
            if (sigs && (Wait(sigs | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C))
                break;
        MUI_DisposeObject(a);
    }
    CloseLibrary(MUIMasterBase);
    return 0;
}

int main(int argc, char **argv)
{
    struct Screen *s;
    struct Window *w;
    LONG r;

    if (argc > 1 && !strcmp(argv[1], "app"))
        return app(argc > 2);
    r = CloseWorkBench();
    printf("close %ld\n", r);
    if (!r && (s = LockPubScreen("Workbench")))
    {
        for (w = s->FirstWindow; w; w = w->NextWindow)
            printf("  left: %s\n", w->Title ? (char *)w->Title : "-");
        UnlockPubScreen(NULL, s);
    }
    Delay(argc > 1 ? atoi(argv[1]) : 50);
    printf("open %s\n", OpenWorkBench() ? "1" : "0");
    return 0;
}
