/* pop13: Urltext, Popplaceholder and Pophotkey (1.3b2). Without an argument it checks
 * attributes and methods and prints a line for each; then the window stays for the
 * mouse, each notification a line in RAM:p.log, until Ctrl-C or the close gadget.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o pop13 tests/lean/pop13.c
 */
#define NO_INLINE_STDARG
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <intuition/classusr.h>
#include "../../workbench/classes/zune/urltext/Urltext_mcc.h"
#include "../../workbench/classes/zune/popplaceholder/Popplaceholder_mcc.h"
#include "../../workbench/classes/zune/pophotkey/Pophotkey_mcc.h"
#define MO(name, ...) \
    ({ ULONG tags[] = {__VA_ARGS__}; MUI_NewObjectA(name, (struct TagItem *)tags); })
#define T(a) (ULONG)(a)
struct Library *MUIMasterBase;
ULONG __stack = 32768;
static void out(const char *f, ...)
{
    va_list a; FILE *h = fopen("RAM:p.log", "a");
    va_start(a, f); vprintf(f, a); va_end(a);
    if (!h) return;
    va_start(a, f); vfprintf(h, f, a); va_end(a); fclose(h);
}
static ULONG xg(Object *o, ULONG a) { ULONG v = 0x12345678; get(o, a, &v); return v; }
static const char *str(ULONG v) { return v ? (const char *)v : "(null)"; }
static ULONG told(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1"))
{
    if (p[1]) out("  %s: [%s]\n", (char *)p[0], str(p[2])); else out("  %s: %ld\n", (char *)p[0], p[2]);
    return 0;
}
static struct Hook hook = { {0}, (HOOKFUNC)told };
static void tell(Object *o, ULONG attr, const char *name, ULONG is_str)
{ DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 5, MUIM_CallHook, T(&hook), T(name), is_str, MUIV_TriggerValue); }
static const char *const table[] = {"%s|normal", "%g|highlight", "%x|3-dimensional", "Tag|Description", "WWW|World Wide Web", NULL};
static const char *const single[] = {"something 1", "something 2", NULL};

int main(void)
{
    Object *app, *win, *u, *u2, *p, *pa, *p1, *k, *so, *lo; char tmp[20]; char *e; ULONG sigs = 0;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    DeleteFile("RAM:p.log");
    u = MO(MUIC_Urltext, MUIA_Urltext_Url, T("http://example.com/a"), MUIA_Urltext_Text, T("A link"), MUIA_Urltext_DoOpenURL, FALSE, TAG_DONE);
    u2 = MO(MUIC_Urltext, MUIA_Urltext_Url, T("http://example.com/b"), MUIA_Urltext_SetMax, FALSE, MUIA_Urltext_NoMenu, TRUE, TAG_DONE);
    strcpy(tmp, "Something");
    p = MO(MUIC_Popph, MUIA_Popph_Array, T(table), MUIA_Popph_Contents, T(tmp), MUIA_Popph_StringKey, 's', MUIA_Popph_PopbuttonKey, 'p',
        MUIA_Popph_Title, T("\033bCol1|\033iCol2"), TAG_DONE);
    pa = MO(MUIC_Popph, MUIA_Popph_Array, T(table), MUIA_Popph_PopAsl, TRUE, MUIA_Popph_Contents, T("RAM:"), ASLFR_DrawersOnly, TRUE, TAG_DONE);
    p1 = MO(MUIC_Popph, MUIA_Popph_Array, T(single), MUIA_Popph_SingleColumn, TRUE, MUIA_Popph_ReplaceMode, TRUE, MUIA_Popph_AutoClose, FALSE,
        MUIA_Popph_InsertMode, MUIV_Popph_InsertMode_Append, MUIA_Popph_StringMaxLen, 20, TAG_DONE);
    k = MO(MUIC_Pophotkey, MUIA_String_Contents, T("ctrl alt h"), TAG_DONE);
    out("objects %d %d %d %d %d %d\n", !!u, !!u2, !!p, !!pa, !!p1, !!k);
    if (!u || !u2 || !p || !pa || !p1 || !k) return 20;
    out("url [%s] text [%s] visited %ld\n", str(xg(u, MUIA_Urltext_Url)), str(xg(u, MUIA_Urltext_Text)), xg(u, MUIA_Urltext_Visited));
    out("url2 text [%s] active %ld\n", str(xg(u2, MUIA_Urltext_Text)), xg(u2, MUIA_Urltext_Active));
    set(u2, MUIA_Urltext_Url, "http://example.com/c"); out("url2 new url: text [%s]\n", str(xg(u2, MUIA_Urltext_Text)));
    set(u2, MUIA_Urltext_Text, "own"); set(u2, MUIA_Urltext_Url, "http://example.com/d");
    out("url2 own text: [%s] [%s]\n", str(xg(u2, MUIA_Urltext_Text)), str(xg(u2, MUIA_Urltext_Url)));
    set(u2, MUIA_Urltext_Text, 0); out("url2 text NULL: [%s]\n", str(xg(u2, MUIA_Urltext_Text)));
    out("copy %ld\n", DoMethod(u, MUIM_Urltext_Copy, 1));
    out("popph [%s] type %ld maxlen %ld %ld %ld sep %lc single %ld autoclose %ld cycle %ld\n", str(xg(p, MUIA_Popph_Contents)), xg(p, MUIA_Popph_StringType),
        xg(p, MUIA_Popph_StringMaxLen), xg(pa, MUIA_Popph_StringMaxLen), xg(p1, MUIA_Popph_StringMaxLen), xg(p, MUIA_Popph_Separator), xg(p1, MUIA_Popph_SingleColumn),
        xg(p1, MUIA_Popph_AutoClose), xg(p, MUIA_Popph_PopCycleChain));
    so = (Object *)xg(p, MUIA_Popph_StringObject); lo = (Object *)xg(p, MUIA_Popph_ListObject);
    out("string object [%s], list entries %ld, asl active %ld\n", str(xg(so, MUIA_String_Contents)), xg(lo, MUIA_List_Entries), xg(pa, MUIA_Popph_AslActive));
    tell(p, MUIA_Popph_Contents, "popph contents", 1); tell(p1, MUIA_Popph_Contents, "single contents", 1); tell(pa, MUIA_Popph_Contents, "asl contents", 1);
    tell(k, MUIA_String_Contents, "hotkey", 1); tell(u, MUIA_Urltext_Url, "hover", 1); tell(u, MUIA_Urltext_Visited, "visited", 0);
    out("set from outside, one line each:\n"); set(p, MUIA_Popph_Contents, "abc"); set(k, MUIA_String_Contents, "alt f5");
    set(so, MUIA_String_Contents, "typed");
    set(p, MUIA_Popph_CopyEntries, TRUE); strcpy(tmp, "tmp|x"); DoMethod(p, MUIM_List_InsertSingle, T(tmp), MUIV_List_Insert_Bottom); strcpy(tmp, "GONE");
    e = NULL; DoMethod(p, MUIM_List_GetEntry, 5, T(&e)); out("copied entry [%s] of %ld\n", str(T(e)), xg(lo, MUIA_List_Entries));
    out("hotkey [%s]\n", str(xg(k, MUIA_String_Contents)));
    app = MO(MUIC_Application, MUIA_Application_Title, T("pop13"), MUIA_Application_Base, T("POP13"), MUIA_Application_Window,
        T(win = MO(MUIC_Window, MUIA_Window_Title, T("pop13"), MUIA_Window_ID, 0, MUIA_Window_LeftEdge, 20, MUIA_Window_TopEdge, 20, MUIA_Window_Width, 300,
            MUIA_Window_RootObject, T(MO(MUIC_Group, MUIA_Group_Child, T(u), MUIA_Group_Child, T(u2), MUIA_Group_Child, T(p), MUIA_Group_Child, T(pa),
                MUIA_Group_Child, T(p1), MUIA_Group_Child, T(k), TAG_DONE)), TAG_DONE)), TAG_DONE);
    if (!app) return 20;
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, T(app), 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    set(win, MUIA_Window_Open, TRUE); out("open %ld\n", xg(win, MUIA_Window_Open));
    { Object *o[] = {u, u2, p, pa, p1, k}; int i; struct Window *w = (struct Window *)xg(win, MUIA_Window_Window);
      for (i = 0; w && i < 6; i++) out("at %ld,%ld %ldx%ld\n", xg(o[i], MUIA_LeftEdge) + w->LeftEdge, xg(o[i], MUIA_TopEdge) + w->TopEdge, xg(o[i], MUIA_Width), xg(o[i], MUIA_Height)); }
    while (DoMethod(app, MUIM_Application_NewInput, T(&sigs)) != MUIV_Application_ReturnID_Quit)
        if (sigs && ((sigs = Wait(sigs | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    MUI_DisposeObject(app); out("disposed\n"); CloseLibrary(MUIMasterBase); return 0;
}
