/* newattr16: MUI 4/5 attributes and methods of the core classes (1.3b6), the same program for MUI 3.8, MUI 5 and OpenMUI.
 * Prints what they answer (also in RAM:n.log), then the window stays until Ctrl-C or the close gadget: double clicks,
 * clicks on the same list line and the context menus are told as they happen. Ctrl-D: the colour and pen window.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o newattr16 tests/lean/newattr16.c
 */
#define NO_INLINE_STDARG
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <libraries/mui.h>
#include <dos/exall.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <intuition/classusr.h>
#define A_Dirlist_Pattern 0x8042c761
#define A_Dirlist_ExAllType 0x8042cd7c
#define M_Dirlist_Rename 0x8042d336
#define M_Dirlist_SetComment 0x8042b378
#define M_Dirlist_SetProtection 0x804202bb
#define A_InfoRate 0x804253c8
#define A_KeepStyles 0x80427b9f
#define A_CLUTSize 0x8042bde3
#define A_Threshold 0x8042437c
#define A_HorizCenter 0x8042cc64
#define A_VertCenter 0x8042c008
#define A_ForwardDepth 0x80428488
#define A_NoNotifyMethod 0x80420a74
#define M_DoChildMethods 0x80429a3c
#define M_QueryColumnWidth 0x8042e09e
#define M_Text 0x8042ee70
#define M_TextDim 0x80422ad7
#define M_DrawBackgroundParent 0x804240e7
#define A_DrawInfo 0x80423726
#define A_FontMatchString 0x804263c1
#define A_DoubleClick 0x8042f057
#define A_AgainClick 0x804214c2
#define A_ContextMenuHook 0x80427c6e
#define M_ContextMenuAdd 0x8042df9e
#define A_ContextMenu 0x8042b704
#define A_ModeID 0x8042ec59
#define A_PSIMode 0x80421cbb
#define C_Pixmap "Pixmap.mui"
#define A_PixData 0x80429ea0
#define A_PixFormat 0x8042ab14
#define A_PixWidth 0x8042ccb8
#define A_PixHeight 0x804288be
#define A_PixCLUT 0x8042042a
#define MO(name, ...) \
    ({ ULONG tags[] = {__VA_ARGS__}; MUI_NewObjectA(name, (struct TagItem *)tags); })
#define T(a) (ULONG)(a)
#define ADD MUIA_Group_Child
struct Library *MUIMasterBase;
ULONG __stack = 65536;
static FILE *logf;                      /* open until "ready"; then a line at a time, for a reader */
static BOOL keep = TRUE;
static void out(const char *f, ...)
{
    va_list a; int n = 100;
    while (!logf && !(logf = fopen("RAM:n.log", "a")) && --n) Delay(1);
    va_start(a, f); vprintf(f, a); va_end(a);
    if (!logf) return;
    va_start(a, f); vfprintf(logf, f, a); va_end(a);
    if (!keep) { fclose(logf); logf = NULL; }
}
static void esc(const char *s)
{ char b[200]; int n = 0; for (; s && *s && n < 190; s++) if (*s == 27) b[n++] = '^'; else b[n++] = *s; b[n] = 0; out("  [%s]\n", b); }
static ULONG xg(Object *o, ULONG a) { ULONG v = 0x12345678; get(o, a, &v); return v; }
static ULONG told(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1"))
{ out("  told %s: %lx\n", (char *)p[0], p[1]); return 0; }
static struct Hook hook = { {0}, (HOOKFUNC)told };
static void tell(Object *o, ULONG attr, const char *name)
{ DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, MUIV_Notify_Self, 4, MUIM_CallHook, T(&hook), T(name), MUIV_TriggerValue); }
static ULONG crc(Object *o)
{
    struct RastPort *rp = _rp(o); ULONG c = 0; LONG x, y;
    /* two rows, every fifth pixel: ReadPixel takes milliseconds on a true-colour screen */
    for (y = _mtop(o); y <= _mbottom(o); y += (_mheight(o) + 1) / 2) for (x = _mleft(o); x <= _mright(o); x += 5) c = c * 31 + ReadPixel(rp, x, y);
    return c & 0xffffff;
}
/* a text of our own, drawn with MUIM_Text; below it the parent's background brighter and darker */
static struct MUI_CustomClass *mcc;
static Object *menuA, *menuB, *ctxobj, *addobj, *defobj;
static ULONG disp(struct IClass *cl __asm("a0"), Object *obj __asm("a2"), Msg msg __asm("a1"))
{
    if (msg->MethodID == MUIM_AskMinMax)
    {
        struct MUI_MinMax *m; ULONG d;
        DoSuperMethodA(cl, obj, msg); m = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
        d = DoMethod(obj, M_TextDim, T("foo \033bbar"), -1, T("\033c"), 0);
        out("textdim %ld x %ld", d & 0xffff, d >> 16);
        d = DoMethod(obj, M_TextDim, T("foo bar"), 3, 0, 0); out(", of 3: %ld x %ld", d & 0xffff, d >> 16);
        d = DoMethod(obj, M_TextDim, T("two\nlines"), -1, 0, 0); out(", two lines: %ld x %ld\n", d & 0xffff, d >> 16);
        m->MinWidth += 150; m->DefWidth += 150; m->MaxWidth += 150; m->MinHeight += 50; m->DefHeight += 50; m->MaxHeight += 50;
        return 0;
    }
    if (msg->MethodID == MUIM_Draw)
    {
        LONG l, t;
        DoSuperMethodA(cl, obj, msg); l = _mleft(obj); t = _mtop(obj);
        DoMethod(obj, M_Text, l, t, 150, 12, T("foo bar"), -1, T("\033c"), 'b');
        DoMethod(obj, M_Text, l, t + 12, 150, 12, T("right \033bbold"), -1, T("\033r"), 0);
        DoMethod(obj, M_Text, l, t + 24, 150, 12, T("left only"), 4, 0, 0);
        DoMethod(obj, M_DrawBackgroundParent, l, t + 36, 50, 14, 0, 0, 0, 0);
        DoMethod(obj, M_DrawBackgroundParent, l + 50, t + 36, 50, 14, 40, 0, 0, 0);
        DoMethod(obj, M_DrawBackgroundParent, l + 100, t + 36, 50, 14, -40, 0, 0, 0);
        return 0;
    }
    if (msg->MethodID == M_ContextMenuAdd)
    {
        ULONG *p = (ULONG *)msg; Object *m;
        out("contextmenuadd on %s strip %s\n", obj == addobj ? "add" : obj == ctxobj ? "hook" : obj == defobj ? "default" : "?", p[1] ? "yes" : "no");
        if (obj != addobj) return DoSuperMethodA(cl, obj, msg);
        m = MO(MUIC_Menu, MUIA_Menu_Title, T("Added"), MUIA_Family_Child, T(MO(MUIC_Menuitem, MUIA_Menuitem_Title, T("Added one"), MUIA_UserData, 77, TAG_DONE)), TAG_DONE);
        if (m && p[1]) DoMethod((Object *)p[1], OM_ADDMEMBER, m);
        return DoSuperMethodA(cl, obj, msg);
    }
    if (msg->MethodID == MUIM_ContextMenuChoice)
        out("choice %ld\n", xg((Object *)((ULONG *)msg)[1], MUIA_UserData));
    if (msg->MethodID == MUIM_ContextMenuBuild && obj == defobj) { out("build: default\n"); return 0xffffffff; }
    return DoSuperMethodA(cl, obj, msg);
}
static ULONG ctx(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1"))
{ out("menu hook: x %ld of %ld\n", p[1] - _left(o), (LONG)_width(o)); return (ULONG)((LONG)p[1] <= _left(o) + _width(o) / 2 ? menuA : menuB); }
static struct Hook ctxhook = { {0}, (HOOKFUNC)ctx };
static Object *strip(const char *s, ULONG id)
{ return MO(MUIC_Menustrip, MUIA_Family_Child, T(MO(MUIC_Menu, MUIA_Menu_Title, T(s), MUIA_Family_Child,
    T(MO(MUIC_Menuitem, MUIA_Menuitem_Title, T(s), MUIA_UserData, id, TAG_DONE)), TAG_DONE)), TAG_DONE); }
static Object *box(void)
{ return MO(MUIC_Rectangle, MUIA_Frame, MUIV_Frame_Text, MUIA_FixWidth, 20, MUIA_FixHeight, 8, TAG_DONE); }
static Object *cgroup(ULONG horiz, LONG h, LONG v)
{ return MO(MUIC_Group, MUIA_Group_Horiz, horiz, MUIA_Frame, MUIV_Frame_Group, h < 0 ? TAG_IGNORE : A_HorizCenter, h, v < 0 ? TAG_IGNORE : A_VertCenter, v,
    ADD, T(box()), ADD, T(MO(MUIC_Rectangle, MUIA_FixWidth, horiz ? 10 : 60, MUIA_FixHeight, horiz ? 40 : 6, TAG_DONE)), TAG_DONE); }
static void lay(const char *name, Object *g)
{
    struct List *l = (struct List *)xg(g, MUIA_Group_ChildList); Object *st = (Object *)l->lh_Head, *o;
    out("%s: hc %lx vc %lx in %ld x %ld:", name, xg(g, A_HorizCenter), xg(g, A_VertCenter), (LONG)_mwidth(g), (LONG)_mheight(g));
    while ((o = NextObject(&st))) out(" %ld,%ld %ldx%ld", (LONG)(_left(o) - _mleft(g)), (LONG)(_top(o) - _mtop(g)), (LONG)_width(o), (LONG)_height(o));
    out("\n");
}
static void files(const char *name, Object *d)
{
    LONG i; struct FileInfoBlock *f;
    out("%s: %ld entries", name, xg(d, MUIA_List_Entries));
    for (i = 0; i < 6; i++) { f = NULL; DoMethod(d, MUIM_List_GetEntry, i, &f); if (!f) break;
        out(" [%s|%s|%lx]", f->fib_FileName, f->fib_Comment, f->fib_Protection); }
    out("\n");
}
int main(int argc, char **argv)
{
    Object *app, *win, *gauge, *ft, *ft2, *list, *lv, *g[6], *outer, *t1, *t2, *t3, *inner, *own, *img[3], *cadj, *pen, *but, *txt, *pix[4], *dir, *fam, *kid, *penw = NULL;
    static char *lines[] = { "one", "two", "three", "four", NULL };
    static UBYTE argb[4 * 64 * 16], idx[64 * 16]; static ULONG clut[4] = { 0xffffff, 0x000000, 0xff0000, 0x3366aa };
    static char names[] = "one\0two.txt\0three.txt\0"; char *p; ULONG sig = 0; LONG i, open = 0, n; BPTR f;

    DeleteFile("RAM:n.log");
    /* 20: OpenMUI behaves as MUI 5 for it; MUI 3.8 has 19 */
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 20)) && !(MUIMasterBase = OpenLibrary("muimaster.library", 11))) return 20;
    out("library %ld.%ld\n", (LONG)MUIMasterBase->lib_Version, (LONG)MUIMasterBase->lib_Revision);
    if ((f = CreateDir("RAM:d16"))) UnLock(f);
    for (p = names; *p; p += strlen(p) + 1) { char b[40]; sprintf(b, "RAM:d16/%s", p); if ((f = Open(b, MODE_NEWFILE))) Close(f); }
    for (i = 0; i < 64 * 16; i++) { argb[i * 4] = (i & 63) * 4; argb[i * 4 + 1] = 255; argb[i * 4 + 2] = 255; argb[i * 4 + 3] = 255; idx[i] = (i >> 4) & 3; }
    mcc = MUI_CreateCustomClass(NULL, MUIC_Area, NULL, 0, disp);
    menuA = strip("Left half", 1); menuB = strip("Right half", 2);
#define OWN(...) ({ ULONG tags[] = {__VA_ARGS__}; NewObjectA(mcc->mcc_Class, NULL, (struct TagItem *)tags); })
#define SMALL MUIA_Frame, MUIV_Frame_Button, MUIA_FixWidth, 160, MUIA_FixHeight, 54
    app = MO(MUIC_Application, MUIA_Application_Title, T("newattr16"), MUIA_Application_Base, T("NEWATTR16"), MUIA_Application_SingleTask, FALSE,
      MUIA_Application_Window, T(win = MO(MUIC_Window, MUIA_Window_Title, T("newattr16"), MUIA_Window_ID, 0, MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 20,
        MUIA_Window_RootObject, T(MO(MUIC_Group,
          ADD, T(MO(MUIC_Group, MUIA_Group_Horiz, TRUE,
            ADD, T(g[0] = cgroup(TRUE, -1, -1)), ADD, T(g[1] = cgroup(TRUE, 0, 0)), ADD, T(g[2] = cgroup(TRUE, 2, 2)),
            ADD, T(g[3] = cgroup(FALSE, 0, -1)), ADD, T(g[4] = cgroup(FALSE, 2, 2)), ADD, T(g[5] = cgroup(FALSE, 1, 1)), TAG_DONE)),
          ADD, T(MO(MUIC_Group, MUIA_Group_Horiz, TRUE,
            ADD, T(own = OWN(SMALL, TAG_DONE)),
            ADD, T(ctxobj = OWN(SMALL, MUIA_InputMode, MUIV_InputMode_RelVerify, A_ContextMenu, TRUE, A_ContextMenuHook, T(&ctxhook), TAG_DONE)),
            ADD, T(addobj = OWN(SMALL, A_ContextMenu, TRUE, TAG_DONE)),
            ADD, T(defobj = OWN(SMALL, A_ContextMenu, TRUE, TAG_DONE)), TAG_DONE)),
          ADD, T(MO(MUIC_Group, MUIA_Group_Horiz, TRUE,
            ADD, T(lv = MO(MUIC_Listview, MUIA_Listview_List, T(list = MO(MUIC_List, MUIA_Frame, MUIV_Frame_InputList, MUIA_List_Format, T(",,"),
                MUIA_List_SourceArray, T(lines), TAG_DONE)), TAG_DONE)),
            ADD, T(MO(MUIC_Listview, MUIA_Listview_List, T(ft = MO(MUIC_Floattext, MUIA_Frame, MUIV_Frame_ReadList, A_KeepStyles, TRUE,
                MUIA_Floattext_Text, T("\033bbold\nstill\n\033iand italic\033b\n\nlast\n\033nplain\nend"), TAG_DONE)), TAG_DONE)),
            ADD, T(MO(MUIC_Listview, MUIA_Listview_List, T(ft2 = MO(MUIC_Floattext, MUIA_Frame, MUIV_Frame_ReadList,
                MUIA_Floattext_Text, T("\033bbold\nstill\nend"), TAG_DONE)), TAG_DONE)),
            ADD, T(MO(MUIC_Listview, MUIA_Listview_List, T(dir = MO(MUIC_Dirlist, MUIA_Frame, MUIV_Frame_InputList, A_Dirlist_Pattern, T("#?.TXT"),
                A_Dirlist_ExAllType, ED_OWNER, MUIA_Dirlist_Directory, T("RAM:d16"), TAG_DONE)), TAG_DONE)),
            TAG_DONE)),
          ADD, T(gauge = MO(MUIC_Gauge, MUIA_Gauge_Horiz, TRUE, MUIA_Frame, MUIV_Frame_Gauge, MUIA_Gauge_Max, 1000000, MUIA_Gauge_InfoText, T("at %ld"), A_InfoRate, 3, TAG_DONE)),
          ADD, T(MO(MUIC_Group, MUIA_Group_Horiz, TRUE,
            ADD, T(but = MO(MUIC_Text, MUIA_Frame, MUIV_Frame_Button, MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify, MUIA_Text_Contents, T("\033cbutton"), TAG_DONE)),
            ADD, T(txt = MO(MUIC_Text, MUIA_Frame, MUIV_Frame_Text, MUIA_Text_Contents, T("\033cplain text"), TAG_DONE)),
            ADD, T(img[0] = MO(MUIC_Image, MUIA_Image_Spec, MUII_CheckMark, MUIA_Image_FontMatch, TRUE, TAG_DONE)),
            ADD, T(img[1] = MO(MUIC_Image, MUIA_Image_Spec, MUII_CheckMark, MUIA_Image_FontMatch, TRUE, A_FontMatchString, T("WWW"), TAG_DONE)),
            ADD, T(img[2] = MO(MUIC_Image, MUIA_Image_Spec, MUII_CheckMark, MUIA_Image_FontMatchWidth, TRUE, A_FontMatchString, T("i"), TAG_DONE)),
#define PIX(...) MO(C_Pixmap, MUIA_FixWidth, 64, MUIA_FixHeight, 16, A_PixWidth, 64, A_PixHeight, 16, __VA_ARGS__, TAG_DONE)
            (pix[0] = PIX(A_PixData, T(argb), A_PixFormat, 2)) ? ADD : TAG_IGNORE, T(pix[0]),
            (pix[1] = PIX(A_PixData, T(argb), A_PixFormat, 2, A_Threshold, 0xc0)) ? ADD : TAG_IGNORE, T(pix[1]),
            (pix[2] = PIX(A_PixData, T(idx), A_PixFormat, 0, A_PixCLUT, T(clut), A_CLUTSize, 4)) ? ADD : TAG_IGNORE, T(pix[2]),
            TAG_DONE)),
          ADD, T(outer = MO(MUIC_Group, MUIA_Group_Horiz, TRUE, ADD, T(t1 = MO(MUIC_Text, MUIA_Text_Contents, T("a"), TAG_DONE)),
            ADD, T(inner = MO(MUIC_Group, MUIA_Group_Horiz, TRUE, ADD, T(t2 = MO(MUIC_Text, MUIA_Text_Contents, T("b"), TAG_DONE)), TAG_DONE)),
            ADD, T(t3 = MO(MUIC_Text, MUIA_Text_Contents, T("c"), TAG_DONE)), TAG_DONE)),
          TAG_DONE)), TAG_DONE)),
      MUIA_Application_Window, T(penw = MO(MUIC_Window, MUIA_Window_Title, T("pens"), MUIA_Window_ID, 1, MUIA_Window_LeftEdge, 640, MUIA_Window_TopEdge, 20,
        MUIA_Window_RootObject, T(MO(MUIC_Group, ADD, T(cadj = MO(MUIC_Coloradjust, A_ModeID, 0, TAG_DONE)),
          ADD, T(pen = MO(MUIC_Penadjust, A_PSIMode, TRUE, TAG_DONE)), TAG_DONE)), TAG_DONE)),
      TAG_DONE);
    if (!app) { keep = FALSE; out("no application\n"); return 20; }
    out("pixmaps %s %s %s\n", pix[0] ? "yes" : "no", pix[1] ? "yes" : "no", pix[2] ? "yes" : "no");
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, MUIV_Notify_Application, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    out("drawinfo closed %lx\n", xg(win, A_DrawInfo));
    /* forwarding */
    SetAttrs(outer, A_ForwardDepth, 1, MUIA_Text_Contents, T("one level"), TAG_DONE);
    out("depth 1: %s, %s, %s\n", (char *)xg(t1, MUIA_Text_Contents), (char *)xg(t2, MUIA_Text_Contents), (char *)xg(t3, MUIA_Text_Contents));
    SetAttrs(outer, A_ForwardDepth, 0, MUIA_Text_Contents, T("none"), TAG_DONE);
    out("depth 0: %s, %s, %s\n", (char *)xg(t1, MUIA_Text_Contents), (char *)xg(t2, MUIA_Text_Contents), (char *)xg(t3, MUIA_Text_Contents));
    SetAttrs(outer, A_ForwardDepth, 2, MUIA_Text_Contents, T("two"), TAG_DONE);
    out("depth 2: %s, %s, %s\n", (char *)xg(t1, MUIA_Text_Contents), (char *)xg(t2, MUIA_Text_Contents), (char *)xg(t3, MUIA_Text_Contents));
    /* one method's notifications left out */
    tell(t1, MUIA_UserData, "userdata");
    DoMethod(t1, MUIM_Notify, MUIA_UserData, MUIV_EveryTime, t2, 3, MUIM_Set, MUIA_UserData, MUIV_TriggerValue);
    SetAttrs(t1, A_NoNotifyMethod, MUIM_Set, MUIA_UserData, 5, TAG_DONE); out("t2 userdata %ld\n", xg(t2, MUIA_UserData));
    SetAttrs(t1, MUIA_UserData, 6, TAG_DONE); out("t2 userdata %ld\n", xg(t2, MUIA_UserData));
    fam = MO(MUIC_Family, MUIA_Family_Child, T(kid = MO(MUIC_Notify, TAG_DONE)), TAG_DONE);
    out("dochildmethods %lx", DoMethod(fam, M_DoChildMethods, MUIM_Set, MUIA_UserData, 42)); out(", kid %ld\n", xg(kid, MUIA_UserData)); MUI_DisposeObject(fam);
    files("pattern", dir); out("exalltype %ld\n", xg(dir, A_Dirlist_ExAllType));
    set(dir, A_Dirlist_Pattern, T("t#?"));
    files("new pattern, not read again", dir); DoMethod(dir, MUIM_Dirlist_ReRead); files("read again", dir);
    out("rename %ld", DoMethod(dir, M_Dirlist_Rename, 0, T("tnew.txt"))); out(", missing row %ld", DoMethod(dir, M_Dirlist_Rename, 9, T("tx.txt")));
    out(", comment %ld", DoMethod(dir, M_Dirlist_SetComment, 0, T("hello"))); out(", protection %ld\n", DoMethod(dir, M_Dirlist_SetProtection, 1, 0x40));
    files("changed", dir); DoMethod(dir, MUIM_Dirlist_ReRead); files("on disk", dir);
    set(dir, A_Dirlist_Pattern, 0); DoMethod(dir, MUIM_Dirlist_ReRead); files("no pattern", dir);
    out("doubleclick %lx %lx againclick %lx %lx\n", xg(but, A_DoubleClick), xg(txt, A_DoubleClick), xg(lv, A_AgainClick), xg(list, A_AgainClick));
    tell(but, A_DoubleClick, "button doubleclick"); tell(txt, A_DoubleClick, "text doubleclick"); tell(own, A_DoubleClick, "own doubleclick");
    tell(ctxobj, A_DoubleClick, "relverify own doubleclick");
    tell(lv, A_AgainClick, "listview againclick"); tell(lv, MUIA_Listview_DoubleClick, "listview doubleclick"); tell(list, A_DoubleClick, "list area doubleclick");
    out("inforate %ld threshold %lx %lx clutsize %ld\n", xg(gauge, A_InfoRate), pix[0] ? xg(pix[0], A_Threshold) : 0, pix[1] ? xg(pix[1], A_Threshold) : 0, pix[2] ? xg(pix[2], A_CLUTSize) : 0);
    out("modeid %lx\n", xg(cadj, A_ModeID)); out("pen pages %ld\n", xg(pen, 0x80420322));
    set(win, MUIA_Window_Open, TRUE); get(win, MUIA_Window_Open, &open); out("open %ld\n", open);
    if (open)
    {
        ULONG last = 0, rgb[3] = { 0x12345678, 0x9abcdef0, 0xffffffff };
        out("drawinfo open %s\n", (n = xg(win, A_DrawInfo)) == T(_dri(win)) || n == T(_dri(own)) ? "the window's" : "another");
        lay("default", g[0]); lay("0 0", g[1]); lay("2 2", g[2]); lay("vert 0 -", g[3]); lay("vert 2 2", g[4]); lay("vert 1 1", g[5]);
        out("gauge:"); for (i = 1; i <= 13; i++) { ULONG c; set(gauge, MUIA_Gauge_Current, i); c = crc(gauge); out(" %s", c == last ? "same" : "new"); last = c; } out("\n");
        out("keepstyles:\n"); for (i = 0; ; i++) { p = NULL; DoMethod(ft, MUIM_List_GetEntry, i, &p); if (!p) break; esc(p); }
        out("without:\n"); for (i = 0; ; i++) { p = NULL; DoMethod(ft2, MUIM_List_GetEntry, i, &p); if (!p) break; esc(p); }
        out("columns:"); for (i = 0; i < 5; i++) out(" %ld", DoMethod(list, M_QueryColumnWidth, i)); out(" of %ld\n", (LONG)_mwidth(list));
        for (i = 0; i < 3; i++) out("image %ld: %ld x %ld, font %ld x %ld\n", i, (LONG)_mwidth(img[i]), (LONG)_mheight(img[i]), (LONG)_font(img[i])->tf_XSize, (LONG)_font(img[i])->tf_YSize);
        for (i = 0; i < 3; i++) if (pix[i]) { LONG x, y; char b[70]; out("pixmap %ld (window %ld,%ld)\n", i, (LONG)_mleft(pix[i]), (LONG)_mtop(pix[i]));
            for (y = 0; y < 4; y++) { LONG bg = ReadPixel(_rp(pix[i]), _mleft(pix[i]) - 1, _mtop(pix[i])); for (x = 0; x < 64; x++) b[x] = ReadPixel(_rp(pix[i]), _mleft(pix[i]) + x, _mtop(pix[i]) + y) == bg ? '.' : '#'; b[64] = 0; out("  %s\n", b); } }
        set(cadj, MUIA_Coloradjust_RGB, T(rgb)); { ULONG *r = (ULONG *)xg(cadj, MUIA_Coloradjust_RGB); out("rgb %lx %lx %lx", r[0], r[1], r[2]); }
        set(cadj, A_ModeID, 0x21000); { ULONG *r = (ULONG *)xg(cadj, MUIA_Coloradjust_RGB); out(", other mode %lx %lx %lx\n", r[0], r[1], r[2]); }
#define AT(name, o) out("at " name " %ld %ld\n", (LONG)_window(o)->LeftEdge + (_left(o) + _right(o)) / 2, (LONG)_window(o)->TopEdge + (_top(o) + _bottom(o)) / 2)
        AT("button", but); AT("text", txt); AT("own", own); AT("hook", ctxobj); AT("add", addobj); AT("default", defobj);
        out("at line2 %ld %ld\n", (LONG)_window(list)->LeftEdge + _mleft(list) + 20, (LONG)_window(list)->TopEdge + _mtop(list) + _font(list)->tf_YSize + 5);
        keep = FALSE; out("ready\n");
        while (DoMethod(app, MUIM_Application_NewInput, &sig) != (ULONG)MUIV_Application_ReturnID_Quit)
            if (sig)
            {   /* Ctrl-D: the colour and pen window */
                if ((sig = Wait(sig | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D)) & SIGBREAKF_CTRL_C) break;
                if (sig & SIGBREAKF_CTRL_D) set(penw, MUIA_Window_Open, !xg(penw, MUIA_Window_Open));
            }
    }
    MUI_DisposeObject(app); if (menuA) MUI_DisposeObject(menuA); if (menuB) MUI_DisposeObject(menuB);
    MUI_DeleteCustomClass(mcc); CloseLibrary(MUIMasterBase); out("disposed\n");
    return 0;
}
