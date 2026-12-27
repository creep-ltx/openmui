/* wheel13: scrolling groups for 1.3b1's wheel, middle button, bar and size
 * attributes. Writes a line to
 * RAM:w.log for every offset change and for the sizes at the
 * start; ends at Ctrl-C or the close gadget.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o wheel13 tests/lean/wheel13.c
 */
#define NO_INLINE_STDARG
#include <stdio.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <intuition/classusr.h>

#define MO(name, ...) \
    ({ ULONG tags[] = {__VA_ARGS__}; MUI_NewObjectA(name, (struct TagItem *)tags); })
#define T(a) (ULONG)(a)
#define A_VInput 0x80427f7e
#define A_NoHBar 0x8042cab1
#define A_NoVBar 0x804264c3
#define A_MinW   0x80424342
#define A_MinH   0x8042c04a

struct Library *MUIMasterBase;
ULONG __stack = 32768;
/* RAM:w.log, closed after every line so that it can be read meanwhile */
#include <stdarg.h>
static void out(const char *f, ...)
{
    va_list a; FILE *h = fopen("RAM:w.log", "a");
    if (!h) return;
    va_start(a, f); vfprintf(h, f, a); va_end(a); fclose(h);
}
static const char *const names[] = { "plain", "noinput", "nobars", "outer", "free" };

static ULONG moved(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1"))
{
    out("%s %s %ld\n", names[p[0]], p[1] ? "top" : "left", p[2]);
    return 0;
}
static struct Hook hook = { {0}, (HOOKFUNC)moved };

static Object *rows(int n, ULONG tag, ULONG val, Object *extra)
{
    static char text[80][60];
    static int used;
    Object *g = MO(MUIC_Virtgroup, MUIA_Frame, MUIV_Frame_Virtual, tag, val, TAG_DONE);
    int i;
    if (extra) DoMethod(g, OM_ADDMEMBER, extra);
    for (i = 0; i < n; i++, used++)
    {
        sprintf(text[used], "row %d of a scrolling group with a long line of text", i);
        DoMethod(g, OM_ADDMEMBER, MO(MUIC_Text, MUIA_Text_Contents, T(text[used]), TAG_DONE));
    }
    return g;
}
static Object *watch(Object *g, ULONG id)
{
    DoMethod(g, MUIM_Notify, MUIA_Virtgroup_Left, MUIV_EveryTime, g, 5, MUIM_CallHook, &hook, id, 0, MUIV_TriggerValue);
    DoMethod(g, MUIM_Notify, MUIA_Virtgroup_Top, MUIV_EveryTime, g, 5, MUIM_CallHook, &hook, id, 1, MUIV_TriggerValue);
    return g;
}
static ULONG g_(Object *o, ULONG a) { ULONG v = 0; get(o, a, &v); return v; }
static void box(const char *n, Object *o)
{
    out("%s at %ld,%ld size %ldx%ld\n", n, g_(o, MUIA_LeftEdge), g_(o, MUIA_TopEdge), g_(o, MUIA_Width), g_(o, MUIA_Height));
}

int main(void)
{
    static char *items[] = { "one","two","three","four","five","six","seven","eight","nine","ten","eleven","twelve", "13","14","15","16","17","18","19","20", NULL };
    Object *app, *win, *v[4], *sg[4], *list, *min;
    ULONG sigs = 0;
    int i;

    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    v[0] = rows(16, TAG_IGNORE, 0, NULL);
    v[1] = rows(16, A_VInput, FALSE, NULL);
    v[2] = rows(16, TAG_IGNORE, 0, NULL);
    list = MO(MUIC_Listview, MUIA_Listview_List, T(MO(MUIC_List, MUIA_Frame, MUIV_Frame_InputList,
        MUIA_List_SourceArray, T(items), MUIA_List_AdjustWidth, TRUE, TAG_DONE)), MUIA_FixHeight, 40, TAG_DONE);
    v[3] = rows(16, TAG_IGNORE, 0, list);
    for (i = 0; i < 4; i++)
        sg[i] = MO(MUIC_Scrollgroup, MUIA_Scrollgroup_Contents, T(watch(v[i], i)),
            i == 2 ? A_NoHBar : TAG_IGNORE, TRUE, i == 2 ? A_NoVBar : TAG_IGNORE, TRUE, TAG_DONE);
    min = MO(MUIC_Rectangle, MUIA_Frame, MUIV_Frame_Group, A_MinW, 200, A_MinH, 30, MUIA_MaxHeight, 10, TAG_DONE);
    win = MO(MUIC_Window, MUIA_Window_Title, T("wheel13"), MUIA_Window_ID, 0, MUIA_Window_Width, 560, MUIA_Window_Height, 220,
        MUIA_Window_RootObject, T(MO(MUIC_Group,
            MUIA_Group_Child, T(MO(MUIC_Group, MUIA_Group_Columns, 2,
                MUIA_Group_Child, T(sg[0]), MUIA_Group_Child, T(sg[1]),
                MUIA_Group_Child, T(sg[2]), MUIA_Group_Child, T(sg[3]), TAG_DONE)),
            MUIA_Group_Child, T(MO(MUIC_Group, MUIA_Group_Horiz, TRUE, MUIA_Group_Child, T(min),
                MUIA_Group_Child, T(MO(MUIC_Rectangle, MUIA_Weight, 1000, TAG_DONE)), TAG_DONE)), TAG_DONE)), TAG_DONE);
    app = MO(MUIC_Application, MUIA_Application_Title, T("wheel13"), MUIA_Application_Base, T("WHEEL13"),
        MUIA_Application_Window, T(win), TAG_DONE);
    if (!app) { out("no app\n"); return 20; }
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    set(win, MUIA_Window_Open, TRUE);
    out("window %ld,%ld\n", g_(win, MUIA_Window_LeftEdge), g_(win, MUIA_Window_TopEdge));
    for (i = 0; i < 4; i++)
    {
        box(names[i], v[i]);
        out("  virtual %ldx%ld\n", g_(v[i], MUIA_Virtgroup_Width), g_(v[i], MUIA_Virtgroup_Height));
        box("  group", sg[i]);
    }
    box("list", list); box("min", min);
    while (DoMethod(app, MUIM_Application_NewInput, &sigs) != MUIV_Application_ReturnID_Quit)
        if (sigs && (sigs = Wait(sigs | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C) break;
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    return 0;
}
