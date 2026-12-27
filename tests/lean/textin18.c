/* textin18: what a Textinput answers for the attributes and methods few programs use (bookmarks, tabs, cursor, parsing,
 * limits, revert, word wrap, popup). Compare MUI 5's own with OpenMUI's (needs muimaster.library 20).
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o textin18 tests/lean/textin18.c
 * Writes RAM:t.log; the window stays until Ctrl-C ("stay" as argument) */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <devices/inputevent.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#define TI(x) (((TAG_USER) | ((1307 << 16) + 0x712)) + (x))
static FILE *lf; static Object *app, *win, *m, *s, *ro, *ml, *mw, *tb, *ts, *url; static int nc;
#define P(...) (fprintf(lf, __VA_ARGS__), fflush(lf))
static ULONG hf(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1")) { P("    url hook: %s\n", p ? (char *)p[0] : "-"); return 0; }
static struct Hook uh = { { NULL, NULL }, (HOOKFUNC)hf, NULL, NULL };
static ULONG cf(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1")) { nc++; return 0; }
static struct Hook ch = { { NULL, NULL }, (HOOKFUNC)cf, NULL, NULL };
static void show(const char *w, Object *o) { ULONG c = 0, p = 77, l = 77, g = 77, ww = 77; char *x; GetAttr(TI(104), o, &c); GetAttr(TI(127), o, &p); GetAttr(TI(129), o, &l); GetAttr(TI(124), o, &g); GetAttr(TI(118), o, &ww); x = (char *)c;
    fprintf(lf, "  %-22s cursor %ld lines %ld changed %ld wrap %ld told %d \"", w, p, l, g, ww, nc); if (x) for (; *x; x++) if (*x == '\n') fputc('|', lf); else if (*x == '\t') fprintf(lf, "<T>"); else fputc(*x, lf); P("\"\n"); nc = 0; }
static const struct { UBYTE id; const char *n; ULONG v; } at[] = { {108,"Blinkrate",7}, {109,"Cursorstyle",1}, {150,"CursorSize",3}, {147,"Bookmark1",4}, {148,"Bookmark2",9999}, {149,"Bookmark3",2}, {117,"DefaultPopup",1},
    {144,"HandleURLHook",0}, {132,"IsOld",1}, {102,"MaxLines",3}, {156,"MinimumWidth",50}, {155,"NoCopy",1}, {141,"PreParse",0}, {154,"ProhibitParse",1}, {112,"Quiet",1}, {153,"SuggestParse",1}, {146,"TabLen",4}, {145,"Tabs",1},
    {157,"ResetMark",1}, {158,"NoExtraSpacing",1}, {111,"TmpExtension",0}, {101,"MaxLen",20}, {103,"AutoExpand",1}, {115,"MinVersion",1} };
static void attrs(const char *w, Object *o) { unsigned i; P("%s\n", w); for (i = 0; i < sizeof at / sizeof *at; i++) { ULONG v = 0x7777, v2 = 0x7777, k, k2, nv = at[i].v; if (at[i].id == 141 || at[i].id == 111) nv = (ULONG)"\33c"; if (at[i].id == 144) nv = (ULONG)&uh;
        k = GetAttr(TI(at[i].id), o, &v); SetAttrs(o, TI(at[i].id), nv, TAG_DONE); k2 = GetAttr(TI(at[i].id), o, &v2); if (nv > 0x10000) P("  %-15s get %ld %lx, set: %ld %s\n", at[i].n, k, v, k2, v2 == nv ? "same pointer" : v2 && v2 != 0x7777 ? "a copy" : "nothing");
        else P("  %-15s get %ld %ld, set %ld: %ld %ld\n", at[i].n, k, v, nv, k2, v2); if (at[i].id == 112 || at[i].id == 155 || at[i].id == 141) SetAttrs(o, TI(at[i].id), 0, TAG_DONE); } }
static void pump(int n) { ULONG z = 0; while (n--) { DoMethod(app, MUIM_Application_NewInput, &z); if (z) SetSignal(0, z); Delay(1); } }
static void meth(Object *o, int id, const char *n) { ULONG r = DoMethod(o, TI(id)); fprintf(lf, "  %s = %ld:\n  ", n, r); show("", o); }
static ULONG xget(Object *o, ULONG a) { ULONG v = 0x7777; GetAttr(a, o, &v); return v; }
#define SA(o, ...) SetAttrs(o, __VA_ARGS__, TAG_DONE)
static void ty(Object *o, const char *t) { while (*t) DoMethod(o, TI(47), (ULONG)(UBYTE)*t++, 0); }
static void sz(const char *n, Object *o) { P("  %-16s %ld x %ld, min %ld def %ld max %ld\n", n, (LONG)_width(o), (LONG)_height(o), (LONG)_minwidth(o), (LONG)_defwidth(o), (LONG)_maxwidth(o)); }
int main(int argc, char **argv)
{
    BPTR f; ULONG z = 0;
    lf = fopen("RAM:t.log", "w"); if (!lf) return 20;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 20))) { P("no 20\n"); return 20; }
    P("muimaster %d.%d\n", MUIMasterBase->lib_Version, MUIMasterBase->lib_Revision);
    if ((f = Open("RAM:ti.txt", MODE_NEWFILE))) { Write(f, "FILE\nTEXT", 9); Close(f); }
    app = ApplicationObject, MUIA_Application_Base, "TI18", MUIA_Application_Title, "textin18", SubWindow, win = WindowObject, MUIA_Window_Title, "textin18", MUIA_Window_ID, 0, WindowContents, VGroup,
        Child, m = MUI_NewObject("Textinput.mcc", StringFrame, TI(100), 1, TI(104), "one two\nthree\nfour", MUIA_FixHeightTxt, "\n\n\n", TAG_DONE),
        Child, s = MUI_NewObject("Textinput.mcc", StringFrame, TI(104), "single", TAG_DONE),
        Child, ro = MUI_NewObject("Textinput.mcc", TextFrame, TI(136), 1, TI(104), "see http://example.com/x now \33bbold", TI(144), &uh, TAG_DONE),
        Child, ml = MUI_NewObject("Textinput.mcc", StringFrame, TI(100), 1, TI(102), 3, TI(104), "a\nb", TAG_DONE),
        Child, HGroup, Child, mw = MUI_NewObject("Textinput.mcc", StringFrame, TI(156), 200, TI(104), "mw", TAG_DONE), Child, MUI_NewObject("Textinput.mcc", StringFrame, TAG_DONE), End,
        Child, tb = MUI_NewObject("Textinput.mcc", StringFrame, TI(100), 1, TI(145), 1, TI(146), 4, TI(104), "a\tb", TAG_DONE),
        Child, ts = MUI_NewObject("Textinput.mcc", StringFrame, TI(100), 1, TI(145), 3, TI(146), 4, TI(104), "a\tb\n\tc", TAG_DONE),
        Child, url = MUI_NewObject("Textinput.mcc", StringFrame, TI(141), "\33c", TI(153), 1, TI(104), "http://a.b/", TAG_DONE),
        End, End, End;
    if (!app) { P("no app\n"); return 20; }
    P("made with: MaxLines %ld, MinimumWidth %ld, Tabs %ld %ld, TabLen %ld %ld\n", xget(ml, TI(102)), xget(mw, TI(156)), xget(tb, TI(145)), xget(ts, TI(145)), xget(tb, TI(146)), xget(ts, TI(146)));
    show("tabs spaces", tb); show("tabs tabs", ts);
    SA(win, MUIA_Window_Open, TRUE); pump(5); if (!xget(win, MUIA_Window_Open)) P("NOT OPEN\n");
    P("sizes\n"); sz("multi", m); sz("single", s); sz("noinput", ro); sz("maxlines 3", ml); sz("minimum 200", mw); sz("preparse", url);
    DoMethod(m, MUIM_Notify, TI(104), MUIV_EveryTime, app, 2, MUIM_CallHook, &ch); DoMethod(s, MUIM_Notify, TI(104), MUIV_EveryTime, app, 2, MUIM_CallHook, &ch);
    P("bookmarks\n"); SA(m, TI(127), 5); meth(m, 60, "SetBookmark1"); P("  Bookmark1 %ld\n", xget(m, TI(147))); SA(m, TI(127), 0); meth(m, 63, "GotoBookmark1"); meth(m, 64, "GotoBookmark2 (unset)"); P("  Bookmark2 %ld\n", xget(m, TI(148)));
    SA(m, TI(148), 11); SA(m, TI(127), 0); ty(m, "XY"); P("  typed 2 before: %ld %ld\n", xget(m, TI(147)), xget(m, TI(148))); meth(m, 64, "GotoBookmark2"); SA(m, TI(149), 500); meth(m, 65, "GotoBookmark3 (500)");
    SA(m, TI(104), "short"); P("  new contents: %ld %ld %ld\n", xget(m, TI(147)), xget(m, TI(148)), xget(m, TI(149)));
    P("revert\n"); show("before", m); ty(m, "abc"); meth(m, 8, "DoRevert multi"); SA(s, TI(104), "start"); ty(s, "xyz"); meth(s, 8, "DoRevert single"); ty(s, "q"); DoMethod(s, TI(20), xget(s, TI(104))); ty(s, "r"); meth(s, 8, "DoRevert acknowledged");
    P("wrap\n"); SA(m, TI(104), "x"); meth(m, 19, "DoToggleWordwrap"); meth(m, 19, "DoToggleWordwrap"); meth(s, 19, "on a single line");
    P("tab\n"); SA(m, TI(104), "ab"); meth(m, 58, "DoTab"); SA(m, TI(104), ""); ty(m, "a\tb"); show("tab typed", m); SA(tb, TI(104), "abc"); meth(tb, 58, "DoTab spaces/4"); ty(tb, "\tq"); show("tab typed", tb); SA(ts, TI(104), "abc"); meth(ts, 58, "DoTab tabs/4"); ty(ts, "\tq"); show("tab typed", ts); SA(s, TI(104), "s"); meth(s, 58, "DoTab single");
    P("lines\n"); SA(ml, TI(104), "1\n2"); ty(ml, "\n3"); show("3 typed", ml); ty(ml, "\n4"); show("4 typed", ml); SA(ml, TI(104), "1\n2\n3\n4\n5"); show("5 set", ml);
    P("quiet\n"); nc = 0; SA(m, TI(112), 1); ty(m, "Q"); show("typed quiet", m); SA(m, TI(112), 0); show("quiet off", m);
    P("nocopy\n"); SA(s, TI(104), "secret"); SA(s, TI(155), 1); SA(s, TI(133), 1, TI(134), 3); P("  marks %ld %ld\n", xget(s, TI(133)), xget(s, TI(134))); meth(s, 13, "DoCopy"); SA(s, TI(155), 0);
    P("double click\n"); SA(s, TI(104), "alpha beta gamma"); { ULONG r; int c; for (c = 1; c < 6; c++) { r = DoMethod(s, TI(42), 7, 0, c); P("  cnt %d = %ld: marks %ld %ld cursor %ld\n", c, r, xget(s, TI(133)), xget(s, TI(134)), xget(s, TI(127))); } }
    P("url\n"); P("  HandleURL noinput = %ld\n", DoMethod(ro, TI(48), "http://example.com/x")); P("  HandleURL edit = %ld\n", DoMethod(s, TI(48), "http://example.com/y"));
    P("translate\n"); { struct InputEvent ie; char b[16] = "z"; ULONG len = 1, r; memset(&ie, 0, sizeof ie); ie.ie_Class = IECLASS_RAWKEY; ie.ie_Code = 0x20; r = DoMethod(s, TI(21), &ie, b, &len); P("  = %ld, \"%s\" %ld\n", r, b, len); }
    attrs("attributes, multi", m); attrs("attributes, single", s);
    P("ready\n");
    if (argc > 1) while (DoMethod(app, MUIM_Application_NewInput, &z) != (ULONG)MUIV_Application_ReturnID_Quit) if (z && ((z = Wait(z | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    MUI_DisposeObject(app); P("disposed\n"); CloseLibrary(MUIMasterBase); return 0;
}
