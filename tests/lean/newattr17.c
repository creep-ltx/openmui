/* newattr17: MUI 5's list line heights, MUIA_DoubleBuffer, MUIA_Floating and MUIM_DragEvent (1.3b6), the same
 * program for MUI 5 and OpenMUI. Prints what they answer and the order objects are laid out and drawn in (also in
 * RAM:n.log); then the window stays until Ctrl-C: drag the "drag" box (its DragEvents are told). Ctrl-D: redraws.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o newattr17 tests/lean/newattr17.c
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
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <intuition/classusr.h>
#define A_LineHeight 0x80425880
#define A_AutoLineHeight 0x8042bc08
#define A_DoubleBuffer 0x8042a9c7
#define A_Floating 0x80429753
#define M_DragEvent 0x8042b774
#define M_Layout 0x8042845b
#define MO(name, ...) \
    ({ ULONG tags[] = {__VA_ARGS__}; MUI_NewObjectA(name, (struct TagItem *)tags); })
#define T(a) (ULONG)(a)
#define ADD MUIA_Group_Child
struct Library *MUIMasterBase;
ULONG __stack = 65536;
static FILE *logf;
static BOOL keep = TRUE, quiet;
static void out(const char *f, ...)
{
    va_list a; int n = 100;
    if (quiet) return;
    while (!logf && !(logf = fopen("RAM:n.log", "a")) && --n) Delay(1);
    va_start(a, f); vprintf(f, a); va_end(a);
    if (!logf) return;
    va_start(a, f); vfprintf(logf, f, a); va_end(a);
    if (!keep) { fclose(logf); logf = NULL; }
}
static ULONG xg(Object *o, ULONG a) { ULONG v = 0x12345678; get(o, a, &v); return v; }
/* an object that says when it is laid out and drawn: its name, colour and size */
struct D { const char *name; LONG pen, w, h, drags; };
static struct MUI_CustomClass *mcc;
#define Q_Name 0xfecd0001
#define Q_Pen 0xfecd0002
#define Q_W 0xfecd0003
#define Q_H 0xfecd0004
static ULONG disp(struct IClass *cl __asm("a0"), Object *obj __asm("a2"), Msg msg __asm("a1"))
{
    struct D *d; ULONG *p = (ULONG *)msg;
    if (msg->MethodID == OM_NEW)
    {
        struct TagItem *t = ((struct opSet *)msg)->ops_AttrList;
        if (!(obj = (Object *)DoSuperMethodA(cl, obj, msg))) return 0;
        d = INST_DATA(cl, obj); d->name = (char *)GetTagData(Q_Name, T("?"), t); d->pen = GetTagData(Q_Pen, 1, t);
        d->w = GetTagData(Q_W, 60, t); d->h = GetTagData(Q_H, 12, t); return (ULONG)obj;
    }
    d = INST_DATA(cl, obj);
    switch (msg->MethodID)
    {
    case MUIM_AskMinMax:
    {
        struct MUI_MinMax *m; DoSuperMethodA(cl, obj, msg); m = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
        m->MinWidth += d->w; m->DefWidth += d->w; m->MaxWidth += d->w; m->MinHeight += d->h; m->DefHeight += d->h; m->MaxHeight += d->h;
        return 0;
    }
    case M_Layout:
        out("  layout %s %ld,%ld %ldx%ld\n", d->name, (LONG)_left(obj), (LONG)_top(obj), (LONG)_width(obj), (LONG)_height(obj));
        break;
    case MUIM_Draw:
    {
        struct RastPort *rp;
        DoSuperMethodA(cl, obj, msg); rp = _rp(obj);
        out("  draw %s flags %lx at %ld,%ld, %s\n", d->name, ((struct MUIP_Draw *)msg)->flags & 7, (LONG)_mleft(obj), (LONG)_mtop(obj),
            rp == _window(obj)->RPort ? "window" : "buffer");
        SetAPen(rp, d->pen); RectFill(rp, _mleft(obj), _mtop(obj), _mright(obj), _mbottom(obj));
        SetAPen(rp, 0); Move(rp, _mleft(obj), _mtop(obj)); Draw(rp, _mright(obj), _mbottom(obj));
        return 0;
    }
    case M_DragEvent:
        if (d->drags++ < 6 || ((struct IntuiMessage *)p[4])->Class != IDCMP_MOUSEMOVE)
            out("dragevent %ld: window %s obj %s image %s class %lx key %ld pointer %lx flags %lx\n", d->drags, p[1] ? (p[1] == T(_window(obj)) ? "ours" : "other") : "none",
                p[2] ? (OCLASS((Object *)p[2]) == cl ? ((struct D *)INST_DATA(cl, (Object *)p[2]))->name : "another") : "none", p[3] ? "yes" : "no",
                ((struct IntuiMessage *)p[4])->Class, p[5], p[6], p[7]);
        break;
    case MUIM_DragQuery: return !strcmp(d->name, "drop") ? MUIV_DragQuery_Accept : MUIV_DragQuery_Refuse;
    case MUIM_DragDrop: out("dropped on %s\n", d->name); return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}
#define OWN(n, ...) ({ ULONG tags[] = {Q_Name, T(n), __VA_ARGS__}; NewObjectA(mcc->mcc_Class, NULL, (struct TagItem *)tags); })
static void rows(const char *name, Object *l)
{
    struct MUI_List_TestPos_Result r; LONG y, last = -2, n = 0;
    out("%s: line height %ld, visible %ld, rows at", name, xg(l, A_LineHeight), xg(l, MUIA_List_Visible));
    for (y = _mtop(l); y <= _mbottom(l) && n < 6; y++)
    { r.entry = -1; DoMethod(l, MUIM_List_TestPos, _mleft(l) + 4, y, &r); if (r.entry != last) { out(" %ld:%ld", (LONG)r.entry, y - _mtop(l)); last = r.entry; n++; } }
    out("\n");
}
int main(void)
{
    Object *app, *win, *l[4], *db, *g, *fl; static char *lines[] = { "one", "two", "three", "four", NULL }, *tall[] = { "one", "two\nlines", "three", NULL };
    ULONG sig = 0, i;
    DeleteFile("RAM:n.log");
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 20))) return 20;
    out("library %ld.%ld\n", (LONG)MUIMasterBase->lib_Version, (LONG)MUIMasterBase->lib_Revision);
    mcc = MUI_CreateCustomClass(NULL, MUIC_Area, NULL, sizeof(struct D), disp);
#define LIST(src, ...) MO(MUIC_List, MUIA_Frame, MUIV_Frame_InputList, MUIA_List_SourceArray, T(src), __VA_ARGS__, TAG_DONE)
#define LV(o) MO(MUIC_Listview, MUIA_Listview_List, T(o), TAG_DONE)
    app = MO(MUIC_Application, MUIA_Application_Title, T("newattr17"), MUIA_Application_Base, T("NEWATTR17"), MUIA_Application_SingleTask, FALSE,
      MUIA_Application_Window, T(win = MO(MUIC_Window, MUIA_Window_Title, T("newattr17"), MUIA_Window_ID, 0, MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 20,
        MUIA_Window_RootObject, T(MO(MUIC_Group,
          ADD, T(MO(MUIC_Group, MUIA_Group_Horiz, TRUE,
            ADD, T(LV(l[0] = LIST(lines, TAG_IGNORE, 0))), ADD, T(LV(l[1] = LIST(lines, A_LineHeight, 20))),
            ADD, T(LV(l[2] = LIST(tall, A_AutoLineHeight, TRUE))), ADD, T(LV(l[3] = LIST(tall, TAG_IGNORE, 0))), TAG_DONE)),
          ADD, T(MO(MUIC_Group, MUIA_Group_Horiz, TRUE,
            ADD, T(db = OWN("buffered", Q_Pen, 3, A_DoubleBuffer, TRUE, MUIA_Frame, MUIV_Frame_Text, TAG_DONE)),
            ADD, T(OWN("drag", Q_Pen, 1, MUIA_Draggable, TRUE, MUIA_InputMode, MUIV_InputMode_RelVerify, MUIA_Frame, MUIV_Frame_Button, TAG_DONE)),
            ADD, T(OWN("drop", Q_Pen, 2, MUIA_Dropable, TRUE, MUIA_Frame, MUIV_Frame_Text, TAG_DONE)), TAG_DONE)),
          ADD, T(g = MO(MUIC_Group, MUIA_Group_Horiz, TRUE, MUIA_Frame, MUIV_Frame_Group,
            ADD, T(OWN("first", Q_Pen, 1, TAG_DONE)), ADD, T(fl = OWN("floating", Q_Pen, 3, Q_W, 40, Q_H, 20, A_Floating, TRUE, TAG_DONE)),
            ADD, T(OWN("last", Q_Pen, 2, TAG_DONE)), TAG_DONE)),
          TAG_DONE)), TAG_DONE)), TAG_DONE);
    if (!app) { keep = FALSE; out("no application\n"); return 20; }
    out("floating %lx, doublebuffer %lx; lineheight %ld\n", xg(fl, A_Floating), xg(db, A_DoubleBuffer), xg(l[0], A_LineHeight));
    out("open:\n"); set(win, MUIA_Window_Open, TRUE);
    if (xg(win, MUIA_Window_Open) == 1)
    {
        ULONG c = 0; LONG x, y;
        rows("plain", l[0]); rows("20 in OM_NEW", l[1]); rows("auto", l[2]); rows("tall, not auto", l[3]);
        quiet = TRUE; set(l[0], A_LineHeight, 16); quiet = FALSE; rows("set 16", l[0]);
        quiet = TRUE; set(l[0], A_LineHeight, 3); quiet = FALSE; rows("set 3", l[0]);
        quiet = TRUE; set(l[0], A_LineHeight, 0); quiet = FALSE; rows("set 0", l[0]);
        out("group %ld,%ld %ldx%ld\n", (LONG)_mleft(g), (LONG)_mtop(g), (LONG)_mwidth(g), (LONG)_mheight(g));
        out("redraw buffered, object then update:\n"); MUI_Redraw(db, MADF_DRAWOBJECT); MUI_Redraw(db, MADF_DRAWUPDATE);
        for (y = _mtop(db); y <= _mbottom(db); y += 2) for (x = _mleft(db); x <= _mright(db); x += 2) c += ReadPixel(_window(db)->RPort, x, y) == 3;
        out("pixels of its colour %ld of %ld\n", c, (LONG)_mwidth(db) * _mheight(db));
        out("redraw group:\n"); MUI_Redraw(g, MADF_DRAWOBJECT);
        for (i = 0; i < 2; i++) { struct List *cl = (struct List *)xg((Object *)xg(db, MUIA_Parent), MUIA_Group_ChildList); Object *st = (Object *)cl->lh_Head, *o; LONG n = 0;
            while ((o = NextObject(&st))) if (n++ == 1 + i) out("at %s %ld %ld\n", i ? "drop" : "drag", (LONG)_window(o)->LeftEdge + (_left(o) + _right(o)) / 2, (LONG)_window(o)->TopEdge + (_top(o) + _bottom(o)) / 2); }
        keep = FALSE; out("ready\n");
        while (DoMethod(app, MUIM_Application_NewInput, &sig) != (ULONG)MUIV_Application_ReturnID_Quit)
            if (sig)
            {
                if ((sig = Wait(sig | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D)) & SIGBREAKF_CTRL_C) break;
                if (sig & SIGBREAKF_CTRL_D) MUI_Redraw(g, MADF_DRAWOBJECT);
            }
    }
    MUI_DisposeObject(app); MUI_DeleteCustomClass(mcc); CloseLibrary(MUIMasterBase); out("disposed\n");
    return 0;
}
