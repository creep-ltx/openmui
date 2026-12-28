/* leftscroll: MUIA_Window_UseLeftBorderScroller (MUI 3.8): a prop in the left border.
 *   leftscroll [l|r|b|h][x]: left (default), right, both, horizontal (the bottom border);
 *   x: contents that can be resized (else fixed). Prints the window's borders and what
 *   a click on the prop's arrows does (for the mouse), until Ctrl-C or the close gadget.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o leftscroll tests/lean/leftscroll.c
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
struct Library *MUIMasterBase;
ULONG __stack = 32768;
static ULONG told(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1"))
{ FILE *f = fopen("RAM:l.log", "a"); if (f) { fprintf(f, "%s first %ld\n", (char *)p[0], p[1]); fclose(f); } return 0; }
static struct Hook hook = { {0}, (HOOKFUNC)told };
int main(int argc, char **argv)
{
    char m = argc > 1 ? *argv[1] : 'l', x2 = argc > 1 && argv[1][0] ? argv[1][1] : 0; Object *app, *win, *p, *q = NULL, *t; ULONG sigs = 0; struct Window *w = NULL; FILE *f;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 13))) return 20;
#define PROP(side) MO(MUIC_Prop, MUIA_Prop_UseWinBorder, side, MUIA_Prop_Entries, 100, MUIA_Prop_Visible, 20, MUIA_Prop_First, 10, TAG_DONE)
    p = PROP(m == 'h' ? MUIV_Prop_UseWinBorder_Bottom : m == 'r' ? MUIV_Prop_UseWinBorder_Right : MUIV_Prop_UseWinBorder_Left);
    if (m == 'b') q = PROP(MUIV_Prop_UseWinBorder_Right);
    t = x2 ? MO(MUIC_Text, MUIA_Frame, MUIV_Frame_Text, MUIA_Text_SetVMax, FALSE, MUIA_Text_Contents, T("a line of text here\nanother line\nand one\nmore\nof\nthem"), TAG_DONE) :
        MO(MUIC_Rectangle, MUIA_Frame, MUIV_Frame_Text, MUIA_FixWidth, 200, MUIA_FixHeight, 100, TAG_DONE);
    app = MO(MUIC_Application, MUIA_Application_Title, T("leftscroll"), MUIA_Application_Base, T("LEFTSCROLL"), MUIA_Application_Window,
        T(win = MO(MUIC_Window, MUIA_Window_Title, T("leftscroll"), MUIA_Window_LeftEdge, 40, MUIA_Window_TopEdge, 30,
            MUIA_Window_UseLeftBorderScroller, m == 'l' || m == 'b', MUIA_Window_UseRightBorderScroller, m == 'r' || m == 'b',
            MUIA_Window_UseBottomBorderScroller, m == 'h',
            MUIA_Window_RootObject, T(MO(MUIC_Group, MUIA_Group_Child, T(t), MUIA_Group_Child, T(p), q ? MUIA_Group_Child : TAG_IGNORE, T(q), TAG_DONE)), TAG_DONE)), TAG_DONE);
    if (!app) return 20;
    DoMethod(p, MUIM_Notify, MUIA_Prop_First, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, T(&hook), T("first prop"), MUIV_TriggerValue);
    if (q) DoMethod(q, MUIM_Notify, MUIA_Prop_First, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, T(&hook), T("right prop"), MUIV_TriggerValue);
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, T(app), 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    set(win, MUIA_Window_Open, TRUE); get(win, MUIA_Window_Window, &w);
    if ((f = fopen("RAM:l.log", "w")))
    {
        if (w) { ULONG x = 0; struct Gadget *g; get(t, MUIA_LeftEdge, &x);
            fprintf(f, "%c window %d,%d %dx%d borders %d %d %d %d contents at %ld\n", m, w->LeftEdge, w->TopEdge, w->Width, w->Height, w->BorderLeft, w->BorderTop, w->BorderRight, w->BorderBottom, x);
            for (g = w->FirstGadget; g; g = g->NextGadget) if (!(g->GadgetType & GTYP_SYSGADGET))
                fprintf(f, " gadget %d,%d %dx%d activation %x\n", g->LeftEdge, g->TopEdge, g->Width, g->Height, g->Activation); }
        else fprintf(f, "no window\n");
        fclose(f);
    }
    while (DoMethod(app, MUIM_Application_NewInput, T(&sigs)) != MUIV_Application_ReturnID_Quit)
        if (sigs && ((sigs = Wait(sigs | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
