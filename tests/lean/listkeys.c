/* listkeys: who gets the cursor keys and Return when a window's default or active object is a
 * Listview or its List. Black-box: MUI 3.8, MUI 5, OpenMUI.
 *   listkeys MODE: dv dl (MUIA_Window_DefaultObject = the Listview, the List), av al
 *   (MUIA_Window_ActiveObject), n (none), with a second letter c after it: MUIA_CycleChain on
 *   that object. Output RAM:k.log: a line per change of the list; Ctrl-C ends it.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -I<build>/include -o listkeys tests/lean/listkeys.c -lamiga
 */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 32768;
static ULONG told(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1"))
{ FILE *f = fopen("RAM:k.log", "a"); if (f) { fprintf(f, "%s %ld; ", (char *)p[0], p[1]); fclose(f); } return 0; }
static struct Hook hook = { {0}, (HOOKFUNC)told };
int main(int argc, char **argv)
{
    static const char *lines[] = { "one", "two", "three", "four", "five", NULL };
    const char *m = argc > 1 ? argv[1] : "n"; Object *app, *win, *lv, *li, *t, *str, *a = NULL; ULONG sigs = 0; FILE *f;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 11))) return 20;
    app = ApplicationObject, MUIA_Application_Title, "listkeys", MUIA_Application_Base, "LISTKEYS",
        SubWindow, win = WindowObject, MUIA_Window_Title, "listkeys", MUIA_Window_LeftEdge, 40, MUIA_Window_TopEdge, 30,
            WindowContents, VGroup, Child, str = StringObject, StringFrame, End,
                Child, lv = ListviewObject, MUIA_Listview_List, li = ListObject, InputListFrame, MUIA_List_SourceArray, lines, MUIA_List_Active, 0, End, End, End, End, End;
    if (!app) return 20;
    t = m[0] && m[1] == 'v' ? lv : m[1] == 'l' ? li : NULL;
    if (t && strchr(m, 'c')) set(t, MUIA_CycleChain, 1);
    DoMethod(li, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, &hook, "active", MUIV_TriggerValue);
    DoMethod(lv, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE, MUIV_Notify_Self, 4, MUIM_CallHook, &hook, "double", MUIV_TriggerValue);
    if (*m == 'd') set(win, MUIA_Window_DefaultObject, t);
    set(win, MUIA_Window_Open, TRUE);
    if (*m == 'a') set(win, MUIA_Window_ActiveObject, t);
    get(win, MUIA_Window_ActiveObject, &a);
    if ((f = fopen("RAM:k.log", "w"))) { fprintf(f, "%s: active object %s; ", m, a == lv ? "listview" : a == li ? "list" : a == str ? "string" : a ? "other" : "none"); fclose(f); }
    while (DoMethod(app, MUIM_Application_NewInput, (ULONG)&sigs) != MUIV_Application_ReturnID_Quit)
        if (sigs && ((sigs = Wait(sigs | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
