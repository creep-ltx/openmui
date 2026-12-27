/* newcls15: LayGroup, GIFAnim, Newstring, Popfrimage and Frimagedisplay (1.3b5).
 * Prints what the classes answer (also in RAM:n.log), then the window stays until Ctrl-C or
 * the close gadget. Arguments: an animated GIF, a file that is no GIF, then x (adds, removes
 * and replaces objects many times, for the memory). Ctrl-D prints the strings and specs.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o newcls15 tests/lean/newcls15.c
 */
#define NO_INLINE_STDARG
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <intuition/classusr.h>
#include "../../workbench/classes/zune/laygroup/LayGroup_mcc.h"
#include "../../workbench/classes/zune/gifanim/GIFAnim_mcc.h"
#include "../../workbench/classes/zune/newstring/Newstring_mcc.h"
#ifndef MUIA_Framedisplay_Spec
#define MUIA_Framedisplay_Spec 0x80421794UL
#endif
#ifndef MUIA_Imagedisplay_Spec
#define MUIA_Imagedisplay_Spec 0x8042a547UL
#endif
#define MO(name, ...) \
    ({ ULONG tags[] = {__VA_ARGS__}; MUI_NewObjectA(name, (struct TagItem *)tags); })
#define T(a) (ULONG)(a)
#define ADD MUIA_Group_Child
struct Library *MUIMasterBase;
ULONG __stack = 65536;
static void out(const char *f, ...)
{
    va_list a; FILE *h; int n = 100;
    while (!(h = fopen("RAM:n.log", "a")) && --n) Delay(1);     /* somebody reads it */
    va_start(a, f); vprintf(f, a); va_end(a);
    if (!h) return;
    va_start(a, f); vfprintf(h, f, a); va_end(a); fclose(h);
}
static ULONG xg(Object *o, ULONG a) { ULONG v = 0x12345678; get(o, a, &v); return v; }
static char *xs(Object *o, ULONG a) { char *s = NULL; get(o, a, &s); return s ? s : "-"; }
static ULONG told(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1"))
{ out("  %s: %ld\n", (char *)p[0], p[1]); return 0; }
static struct Hook hook = { {0}, (HOOKFUNC)told };
static void tell(Object *o, ULONG attr, const char *name)
{ DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, T(&hook), T(name), MUIV_TriggerValue); }
static Object *box(LONG w, LONG h, ULONG fix)
{ return MO(MUIC_Rectangle, MUIA_Frame, MUIV_Frame_Text, MUIA_InputMode, MUIV_InputMode_Toggle, MUIA_ShowSelState, TRUE,
    fix ? MUIA_FixWidth : TAG_IGNORE, w, fix ? MUIA_FixHeight : TAG_IGNORE, h, TAG_DONE); }
static void lay(const char *name, Object *g)
{
    struct List *l = (struct List *)xg(g, MUIA_Group_ChildList); Object *st = (Object *)l->lh_Head, *o; int n = 0;
    out("%s: %ld objects %ld columns %ld rows spacing %ld %ld offset %ld %ld width %ld of %ld x %ld\n", name,
        xg(g, MUIA_LayGroup_ChildNumber), xg(g, MUIA_LayGroup_NumberOfColumns), xg(g, MUIA_LayGroup_NumberOfRows),
        xg(g, MUIA_LayGroup_HorizSpacing), xg(g, MUIA_LayGroup_VertSpacing), xg(g, MUIA_LayGroup_LeftOffset), xg(g, MUIA_LayGroup_TopOffset),
        (LONG)_mwidth(g), xg(g, MUIA_Virtgroup_Width), xg(g, MUIA_Virtgroup_Height));
    while ((o = NextObject(&st)) && n++ < 12) out(" %ld,%ld %ldx%ld", (LONG)(_left(o) - _mleft(g)), (LONG)(_top(o) - _mtop(g)), (LONG)_width(o), (LONG)_height(o));
    out("\n");
}
static void gif(const char *name, Object *o)
{ if (!o) { out("%s: none\n", name); return; } out("%s: decoded %ld invalid %ld pics %ld current %ld anim %ld size %ldx%ld\n", name, xg(o, MUIA_GIFAnim_Decoded), xg(o, MUIA_GIFAnim_Invalid),
    xg(o, MUIA_GIFAnim_Pics), xg(o, MUIA_GIFAnim_Current), xg(o, MUIA_GIFAnim_Anim), (LONG)_mwidth(o), (LONG)_mheight(o)); }
static void specs(Object **p, Object **s)
{
    int i;
    for (i = 0; i < 2; i++) if (p[i]) out("spec %d frame [%s] image [%s]\n", i, xs(p[i], MUIA_Framedisplay_Spec), xs(p[i], MUIA_Imagedisplay_Spec));
    for (i = 0; i < 3; i++) if (s[i]) out("string %d [%s] start %ld pos %ld\n", i, xs(s[i], MUIA_String_Contents), xg(s[i], MUIA_Newstring_StartPos), xg(s[i], MUIA_String_BufferPos));
}

int main(int argc, char **argv)
{
    static const UBYTE size[][2] = {{30, 20}, {50, 10}, {20, 30}, {60, 15}, {30, 20}, {40, 25}, {25, 12}};
    const char *f1 = argc > 1 ? argv[1] : "", *f2 = argc > 2 ? argv[2] : "";
    Object *app, *win, *lg[3], *sg[2], *g[5], *s[3], *p[2], *gr; int i, k; ULONG sigs = 0; UBYTE *mem = NULL; LONG len = 0; BPTR fh;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    DeleteFile("RAM:n.log");
    if ((fh = Open(f1, MODE_OLDFILE))) { Seek(fh, 0, OFFSET_END); len = Seek(fh, 0, OFFSET_BEGINNING); if ((mem = AllocVec(len, 0))) Read(fh, mem, len); Close(fh); }
    lg[0] = MO(MUIC_LayGroup, TAG_DONE);
    lg[1] = MO(MUIC_LayGroup, MUIA_Group_SameSize, TRUE, MUIA_LayGroup_Selection, 1, MUIA_LayGroup_HorizSpacing, 2, MUIA_LayGroup_VertSpacing, 6, MUIA_LayGroup_LeftOffset, 5, MUIA_LayGroup_TopOffset, 3, TAG_DONE);
    lg[2] = MO(MUIC_LayGroup, MUIA_LayGroup_Spacing, 1, MUIA_LayGroup_LeftOffset, -1, MUIA_LayGroup_TopOffset, -1, TAG_DONE);
    for (k = 0; k < 3; k++) if (!lg[k]) { out("no LayGroup %d\n", k); return 10; }
    for (k = 0; k < 3; k++) for (i = 0; i < 7; i++) DoMethod(lg[k], OM_ADDMEMBER, T(k == 1 ? box(34, 18, 1) : box(size[i][0], size[i][1], 1)));
    out("before: %ld objects spacing %ld %ld offset %ld %ld\n", xg(lg[0], MUIA_LayGroup_ChildNumber), xg(lg[0], MUIA_LayGroup_HorizSpacing), xg(lg[0], MUIA_LayGroup_VertSpacing), xg(lg[2], MUIA_LayGroup_LeftOffset), xg(lg[2], MUIA_LayGroup_TopOffset));
    tell(lg[0], MUIA_LayGroup_ChildNumber, "number"); tell(lg[0], MUIA_LayGroup_NumberOfColumns, "columns"); tell(lg[0], MUIA_LayGroup_NumberOfRows, "rows");
    for (k = 0; k < 2; k++) sg[k] = MO(MUIC_Scrollgroup, MUIA_Scrollgroup_FreeHoriz, FALSE, MUIA_Scrollgroup_Contents, T(lg[k]), TAG_DONE);

    g[0] = MO(MUIC_GIFAnim, MUIA_Frame, MUIV_Frame_Text, MUIA_GIFAnim_File, T(f1), TAG_DONE);
    g[1] = MO(MUIC_GIFAnim, MUIA_Frame, MUIV_Frame_Text, MUIA_GIFAnim_Data, T(mem), MUIA_GIFAnim_DataSize, len, MUIA_GIFAnim_Scale, 130, MUIA_GIFAnim_Anim, FALSE, MUIA_GIFAnim_Sync, TRUE, TAG_DONE);
    g[2] = MO(MUIC_GIFAnim, MUIA_Frame, MUIV_Frame_Text, MUIA_GIFAnim_File, T(f2), TAG_DONE);
    g[3] = MO(MUIC_GIFAnim, MUIA_Frame, MUIV_Frame_Text, TAG_DONE);
    g[4] = MO(MUIC_GIFAnim, MUIA_Frame, MUIV_Frame_Text, MUIA_GIFAnim_File, T(f1), MUIA_GIFAnim_Scale, 30, MUIA_GIFAnim_Transparent, FALSE, MUIA_GIFAnim_Current, 2, MUIA_GIFAnim_Anim, FALSE, TAG_DONE);
    if (g[0]) { tell(g[0], MUIA_GIFAnim_Decoded, "decoded"); tell(g[1], MUIA_GIFAnim_Current, "frame"); }
    out("next before the window %ld\n", g[1] ? DoMethod(g[1], MUIM_GIFAnim_Next) : -1);

    for (i = 0; i < 3; i++) s[i] = MO(MUIC_Newstring, MUIA_Frame, MUIV_Frame_String, MUIA_CycleChain, 1, i ? MUIA_Newstring_EditHook : TAG_IGNORE, -i, MUIA_String_Contents, T(i ? "12" : "one two,three/four"), TAG_DONE);
    if (s[0]) { out("separators [%s]", xs(s[0], MUIA_Newstring_WordSeparators)); set(s[0], MUIA_Newstring_WordSeparators, T("/")); out(" [%s]\n", xs(s[0], MUIA_Newstring_WordSeparators)); }

    p[0] = MUI_NewObject("Popfrimage.mui", MUIA_Window_Title, T("Frame and background"), MUIA_CycleChain, 1, MUIA_ControlChar, 'p', MUIA_FixHeight, 30, MUIA_Framedisplay_Spec, 0, MUIA_Imagedisplay_Spec, 0, MUIA_FixHeight, 0, TAG_DONE);
    p[1] = MUI_NewObject("Frimagedisplay.mui", TAG_DONE);
    out("popfrimage %d frimagedisplay %d\n", !!p[0], !!p[1]);
    if (p[0]) { specs(p, s); tell(p[0], MUIA_Framedisplay_Spec, "frame spec"); tell(p[0], MUIA_Imagedisplay_Spec, "image spec"); }
    for (i = 0; i < 2; i++) if (p[i]) { set(p[i], MUIA_Framedisplay_Spec, T("202222")); set(p[i], MUIA_Imagedisplay_Spec, T("2:m2")); }
    specs(p, s);

    gr = MO(MUIC_Group, MUIA_Group_Horiz, TRUE, TAG_DONE);
    for (i = 0; i < 5; i++) if (g[i]) DoMethod(gr, OM_ADDMEMBER, T(g[i]));
    for (i = 0; i < 2; i++) if (p[i]) DoMethod(gr, OM_ADDMEMBER, T(p[i]));
    { Object *sr = MO(MUIC_Group, MUIA_Group_Horiz, TRUE, MUIA_VertWeight, 0, TAG_DONE), *lr = MO(MUIC_Group, MUIA_Group_Horiz, TRUE, ADD, T(sg[0]), ADD, T(sg[1]), ADD, T(lg[2]), TAG_DONE);
    for (i = 0; i < 3; i++) if (s[i]) DoMethod(sr, OM_ADDMEMBER, T(s[i]));
    app = MO(MUIC_Application, MUIA_Application_Title, T("newcls15"), MUIA_Application_Base, T("NEWCLS15"), MUIA_Application_Window,
        T(win = MO(MUIC_Window, MUIA_Window_Title, T("newcls15"), MUIA_Window_ID, 0, MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 12,
            MUIA_Window_Width, 620, MUIA_Window_Height, 220, MUIA_Window_RootObject, T(MO(MUIC_Group, ADD, T(lr), ADD, T(gr), ADD, T(sr), TAG_DONE)), TAG_DONE)), TAG_DONE); }
    if (!app) { out("no app\n"); return 20; }
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, T(app), 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    set(win, MUIA_Window_Open, TRUE); out("open %ld\n", xg(win, MUIA_Window_Open));
    for (i = 0; i < 40; i++) { DoMethod(app, MUIM_Application_NewInput, T(&sigs)); Delay(5); }
    lay("plain", lg[0]); lay("same", lg[1]); lay("centred", lg[2]);
    for (i = 0; i < 5; i++) { char n[8]; sprintf(n, "gif %d", i); gif(n, g[i]); }
    if (g[1]) {
        out("last %ld", DoMethod(g[1], MUIM_GIFAnim_Last)); out(" now %ld\n", xg(g[1], MUIA_GIFAnim_Current));
        out("next %ld", DoMethod(g[1], MUIM_GIFAnim_Next)); out(" now %ld\n", xg(g[1], MUIA_GIFAnim_Current));
        out("pred %ld", DoMethod(g[1], MUIM_GIFAnim_Pred)); out(" now %ld\n", xg(g[1], MUIA_GIFAnim_Current));
        out("first %ld", DoMethod(g[1], MUIM_GIFAnim_First)); out(" now %ld\n", xg(g[1], MUIA_GIFAnim_Current));
        set(g[1], MUIA_GIFAnim_Current, 99); out("99: %ld\n", xg(g[1], MUIA_GIFAnim_Current)); set(g[1], MUIA_GIFAnim_Current, 1);
        out("play once %ld\n", DoMethod(g[1], MUIM_GIFAnim_Play, MUIV_GIFAnim_Play_Once | MUIV_GIFAnim_Play_Rewind));
        for (i = 0; i < 30; i++) { DoMethod(app, MUIM_Application_NewInput, T(&sigs)); Delay(5); } gif("after once", g[1]);
        if (g[2]) out("bad file: next %ld\n", DoMethod(g[2], MUIM_GIFAnim_Next)); }
    DoMethod(lg[0], MUIM_Group_InitChange); DoMethod(lg[0], OM_ADDMEMBER, T(box(33, 9, 1))); DoMethod(lg[0], MUIM_Group_ExitChange); lay("added", lg[0]);
    set(lg[0], MUIA_LayGroup_Spacing, 9); set(lg[0], MUIA_LayGroup_LeftOffset, 7); lay("spacing 9 left 7", lg[0]);
    if (s[0]) { set(s[0], MUIA_Newstring_StartPos, 4); out("start %ld\n", xg(s[0], MUIA_Newstring_StartPos)); }
    if (argc > 3 && *argv[3] == 'x')
    {
        ULONG m0 = 0;
        for (i = 0; i < 6; i++)
        {
            Object *o[4]; if (i == 2) m0 = AvailMem(MEMF_ANY);
            o[0] = MO(MUIC_GIFAnim, MUIA_GIFAnim_File, T(f1), TAG_DONE); o[1] = MO(MUIC_GIFAnim, MUIA_GIFAnim_File, T(f2), TAG_DONE);
            o[2] = MUI_NewObject("Popfrimage.mui", MUIA_Framedisplay_Spec, T("202222"), TAG_DONE); o[3] = MO(MUIC_Newstring, MUIA_Newstring_WordSeparators, T(" "), TAG_DONE);
            DoMethod(gr, MUIM_Group_InitChange); for (k = 0; k < 4; k++) if (o[k]) DoMethod(gr, OM_ADDMEMBER, T(o[k])); DoMethod(gr, MUIM_Group_ExitChange);
            for (k = 0; k < 10; k++) { DoMethod(app, MUIM_Application_NewInput, T(&sigs)); Delay(4); }
            DoMethod(gr, MUIM_Group_InitChange); for (k = 0; k < 4; k++) if (o[k]) { DoMethod(gr, OM_REMMEMBER, T(o[k])); MUI_DisposeObject(o[k]); } DoMethod(gr, MUIM_Group_ExitChange);
        }
        out("memory lost over 4 rounds: %ld\n", (LONG)(m0 - AvailMem(MEMF_ANY)));
    }
    out("ready\n");
    while (DoMethod(app, MUIM_Application_NewInput, T(&sigs)) != MUIV_Application_ReturnID_Quit)
        if (sigs) { sigs = Wait(sigs | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D); if (sigs & SIGBREAKF_CTRL_C) break; if (sigs & SIGBREAKF_CTRL_D) { specs(p, s); lay("now", lg[0]); lay("now same", lg[1]); gif("now", g[0]); } }
    set(win, MUIA_Window_Open, FALSE); MUI_DisposeObject(app); FreeVec(mem); out("disposed\n"); CloseLibrary(MUIMasterBase); return 0;
}
