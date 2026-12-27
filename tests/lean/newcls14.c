/* newcls14: Guigfx, BetterBalance, NumericString, NumericList and ColorSlider (1.3b4).
 * Checks attributes and methods and prints a line for each (also in RAM:n.log), then the
 * window stays until Ctrl-C or the close gadget. Arguments: one or two picture files, then
 * x (changes the pictures while they are shown, for the memory) or s (a 64-colour screen).
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o newcls14 tests/lean/newcls14.c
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
#include "../../workbench/classes/zune/guigfx/Guigfx_mcc.h"
#include "../../workbench/classes/zune/betterbalance/BetterBalance_mcc.h"
#include "../../workbench/classes/zune/numericlist/NumericList_mcc.h"
#include "../../workbench/classes/zune/numericstring/NumericString_mcc.h"
#include "../../workbench/classes/zune/colorslider/ColorSlider_mcc.h"
#define MO(name, ...) \
    ({ ULONG tags[] = {__VA_ARGS__}; MUI_NewObjectA(name, (struct TagItem *)tags); })
#define T(a) (ULONG)(a)
#define ADD MUIA_Group_Child
struct Library *MUIMasterBase;
ULONG __stack = 65536;
static void out(const char *f, ...)
{
    va_list a; FILE *h = fopen("RAM:n.log", "a");
    va_start(a, f); vprintf(f, a); va_end(a);
    if (!h) return;
    va_start(a, f); vfprintf(h, f, a); va_end(a); fclose(h);
}
static ULONG xg(Object *o, ULONG a) { ULONG v = 0x12345678; get(o, a, &v); return v; }
static ULONG told(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1"))
{ out("  %s: %ld\n", (char *)p[0], p[1]); return 0; }
static struct Hook hook = { {0}, (HOOKFUNC)told };
static void tell(Object *o, ULONG attr, const char *name)
{ DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, T(&hook), T(name), MUIV_TriggerValue); }
static Object *pic(const char *f, ULONG q, ULONG scale, ULONG trans)
{ return MO(MUIC_Guigfx, MUIA_Frame, MUIV_Frame_Group, MUIA_Guigfx_FileName, T(f), MUIA_Guigfx_Quality, q,
    MUIA_Guigfx_ScaleMode, scale, MUIA_Guigfx_Transparency, trans, MUIA_Guigfx_TransparentColor, 0xffffff, TAG_DONE); }
static UWORD bits[] = {0x0000,0x7ffe,0x4002,0x4002,0x4002,0x4002,0x7ffe,0x0000,  0xffff,0x8001,0x8001,0x8ff1,0x8ff1,0x8001,0x8001,0xffff};
static struct Image img = {0, 0, 16, 8, 2, bits, 3, 0, NULL};
#define F 0xffffffffUL
static ULONG table[] = {0,0,0, F,0,0, 0,F,0, 0,0,F};

int main(int argc, char **argv)
{
    Object *app, *win, *g[8], *grid, *n, *l, *c, *b[2], *hg, *r[3], *ds; int i; ULONG sigs = 0;
    const char *f1 = argc > 1 ? argv[1] : "", *f2 = argc > 2 ? argv[2] : f1;
    struct MUIP_Guigfx_BitMapInfo bi = {1, 0, NULL, table, NULL, 0, 0};
    struct MUIP_Guigfx_ImageInfo ii = {1, 0, &img, table};
    struct BitMap *bm; struct RastPort rp; struct Screen *sc = NULL;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    DeleteFile("RAM:n.log");
    bm = AllocBitMap(40, 30, 2, BMF_CLEAR, NULL); InitRastPort(&rp); rp.BitMap = bm;
    for (i = 0; i < 4; i++) { SetAPen(&rp, i); RectFill(&rp, i * 10, 0, i * 10 + 9, 29); }
    bi.Bitmap = bm;
    g[0] = pic(f1, 0, NISMF_SCALEFREE, 0);
    g[1] = pic(f1, 3, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE, 0);
    g[2] = pic(f1, 2, NISMF_SCALEFREE | NISMF_KEEPASPECT, NITRF_RGB);
    g[3] = pic(f2, 3, 7, NITRF_MASK);
    g[4] = pic(f2, 0, 7, NITRF_MASK | NITRF_RGB);
    g[5] = MO(MUIC_Guigfx, MUIA_Frame, MUIV_Frame_Group, MUIA_Guigfx_BitmapInfo, T(&bi), MUIA_Guigfx_ScaleMode, 0, TAG_DONE);
    g[6] = MO(MUIC_Guigfx, MUIA_Frame, MUIV_Frame_Group, MUIA_Guigfx_ImageInfo, T(&ii), MUIA_Guigfx_ScaleMode, 3, TAG_DONE);
    /* MUI 5: no object without a picture */
    { Object *x[4]; x[0] = pic("RAM:not there", 3, 7, 0); x[1] = pic("", 3, 7, 0); x[2] = pic(NULL, 3, 7, 0); x[3] = pic("S:Startup-Sequence", 3, 7, 0);
      out("missing %d empty %d null %d text %d (0 0 0 0)\n", !!x[0], !!x[1], !!x[2], !!x[3]); for (i = 0; i < 4; i++) if (x[i]) MUI_DisposeObject(x[i]); }
    g[7] = pic(f1, 1, NISMF_SCALEDOWN, 0);
    n = MO(MUIC_NumericString, MUIA_Numeric_Min, 5, MUIA_Numeric_Max, 50, MUIA_Numeric_Value, 60, TAG_DONE);
    l = MO(MUIC_NumericList, MUIA_Frame, MUIV_Frame_InputList, TAG_DONE);
    c = MO(MUIC_ColorSlider, TAG_DONE);
    b[0] = MO(MUIC_BetterBalance, MUIA_ObjectID, 1, TAG_DONE); b[1] = MO(MUIC_BetterBalance, MUIA_ObjectID, 2, TAG_DONE);
    out("guigfx %d%d%d%d%d%d%d%d numstr %d list %d slider %d balance %d%d\n", !!g[0], !!g[1], !!g[2], !!g[3], !!g[4], !!g[5], !!g[6], !!g[7], !!n, !!l, !!c, !!b[0], !!b[1]);
    for (i = 0; i < 8; i++) if (!g[i]) return 20;
    if (!n || !l || !c || !b[0] || !b[1]) return 20;
    out("guigfx name [%s] quality %ld scale %ld trans %ld colour %lx rect %lx\n", (char *)xg(g[1], MUIA_Guigfx_FileName), xg(g[1], MUIA_Guigfx_Quality),
        xg(g[1], MUIA_Guigfx_ScaleMode), xg(g[3], MUIA_Guigfx_Transparency), xg(g[1], MUIA_Guigfx_TransparentColor), xg(g[1], MUIA_Guigfx_ShowRect));

    tell(n, MUIA_Numeric_Value, "value");
    out("numstr %ld [%s] (50)\n", xg(n, MUIA_Numeric_Value), (char *)xg(n, MUIA_String_Contents));
    DoMethod(n, MUIM_Numeric_Decrease, 3); DoMethod(n, MUIM_Numeric_Increase, 100); set(n, MUIA_Numeric_Value, 1);
    out("numstr %ld [%s] (5)\n", xg(n, MUIA_Numeric_Value), (char *)xg(n, MUIA_String_Contents));
    set(n, MUIA_Numeric_Min, -20); set(n, MUIA_Numeric_Value, -7); set(n, MUIA_Numeric_Max, -10);
    out("numstr %ld [%s] (-10) min %ld max %ld\n", xg(n, MUIA_Numeric_Value), (char *)xg(n, MUIA_String_Contents), xg(n, MUIA_Numeric_Min), xg(n, MUIA_Numeric_Max));
    set(n, MUIA_Numeric_Max, 1000);

    tell(l, MUIA_NumericList_Current, "current");
    { ULONG v[] = {30, 7, 1200, 15}; for (i = 0; i < 4; i++) DoMethod(l, MUIM_List_InsertSingle, v[i], MUIV_List_Insert_Sorted); }
    out("list:"); for (i = 0; i < 4; i++) { LONG *e = NULL; DoMethod(l, MUIM_List_GetEntry, i, T(&e)); out(" %ld", e ? *e : -1); } out(" (7 15 30 1200)\n");
    set(l, MUIA_NumericList_Current, 30); out("current %ld active %ld\n", xg(l, MUIA_NumericList_Current), xg(l, MUIA_List_Active));
    set(l, MUIA_NumericList_Current, 99); set(l, MUIA_List_Active, 0); out("current %ld\n", xg(l, MUIA_NumericList_Current));
    out("slider %ld..%ld:", xg(c, MUIA_Numeric_Min), xg(c, MUIA_Numeric_Max));
    { ULONG v[] = {1, 8, 15, 16, 24, 32}; for (i = 0; i < 6; i++) out(" %s", (char *)DoMethod(c, MUIM_Numeric_Stringify, v[i])); } out("\n");

    for (i = 0; i < 3; i++) r[i] = MO(MUIC_Rectangle, MUIA_Frame, MUIV_Frame_Text, MUIA_FixHeight, 12, TAG_DONE);
    hg = MO(MUIC_Group, MUIA_Group_Horiz, TRUE, ADD, T(r[0]), ADD, T(b[0]), ADD, T(r[1]), ADD, T(b[1]), ADD, T(r[2]), TAG_DONE);
    grid = MO(MUIC_Group, MUIA_Group_Columns, 4, ADD, T(g[0]), ADD, T(g[1]), ADD, T(g[2]), ADD, T(g[3]), ADD, T(g[4]), ADD, T(g[5]), ADD, T(g[6]), ADD, T(g[7]), TAG_DONE);
    ds = MO(MUIC_Dataspace, TAG_DONE);
    set(r[0], MUIA_HorizWeight, 30); set(r[2], MUIA_HorizWeight, 170); DoMethod(hg, MUIM_Export, T(ds));
    set(r[0], MUIA_HorizWeight, 100); set(r[2], MUIA_HorizWeight, 5); DoMethod(hg, MUIM_Import, T(ds));
    out("balance weights %ld %ld %ld (30 100 170)\n", xg(r[0], MUIA_HorizWeight), xg(r[1], MUIA_HorizWeight), xg(r[2], MUIA_HorizWeight));

    if (argc > 3 && *argv[3] == 's') { ULONG t[] = {SA_Depth, 6, SA_DisplayID, 0x29000, SA_LikeWorkbench, TRUE, SA_Title, T("newcls14"), TAG_DONE};
        if (!(sc = OpenScreenTagList(NULL, (struct TagItem *)t))) out("no screen\n"); }
    app = MO(MUIC_Application, MUIA_Application_Title, T("newcls14"), MUIA_Application_Base, T("NEWCLS14"), MUIA_Application_Window,
        T(win = MO(MUIC_Window, MUIA_Window_Title, T("newcls14"), sc ? MUIA_Window_Screen : TAG_IGNORE, T(sc), MUIA_Window_ID, 0, MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 12,
            MUIA_Window_Width, 560, MUIA_Window_Height, 230, MUIA_Window_RootObject, T(MO(MUIC_Group, ADD, T(grid), ADD, T(hg),
                ADD, T(MO(MUIC_Group, MUIA_Group_Horiz, TRUE, MUIA_VertWeight, 0, ADD, T(n), ADD, T(c), TAG_DONE)),
                ADD, T(MO(MUIC_Listview, MUIA_VertWeight, 30, MUIA_Listview_List, T(l), TAG_DONE)), TAG_DONE)), TAG_DONE)), TAG_DONE);
    if (!app) return 20;
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, T(app), 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    set(win, MUIA_Window_Open, TRUE); out("open %ld\n", xg(win, MUIA_Window_Open));
    if (argc > 3 && *argv[3] == 'x')       /* change them while they are shown, many times: for the memory */
    {
        struct Rect32 rc = {10, 10, 60, 40}; ULONG m0 = 0; struct DateStamp d[6];
        for (i = 0; i < 6; i++)
        {
            if (i == 2) m0 = AvailMem(MEMF_ANY);
            DateStamp(&d[0]); set(g[1], MUIA_Guigfx_FileName, i & 1 ? f1 : f2);
            DateStamp(&d[1]); set(g[0], MUIA_Guigfx_ShowRect, i & 1 ? 0 : T(&rc));
            DateStamp(&d[2]); set(g[7], MUIA_Guigfx_FileName, i & 1 ? NULL : f1);
            DateStamp(&d[3]); set(g[5], MUIA_Guigfx_BitmapInfo, T(&bi));
            DateStamp(&d[4]); set(g[3], MUIA_Guigfx_Quality, i & 3); DateStamp(&d[5]);
#define TK(k) ((d[k + 1].ds_Minute - d[k].ds_Minute) * 3000 + d[k + 1].ds_Tick - d[k].ds_Tick)
            if (i < 2) out("ticks: file %ld part %ld second file %ld bitmap %ld quality %ld\n", TK(0), TK(1), TK(2), TK(3), TK(4));
        }
        out("memory lost over 4 rounds: %ld\n", (LONG)(m0 - AvailMem(MEMF_ANY)));
    }
    while (DoMethod(app, MUIM_Application_NewInput, T(&sigs)) != MUIV_Application_ReturnID_Quit)
        if (sigs && ((sigs = Wait(sigs | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    MUI_DisposeObject(app); MUI_DisposeObject(ds); FreeBitMap(bm); if (sc) CloseScreen(sc); out("disposed\n"); CloseLibrary(MUIMasterBase); return 0;
}
