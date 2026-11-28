/* auditprobe CASE: one case of the 2026-11-27 code audit's fixes (docs/lean/audit-2026-11-27.md),
 * run on OpenMUI and on MUI 3.8 / MUI 5 for the expected behaviour. Run it under
 * "memtally guard" to see overruns of the library's own blocks (reported through wasabi debug).
 * The case is the argument or, under memtally (no arguments), ENV:auditcase.
 * Prints "CASE: ..." lines; never needs input.
 *   bodychunk  a 320 x 4 Bodychunk, 8 planes + mask, ByteRun1, in an open window (#2)
 *   radio      RadioObject without MUIA_Radio_Entries: must return NULL (#3)
 *   screen     with a screen mode in the settings, the application's screen is closed (#4)
 *   request40  MUI_Request with 40 labels (answered by keys from outside) (#5)
 *   popwin     a window with an open Popobject removed and disposed: its popup goes too (#18)
 *   cfgwin     opens its settings in the prefs program and quits (the runner saves there) (#7)
 *   listquiet  List Select / Exchange while quiet show the same as without quiet (#8)
 *   listsort   sorted inserts that widen a column or are already in order draw like a fresh list (#9)
 *   ctxoff     context menu taken away while the window is closed, reopened (#12)
 *   pages      page group: ShowMe off/on of an inactive page, a page removed before the active one (#10)
 *   volumes    a Volumelist shown for 3 s (#11)
 *   cfgswap    OpenMUI only: the application's settings replaced 20 times, memory (#14)
 *   dtpic      a Dtpic with state images: chip RAM while shown (#15, #95)
 *   frame0     rounded frame specs with width 0 (#16)
 *   dragclose  a window closed while a drag from it is on, three rounds: memory (#17)
 *   popscreen  a Popscreen opened and closed with its first screen chosen (#19)
 *   round      rounded Button/Text frames from the settings, for a grab (#16, #26)
 *   input      signal input handlers under MUIM_Application_Input and NewInput (#28)
 *   cx         a MUI program in a NewInput loop for Exchange to Hide, Show and Remove (#29, #30)
 *   listscroll a list scrolled up one row against the same drawn whole (#36)
 *   listdims   rows a relayout measures, before and after one event the list handled (#76)
 *   numwidth   Slider and Numericbutton widths for five ranges, open time (#40, #77)
 *   menucheck  a menu check item set to its own state 2000 times: time (#78)
 *   ctxtrap    RMBTRAP over an object with a context menu, pointer moved by the runner (#82)
 *   listclear  a scrolled list with an active row cleared, against an empty one (#87)
 *   winpos     a window with an ID moved; a new application opens it there again (#68)
 *   dirlist    a Dirlist given its directory while shown, against one made with it (#81)
 *   gauge      Divide 10, Current 500, then unrelated sets: Current must stay 50 (#22)
 * Build: m68k-amigaos-gcc -Os -m68000 -noixemul -s -I<build>/SDK/include -o auditprobe auditprobe.c -lamiga */
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <intuition/intuitionbase.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <string.h>

#ifndef IPTR
#define IPTR ULONG
#endif
struct Library *MUIMasterBase;

static Object *app_with_tags(Object *contents, Object **win, ULONG tag, ULONG val)
{
    return ApplicationObject, MUIA_Application_Title, (IPTR)"AuditProbe",
        MUIA_Application_Base, (IPTR)"AUDITPROBE",
        SubWindow, (IPTR)(*win = WindowObject, MUIA_Window_Title, (IPTR)"AuditProbe",
            tag, val, WindowContents, (IPTR)contents, End), End;
}

static Object *app_with(Object *contents, Object **win)
{
    return ApplicationObject, MUIA_Application_Title, (IPTR)"AuditProbe",
        MUIA_Application_Base, (IPTR)"AUDITPROBE",
        SubWindow, (IPTR)(*win = WindowObject, MUIA_Window_Title, (IPTR)"AuditProbe",
            WindowContents, (IPTR)contents, End), End;
}

static int open_close(Object *app, Object *win)
{
    IPTR open = 0;
    char v[4];
    set(win, MUIA_Window_Open, TRUE);
    get(win, MUIA_Window_Open, &open);
    /* ENV:auditgrab: 3 s for a grab from outside */
    Delay(GetVar("auditgrab", v, sizeof(v), 0) > 0 ? 150 : 10);
    set(win, MUIA_Window_Open, FALSE);
    return (int)open;
}

/* ByteRun1: every row is 40 bytes per plane x 9 planes = 360 bytes, as
 * runs of 128, 128 and 104 repeated bytes */
static UBYTE body[4 * 6];

static void case_bodychunk(void)
{
    Object *app, *win, *bc;
    int i;
    for (i = 0; i < 4; i++) {
        UBYTE *r = body + i * 6;
        r[0] = (UBYTE)-127; r[1] = 0x55;
        r[2] = (UBYTE)-127; r[3] = 0xAA;
        r[4] = (UBYTE)-103; r[5] = 0x0F;
    }
    bc = BodychunkObject,
        MUIA_Bitmap_Width, 320, MUIA_Bitmap_Height, 4,
        MUIA_FixWidth, 320, MUIA_FixHeight, 4,
        MUIA_Bodychunk_Depth, 8, MUIA_Bodychunk_Masking, 1,
        MUIA_Bodychunk_Compression, 1, MUIA_Bodychunk_Body, (IPTR)body,
        End;
    if (!bc) { printf("bodychunk: no object\n"); return; }
    app = app_with(VGroup, Child, (IPTR)bc, End, &win);
    if (!app) { printf("bodychunk: no application\n"); return; }
    printf("bodychunk: window %s\n", open_close(app, win) ? "opened" : "did not open");
    MUI_DisposeObject(app);
    printf("bodychunk: done\n");
}

static const char *none[] = { NULL };

static void case_radio(void)
{
    Object *r = RadioObject, End;
    printf("radio without entries: %s\n", r ? "an object" : "NULL");
    if (r) MUI_DisposeObject(r);
    r = RadioObject, MUIA_Radio_Entries, (IPTR)none, End;
    printf("radio with no entries: %s\n", r ? "an object" : "NULL");
    if (r) MUI_DisposeObject(r);
}

static void case_gauge(void)
{
    Object *g = GaugeObject, MUIA_Gauge_Max, 100, MUIA_Gauge_Divide, 10,
        MUIA_Gauge_Current, 500, End;
    IPTR cur = 0;
    if (!g) { printf("gauge: no object\n"); return; }
    get(g, MUIA_Gauge_Current, &cur);
    printf("gauge: after new %ld\n", (long)cur);
    set(g, MUIA_Gauge_InfoText, (IPTR)"x");
    get(g, MUIA_Gauge_Current, &cur);
    printf("gauge: after InfoText %ld\n", (long)cur);
    set(g, MUIA_Gauge_Max, 100);
    get(g, MUIA_Gauge_Current, &cur);
    printf("gauge: after Max %ld\n", (long)cur);
    set(g, MUIA_Gauge_Current, 300);
    get(g, MUIA_Gauge_Current, &cur);
    printf("gauge: after Current 300 %ld\n", (long)cur);
    MUI_DisposeObject(g);
}

static void gauge_get(Object *g, const char *what)
{
    IPTR cur = 0;
    get(g, MUIA_Gauge_Current, &cur);
    printf("gauge2: %s %ld\n", what, (long)cur);
}

/* how Current, Divide and Max combine, for MUI 3.8 / MUI 5 to answer */
static void case_gauge2(void)
{
    Object *g;
    if (!(g = GaugeObject, MUIA_Gauge_Max, 100, MUIA_Gauge_Divide, 10,
        MUIA_Gauge_Current, 50, End)) return;
    gauge_get(g, "new Max 100 Divide 10 Current 50:");
    set(g, MUIA_Gauge_Current, 2000);
    gauge_get(g, "set Current 2000:");
    set(g, MUIA_Gauge_Current, 300);
    gauge_get(g, "set Current 300:");
    set(g, MUIA_Gauge_InfoText, (IPTR)"y");
    gauge_get(g, "set InfoText:");
    set(g, MUIA_Gauge_Divide, 5);
    gauge_get(g, "set Divide 5:");
    set(g, MUIA_Gauge_Current, 300);
    gauge_get(g, "set Current 300 again:");
    SetAttrs(g, MUIA_Gauge_Current, 400, MUIA_Gauge_Divide, 2, TAG_DONE);
    gauge_get(g, "set Current 400 then Divide 2:");
    SetAttrs(g, MUIA_Gauge_Divide, 4, MUIA_Gauge_Current, 200, TAG_DONE);
    gauge_get(g, "set Divide 4 then Current 200:");
    set(g, MUIA_Gauge_Max, 10);
    gauge_get(g, "set Max 10:");
    MUI_DisposeObject(g);
    if (!(g = GaugeObject, MUIA_Gauge_Current, 50, MUIA_Gauge_Divide, 10,
        MUIA_Gauge_Max, 100, End)) return;
    gauge_get(g, "new Current 50 Divide 10 Max 100:");
    MUI_DisposeObject(g);
    if (!(g = GaugeObject, MUIA_Gauge_Divide, 10, MUIA_Gauge_Current, 500, End)) return;
    gauge_get(g, "new Divide 10 Current 500 (Max default):");
    MUI_DisposeObject(g);
}

static int screens(void)
{
    struct Screen *scr;
    ULONG lock = LockIBase(0);
    int n = 0;
    for (scr = IntuitionBase->FirstScreen; scr; scr = scr->NextScreen) n++;
    UnlockIBase(lock);
    return n;
}

/* with a screen mode in ENV:OpenMUI/global.prefs (MUICFG_Screen_Mode_ID):
 * the application's own screen must be gone after its dispose (#4) */
static void case_screen(void)
{
    Object *app, *win;
    ULONG chip = AvailMem(MEMF_CHIP);
    int before = screens();
    app = app_with(VGroup, Child, (IPTR)SimpleButton((IPTR)"Button"), End, &win);
    if (!app) { printf("screen: no application\n"); return; }
    printf("screen: window %s, screens %d -> %d\n",
        open_close(app, win) ? "opened" : "did not open", before, screens());
    MUI_DisposeObject(app);
    printf("screen: after dispose screens %d, chip %ld bytes less\n", screens(),
        (long)(chip - AvailMem(MEMF_CHIP)));
}

/* MUI_Request with 40 labels: at most 32 buttons, no stack damage (#5);
 * the runner answers it with keys */
static void case_request40(void)
{
    Object *app, *win;
    static char labels[64 * 4];
    char *p = labels, nv[8];
    LONG r, n = 40;
    int i;
    /* ENV:auditn: another number of labels (up to 64) */
    if (GetVar("auditn", nv, sizeof(nv), 0) > 0) { StrToLong(nv, &n); if (n < 1 || n > 64) n = 40; }
    for (i = 0; i < n; i++) { if (i) *p++ = '|'; *p++ = 'A' + (i % 26); *p++ = '0' + i / 26; }
    *p = 0;
    app = app_with(VGroup, Child, (IPTR)SimpleButton((IPTR)"Button"), End, &win);
    if (!app) { printf("request40: no application\n"); return; }
    r = MUI_Request(app, NULL, 0, (char *)"Req40", labels, (char *)"forty buttons", NULL);
    printf("request40: %ld labels, returned %ld\n", (long)n, (long)r);
    MUI_DisposeObject(app);
    printf("request40: done\n");
}

static int app_windows(Object *app)
{
    struct List *l = NULL;
    struct Node *n;
    int k = 0;
    get(app, MUIA_Application_WindowList, &l);
    if (!l) return -1;
    for (n = l->lh_Head; n->ln_Succ; n = n->ln_Succ) k++;
    return k;
}

/* a Popobject whose popup was opened, in a window that is removed and
 * disposed while the application lives: the popup window must go too (#18) */
static void case_popwin(void)
{
    Object *app, *win, *w2, *pop;
    app = app_with(VGroup, Child, (IPTR)SimpleButton((IPTR)"Main"), End, &win);
    if (!app) { printf("popwin: no application\n"); return; }
    w2 = WindowObject, MUIA_Window_Title, (IPTR)"PopWin",
        WindowContents, (IPTR)(VGroup,
            Child, (IPTR)(pop = PopobjectObject,
                MUIA_Popstring_String, (IPTR)(StringObject, StringFrame, End),
                MUIA_Popstring_Button, (IPTR)PopButton(MUII_PopUp),
                MUIA_Popobject_Object, (IPTR)(ListviewObject,
                    MUIA_Listview_List, (IPTR)(ListObject, InputListFrame, End), End),
                End),
            End), End;
    if (!w2) { printf("popwin: no window\n"); MUI_DisposeObject(app); return; }
    DoMethod(app, OM_ADDMEMBER, (IPTR)w2);
    printf("popwin: windows %d\n", app_windows(app));
    set(win, MUIA_Window_Open, TRUE);
    set(w2, MUIA_Window_Open, TRUE);
    DoMethod(pop, MUIM_Popstring_Open);
    Delay(20);
    printf("popwin: popup opened, windows %d\n", app_windows(app));
    set(w2, MUIA_Window_Open, FALSE);
    DoMethod(app, OM_REMMEMBER, (IPTR)w2);
    MUI_DisposeObject(w2);
    printf("popwin: window disposed, windows %d\n", app_windows(app));
    Delay(20);
    MUI_DisposeObject(app);
    printf("popwin: done\n");
}

/* open this program's settings in the prefs program, then quit at once:
 * the runner presses Save there afterwards (#7) */
static void case_cfgwin(void)
{
    Object *app, *win;
    app = app_with(VGroup, Child, (IPTR)SimpleButton((IPTR)"Button"), End, &win);
    if (!app) { printf("cfgwin: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    DoMethod(app, MUIM_Application_OpenConfigWindow, 0);
    Delay(150);
    MUI_DisposeObject(app);
    /* fill the free memory with 0xDB, so that a later use of the freed
     * application reads 0xDBDBDBDB */
    {
        struct blk { struct blk *next; ULONG size; } *head = NULL, *b;
        ULONG sz;
        Forbid();
        while ((sz = AvailMem(MEMF_ANY | MEMF_LARGEST)) >= 64) {
            if (sz > 65536) sz = 65536;
            if (!(b = AllocMem(sz, MEMF_ANY))) break;
            memset(b, 0xDB, sz);
            b->next = head; b->size = sz; head = b;
        }
        while ((b = head)) { head = b->next; sz = b->size; memset(b, 0xDB, 8); FreeMem(b, sz); }
        Permit();
    }
    printf("cfgwin: application gone, free memory filled\n");
}

static const char *rows20[] = { "one", "two", "three", "four", "five", "six",
    "seven", "eight", "nine", "ten", "eleven", "twelve", NULL };

/* a checksum of what obj shows: its pixels through ReadPixel */
static ULONG area_sum(Object *o)
{
    struct RastPort *rp = _rp(o);
    ULONG sum = 0;
    WORD x, y;
    for (y = _mtop(o); y <= _mbottom(o); y++)
        for (x = _mleft(o); x <= _mright(o); x += 2)
            sum = sum * 31 + ReadPixel(rp, x, y) + 1;
    return sum;
}

/* one list window: rows inserted and row 3 selected, while quiet or not;
 * then exchange rows 0 and 5 the same way (#8). Returns the list's pixels. */
static ULONG listquiet_run(int quiet, int what)
{
    Object *app, *win, *list;
    ULONG sum = 0;
    app = app_with(VGroup, Child, (IPTR)(ListviewObject, MUIA_Listview_List,
        (IPTR)(list = ListObject, InputListFrame, MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
            MUIA_List_DestructHook, MUIV_List_DestructHook_String, End),
        MUIA_Listview_MultiSelect, MUIV_Listview_MultiSelect_Default, End), End, &win);
    if (!app) return 0;
    set(win, MUIA_Window_Open, TRUE);
    DoMethod(list, MUIM_List_Insert, (IPTR)rows20, 3, MUIV_List_Insert_Bottom);
    if (quiet) set(list, MUIA_List_Quiet, TRUE);
    DoMethod(list, MUIM_List_Clear);
    DoMethod(list, MUIM_List_Insert, (IPTR)rows20, -1, MUIV_List_Insert_Bottom);
    if (what == 0)
        DoMethod(list, MUIM_List_Select, 3, MUIV_List_Select_On, NULL);
    else
        DoMethod(list, MUIM_List_Exchange, 0, 5);
    if (quiet) set(list, MUIA_List_Quiet, FALSE);
    Delay(5);
    sum = area_sum(list);
    MUI_DisposeObject(app);
    return sum;
}

static void case_listquiet(void)
{
    ULONG a = listquiet_run(0, 0), b = listquiet_run(1, 0);
    ULONG c = listquiet_run(0, 1), d = listquiet_run(1, 1);
    printf("listquiet: select %s (%08lx %08lx), exchange %s (%08lx %08lx)\n",
        a == b ? "same" : "DIFFERENT", a, b, c == d ? "same" : "DIFFERENT", c, d);
}

/* two columns: the entry, then "|end" */
static LONG disp_func(struct Hook *h, char **array, char *entry)
{
    static char end[] = "end";
    if (!entry) { array[0] = "Name"; array[1] = "Tail"; return 0; }
    array[0] = entry;
    array[1] = end;
    return 0;
}
static struct Hook disp_hook = { {NULL, NULL}, (HOOKFUNC)HookEntry, (HOOKFUNC)disp_func, NULL };

static const char *sort3[] = { "bb", "dd", "ff", NULL };
static const char *sortall_a[] = { "a_much_longer_entry", "bb", "dd", "ff", NULL };
static const char *sortall_b[] = { "bb", "dd", "ff", "gg", "hh", NULL };
static const char *sort_gh[] = { "gg", "hh", NULL };

/* what = 0: a sorted single insert that widens the first column;
 * 1: two sorted rows already in order at the end; ref: the final rows
 * inserted at once (#9) */
static ULONG listsort_run(int what, int ref)
{
    Object *app, *win, *list;
    ULONG sum;
    app = app_with_tags(VGroup, Child, (IPTR)(ListviewObject, MUIA_Listview_List,
        (IPTR)(list = ListObject, InputListFrame, MUIA_List_Format, (IPTR)"BAR,",
            MUIA_List_DisplayHook, (IPTR)&disp_hook, End), End),
        End, &win, MUIA_Window_Width, 300);
    if (!app) return 0;
    set(win, MUIA_Window_Open, TRUE);
    if (ref)
        DoMethod(list, MUIM_List_Insert, (IPTR)(what ? sortall_b : sortall_a), -1, MUIV_List_Insert_Bottom);
    else {
        DoMethod(list, MUIM_List_Insert, (IPTR)sort3, -1, MUIV_List_Insert_Bottom);
        Delay(2);
        if (what == 0)
            DoMethod(list, MUIM_List_InsertSingle, (IPTR)"a_much_longer_entry", MUIV_List_Insert_Sorted);
        else
            DoMethod(list, MUIM_List_Insert, (IPTR)sort_gh, -1, MUIV_List_Insert_Sorted);
    }
    Delay(5);
    sum = area_sum(list);
    MUI_DisposeObject(app);
    return sum;
}

static void case_listsort(void)
{
    ULONG a = listsort_run(0, 0), b = listsort_run(0, 1);
    ULONG c = listsort_run(1, 0), d = listsort_run(1, 1);
    printf("listsort: wider single %s (%08lx %08lx), in-order multi %s (%08lx %08lx)\n",
        a == b ? "same" : "DIFFERENT", a, b, c == d ? "same" : "DIFFERENT", c, d);
}

/* a text with a context menu (its handler added at Setup); the menu taken
 * away while the window is closed; open and close again, three times:
 * the handler must not be removed twice (#12) */
static void case_ctxoff(void)
{
    Object *app, *win, *txt, *strip;
    int i;
    strip = MenustripObject, Child, (IPTR)(MenuObject, MUIA_Menu_Title, (IPTR)"Ctx",
        Child, (IPTR)(MenuitemObject, MUIA_Menuitem_Title, (IPTR)"Item", End), End), End;
    app = app_with(VGroup, Child, (IPTR)(txt = TextObject, MUIA_Text_Contents, (IPTR)"Context",
        MUIA_ContextMenu, (IPTR)strip, End),
        Child, (IPTR)SimpleButton((IPTR)"Other"), End, &win);
    if (!app) { printf("ctxoff: no application\n"); return; }
    for (i = 0; i < 3; i++) {
        open_close(app, win);
        set(txt, MUIA_ContextMenu, i & 1 ? (IPTR)strip : 0);
    }
    printf("ctxoff: window opened and closed 3 times\n");
    MUI_DisposeObject(app);
    MUI_DisposeObject(strip);
    printf("ctxoff: done\n");
}

/* page groups (#10). what 0: ShowMe FALSE then TRUE on the inactive page 2;
 * what 1: page 0 removed while page 1 is active (then page index 0 is
 * what was page 1... as the library numbers it); ref: built that way */
static ULONG pages_run(int what, int ref)
{
    Object *app, *win, *pg, *p0, *p1, *p2;
    ULONG sum;
    p0 = TextObject, TextFrame, MUIA_Text_Contents, (IPTR)"Page zero\nzero zero", End;
    p1 = TextObject, TextFrame, MUIA_Text_Contents, (IPTR)"Page one", End;
    p2 = VGroup, Child, (IPTR)SimpleButton((IPTR)"Two A"), Child, (IPTR)SimpleButton((IPTR)"Two B"), End;
    if (ref && what == 1) {
        MUI_DisposeObject(p0);
        pg = VGroup, MUIA_Group_PageMode, TRUE, Child, (IPTR)p1, Child, (IPTR)p2, End;
    } else
        pg = VGroup, MUIA_Group_PageMode, TRUE, Child, (IPTR)p0, Child, (IPTR)p1, Child, (IPTR)p2, End;
    app = app_with(VGroup, Child, (IPTR)pg, End, &win);
    if (!app) return 0;
    if (what == 1 && !ref) set(pg, MUIA_Group_ActivePage, 1);
    set(win, MUIA_Window_Open, TRUE);
    Delay(2);
    if (!ref && what == 0) {
        set(p2, MUIA_ShowMe, FALSE);
        set(p2, MUIA_ShowMe, TRUE);
    }
    if (!ref && what == 1) {
        DoMethod(pg, MUIM_Group_InitChange);
        DoMethod(pg, OM_REMMEMBER, (IPTR)p0);
        DoMethod(pg, MUIM_Group_ExitChange);
        MUI_DisposeObject(p0);
    }
    /* a page that is not shown must not draw: ask the hidden ones to */
    if (!ref && what == 0) { MUI_Redraw(p2, MADF_DRAWOBJECT); }
    if (!ref && what == 1) { MUI_Redraw(p1, MADF_DRAWOBJECT); }
    Delay(5);
    sum = area_sum(pg);
    {
        IPTR act = 0;
        get(pg, MUIA_Group_ActivePage, &act);
        printf("pages: what %d ref %d active page %ld\n", what, ref, (long)act);
    }
    set(win, MUIA_Window_Open, FALSE);
    MUI_DisposeObject(app);
    return sum;
}

static void case_pages(void)
{
    ULONG a = pages_run(0, 0), b = pages_run(0, 1);
    ULONG c = pages_run(1, 0), d = pages_run(1, 1);
    printf("pages: showme toggle %s (%08lx %08lx), remove before active %s (%08lx %08lx)\n",
        a == b ? "same" : "DIFFERENT", a, b, c == d ? "same" : "DIFFERENT", c, d);
}

/* a Volumelist in a window for 3 s (the runner grabs it) (#11) */
static void case_volumes(void)
{
    Object *app, *win, *vl;
    IPTR n = 0;
    app = app_with_tags(VGroup, Child, (IPTR)(ListviewObject, MUIA_Listview_List,
        (IPTR)(vl = VolumelistObject, InputListFrame, End), End), End, &win, MUIA_Window_Width, 560);
    if (!app) { printf("volumes: no application\n"); return; }
    get(vl, MUIA_List_Entries, &n);
    set(win, MUIA_Window_Open, TRUE);
    printf("volumes: %ld rows\n", (long)n);
    Delay(150);
    MUI_DisposeObject(app);
}

/* OpenMUI only: new settings given to the application 20 times (what
 * OpenMUI prefs' Use and Test do to a running program, through
 * MUIA_Application_Configdata); the memory before and after (#14) */
#define OM_APP_CONFIGDATA 0x90420100UL   /* MUIA_Application_Configdata */
#define OM_CFG_APP        0x90420900UL   /* MUIA_Configdata_Application */
static void case_cfgswap(void)
{
    Object *app, *win;
    ULONG before = 0, sigs = 0;
    LONG n = 20;
    char nv[8];
    int i;
    if (GetVar("auditn", nv, sizeof(nv), 0) > 0) StrToLong(nv, &n);
    app = app_with(VGroup, Child, (IPTR)SimpleButton((IPTR)"Button"), End, &win);
    if (!app) { printf("cfgswap: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    for (i = 0; i <= n; i++) {
        Object *cfg = MUI_NewObject("Configdata.mui", OM_CFG_APP, (IPTR)app, TAG_DONE);
        if (!cfg) { printf("cfgswap: no Configdata\n"); break; }
        set(app, OM_APP_CONFIGDATA, (IPTR)cfg);
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        if (i == 0) before = AvailMem(MEMF_ANY);
    }
    printf("cfgswap: %ld swaps, %ld bytes less\n", (long)n, (long)(before - AvailMem(MEMF_ANY)));
    MUI_DisposeObject(app);
}

/* a Dtpic of RAM:test.ilbm (320x200x5) with DarkenSelState and
 * LightenOnMouse, chip RAM while its window is open (#15, #95) */
static void case_dtpic(void)
{
    Object *app, *win;
    ULONG chip;
    app = app_with(VGroup, Child, (IPTR)MUI_NewObject("Dtpic.mui",
        MUIA_Dtpic_Name, (IPTR)"RAM:test.ilbm", MUIA_Dtpic_DarkenSelState, TRUE,
        MUIA_Dtpic_LightenOnMouse, TRUE, TAG_DONE), End, &win);
    if (!app) { printf("dtpic: no application\n"); return; }
    chip = AvailMem(MEMF_CHIP);
    set(win, MUIA_Window_Open, TRUE);
    printf("dtpic: window open, %ld bytes of chip RAM taken\n", (long)(chip - AvailMem(MEMF_CHIP)));
    set(win, MUIA_Window_Open, FALSE);
    MUI_DisposeObject(app);
}

/* a rounded frame spec ("b") with width 0 (#16) */
static void case_frame0(void)
{
    Object *app, *win;
    app = app_with(VGroup, Child, (IPTR)(TextObject, MUIA_Frame, (IPTR)"b02222",
        MUIA_Text_Contents, (IPTR)"Rounded, width 0", End),
        Child, (IPTR)(TextObject, MUIA_Frame, (IPTR)"b022228",
        MUIA_Text_Contents, (IPTR)"Rounded, radius 8", End), End, &win);
    if (!app) { printf("frame0: no application\n"); return; }
    printf("frame0: window %s\n", open_close(app, win) ? "opened" : "did not open");
    MUI_DisposeObject(app);
}

/* a drag started (MUIM_DoDrag) and its window closed while it is on:
 * memory before the drag and after the close, three times (#17) */
static void case_dragclose(void)
{
    Object *app, *win, *txt;
    int i;
    app = app_with(VGroup, Child, (IPTR)(txt = TextObject, TextFrame,
        MUIA_Draggable, TRUE, MUIA_Text_Contents, (IPTR)"Drag me, a long text to drag", End),
        Child, (IPTR)SimpleButton((IPTR)"Other"), End, &win);
    if (!app) { printf("dragclose: no application\n"); return; }
    for (i = 0; i < 3; i++) {
        ULONG chip, any, sigs = 0;
        set(win, MUIA_Window_Open, TRUE);
        Delay(5);
        chip = AvailMem(MEMF_CHIP); any = AvailMem(MEMF_ANY);
        DoMethod(txt, MUIM_DoDrag, 10, 5, 0);
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        Delay(10);
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        set(win, MUIA_Window_Open, FALSE);
        set(win, MUIA_Window_Open, TRUE);
        Delay(5);
        printf("dragclose: round %d, %ld bytes less (chip %ld)\n", i,
            (long)(any - AvailMem(MEMF_ANY)), (long)(chip - AvailMem(MEMF_CHIP)));
        set(win, MUIA_Window_Open, FALSE);
    }
    MUI_DisposeObject(app);
}

/* a Popscreen opened and closed (#19: its list copies the names) */
static void case_popscreen(void)
{
    Object *app, *win, *ps, *str;
    STRPTR text = NULL;
    app = app_with(VGroup, Child, (IPTR)(ps = MUI_NewObject("Popscreen.mui",
        MUIA_Popstring_String, (IPTR)(str = StringObject, StringFrame, End),
        MUIA_Popstring_Button, (IPTR)PopButton(MUII_PopUp), TAG_DONE)), End, &win);
    if (!app) { printf("popscreen: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    DoMethod(ps, MUIM_Popstring_Open);
    Delay(25);
    DoMethod(ps, MUIM_Popstring_Close, TRUE);
    get(str, MUIA_String_Contents, &text);
    printf("popscreen: chosen \"%s\"\n", text ? (char *)text : "(none)");
    MUI_DisposeObject(app);
}

/* with rounded Button and Text frames in the settings (ENV:OpenMUI/
 * global.prefs): a button and a text frame, for a grab (#16, #26) */
static void case_round(void)
{
    Object *app, *win;
    app = app_with(VGroup, Child, (IPTR)SimpleButton((IPTR)"Rounded button"),
        Child, (IPTR)(TextObject, TextFrame, MUIA_Background, MUII_FILL,
            MUIA_Text_Contents, (IPTR)"Text frame, width 0", End), End, &win);
    if (!app) { printf("round: no application\n"); return; }
    printf("round: window %s\n", open_close(app, win) ? "opened" : "did not open");
    MUI_DisposeObject(app);
}

/* MUIM_Application_Input (the old loop) and signal input handlers: a
 * handler on a signal of our own, the signal set or not, Input called;
 * how often does the handler run (#28) */
#define IHPROBE_METHOD 0xfec70001UL
static int ih_calls;
static ULONG ih_dispatch(struct IClass *cl __asm("a0"), Object *obj __asm("a2"), Msg msg __asm("a1"))
{
    if (msg->MethodID == IHPROBE_METHOD) { ih_calls++; return 0; }
    return DoSuperMethodA(cl, obj, msg);
}

static void case_input(void)
{
    struct MUI_CustomClass *mcc;
    struct MUI_InputHandlerNode ihn;
    Object *app, *win, *o;
    BYTE sig;
    ULONG sigs;
    int i;

    if (!(mcc = MUI_CreateCustomClass(NULL, MUIC_Area, NULL, 4, (APTR)ih_dispatch))) return;
    o = NewObject(mcc->mcc_Class, NULL, TAG_DONE);
    app = app_with(VGroup, Child, (IPTR)o, Child, (IPTR)SimpleButton((IPTR)"B"), End, &win);
    if (!app || (sig = AllocSignal(-1)) < 0) { printf("input: setup failed\n"); return; }
    memset(&ihn, 0, sizeof(ihn));
    ihn.ihn_Object = o;
    ihn.ihn_Signals = 1UL << sig;
    ihn.ihn_Method = IHPROBE_METHOD;
    DoMethod(app, MUIM_Application_AddInputHandler, (IPTR)&ihn);
    set(win, MUIA_Window_Open, TRUE);
    ih_calls = 0;
    for (i = 0; i < 5; i++) { sigs = 0; DoMethod(app, MUIM_Application_Input, (IPTR)&sigs); }
    printf("input: Input x5, signal not set: handler ran %d times\n", ih_calls);
    ih_calls = 0;
    for (i = 0; i < 5; i++) { SetSignal(1UL << sig, 1UL << sig); sigs = 0; DoMethod(app, MUIM_Application_Input, (IPTR)&sigs); }
    printf("input: Input x5, signal set before each: handler ran %d times, signal still set %d\n",
        ih_calls, (SetSignal(0, 0) & (1UL << sig)) != 0);
    ih_calls = 0;
    for (i = 0; i < 5; i++) { sigs = 0; DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs); }
    printf("input: NewInput x5 with 0: handler ran %d times\n", ih_calls);
    ih_calls = 0;
    for (i = 0; i < 5; i++) { sigs = 1UL << sig; DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs); }
    printf("input: NewInput x5 with its signal: handler ran %d times\n", ih_calls);
    DoMethod(app, MUIM_Application_RemInputHandler, (IPTR)&ihn);
    MUI_DisposeObject(app);
    FreeSignal(sig);
    MUI_DeleteCustomClass(mcc);
}

/* commodities Exchange against a MUI program: an ordinary NewInput loop
 * (Wait on the signals it returns) for 40 s, telling what arrives: the
 * Quit return id, a Ctrl-C, Iconified changing (#29, #30) */
static void case_cx(void)
{
    Object *app, *win;
    ULONG sigs = 0, t;
    IPTR ic = 0, last = 0;
    LONG id;
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"CxProbe",
        MUIA_Application_Base, (IPTR)"CXPROBE", MUIA_Application_Description, (IPTR)"auditprobe cx",
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"CxProbe",
            WindowContents, (IPTR)(VGroup, Child, (IPTR)SimpleButton((IPTR)"Button"), End), End), End;
    if (!app) { printf("cx: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    printf("cx: running\n"); fflush(stdout);
    for (t = 0; t < 400; t++) {
        id = DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        if (id == MUIV_Application_ReturnID_Quit) { printf("cx: Quit return id\n"); break; }
        get(app, MUIA_Application_Iconified, &ic);
        if (ic != last) { printf("cx: Iconified %ld\n", (long)ic); fflush(stdout); last = ic; }
        if (SetSignal(0, 0) & SIGBREAKF_CTRL_C) { printf("cx: Ctrl-C is set\n"); SetSignal(0, SIGBREAKF_CTRL_C); break; }
        if (sigs) { ULONG got = Wait(sigs | SIGBREAKF_CTRL_C); if (got & SIGBREAKF_CTRL_C) { printf("cx: Ctrl-C\n"); break; } }
        else Delay(5);
        if (!sigs) Delay(5);
    }
    if (t == 400) printf("cx: nothing ended it\n");
    MUI_DisposeObject(app);
}

/* a list scrolled up by one row (a blit and the row exposed) against the
 * same position drawn whole (#36) */
static ULONG listscroll_run(int scroll)
{
    Object *app, *win, *list;
    ULONG sum;
    static const char *many[41];
    static char names[40][12];
    int i;
    for (i = 0; i < 40; i++) { sprintf(names[i], "Row %d", i); many[i] = names[i]; }
    many[40] = NULL;
    app = app_with_tags(VGroup, Child, (IPTR)(ListviewObject, MUIA_Listview_List,
        (IPTR)(list = ListObject, InputListFrame, End), End), End, &win, MUIA_Window_Height, 150);
    if (!app) return 0;
    DoMethod(list, MUIM_List_Insert, (IPTR)many, -1, MUIV_List_Insert_Bottom);
    set(list, MUIA_List_First, scroll ? 10 : 9);
    set(win, MUIA_Window_Open, TRUE);
    Delay(3);
    if (scroll) set(list, MUIA_List_First, 9);
    Delay(3);
    sum = area_sum(list);
    MUI_DisposeObject(app);
    return sum;
}

static void case_listscroll(void)
{
    ULONG a = listscroll_run(1), b = listscroll_run(0);
    printf("listscroll: scrolled up one row %s (%08lx %08lx)\n", a == b ? "same" : "DIFFERENT", a, b);
}

/* a 200-row list with a counting display hook: how many rows a window
 * relayout measures, without and after one event the list handled (#76) */
static LONG count_calls;
static LONG count_func(struct Hook *h, char **array, char *entry)
{
    count_calls++;
    array[0] = entry ? entry : (char *)"Title";
    return 0;
}
static struct Hook count_hook = { {NULL, NULL}, (HOOKFUNC)HookEntry, (HOOKFUNC)count_func, NULL };

static void case_listdims(void)
{
    Object *app, *win, *list, *grp;
    static const char *many[201];
    static char names[200][12];
    struct IntuiMessage im;
    int i;
    for (i = 0; i < 200; i++) { sprintf(names[i], "Row %d", i); many[i] = names[i]; }
    many[200] = NULL;
    app = app_with_tags(grp = VGroup, Child, (IPTR)(ListviewObject, MUIA_Listview_List,
        (IPTR)(list = ListObject, InputListFrame, MUIA_List_DisplayHook, (IPTR)&count_hook, End), End),
        End, &win, MUIA_Window_Height, 150);
    if (!app) return;
    DoMethod(list, MUIM_List_Insert, (IPTR)many, -1, MUIV_List_Insert_Bottom);
    set(win, MUIA_Window_Open, TRUE);
    count_calls = 0;
    DoMethod(grp, MUIM_Group_InitChange); DoMethod(grp, MUIM_Group_ExitChange);
    printf("listdims: relayout measures/draws %ld rows\n", (long)count_calls);
    memset(&im, 0, sizeof(im));
    im.Class = IDCMP_RAWKEY; im.Code = 0x40 | 0x80;   /* a released key */
    DoMethod(list, MUIM_HandleEvent, (IPTR)&im, 0);
    count_calls = 0;
    DoMethod(grp, MUIM_Group_InitChange); DoMethod(grp, MUIM_Group_ExitChange);
    printf("listdims: after one event, relayout %ld rows\n", (long)count_calls);
    MUI_DisposeObject(app);
}

/* Slider knobs and Numericbuttons sized for their ranges: the widths
 * MUI gives them, and how long the window takes to open (#40, #77) */
static void case_numwidth(void)
{
    static const LONG r[][2] = { {0, 100}, {-50, 50}, {0, 100000}, {0, 65535}, {-2000000000, 2000000000} };
    Object *app, *win, *grp, *s[5], *n[5];
    struct DateStamp a, b;
    int i;
    grp = ColGroup(2), End;
    for (i = 0; i < 5; i++) {
        s[i] = SliderObject, MUIA_Numeric_Min, r[i][0], MUIA_Numeric_Max, r[i][1], MUIA_Numeric_Value, r[i][1], End;
        n[i] = NumericbuttonObject, MUIA_Numeric_Min, r[i][0], MUIA_Numeric_Max, r[i][1], End;
        DoMethod(grp, OM_ADDMEMBER, (IPTR)s[i]);
        DoMethod(grp, OM_ADDMEMBER, (IPTR)n[i]);
    }
    app = app_with(grp, &win);
    if (!app) { printf("numwidth: no application\n"); return; }
    DateStamp(&a);
    set(win, MUIA_Window_Open, TRUE);
    DateStamp(&b);
    for (i = 0; i < 5; i++)
        printf("numwidth: %ld..%ld slider min %d numericbutton min %d\n", (long)r[i][0], (long)r[i][1],
            _minwidth(s[i]), _minwidth(n[i]));
    printf("numwidth: window open took %ld ticks\n",
        (long)((b.ds_Minute - a.ds_Minute) * 3000 + b.ds_Tick - a.ds_Tick));
    MUI_DisposeObject(app);
}

/* a window with a menu strip; a check item set to the state it already
 * has, 2000 times: how long (#78) */
static void case_menucheck(void)
{
    Object *app, *win, *item;
    struct DateStamp a, b;
    int i;
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"AuditProbe",
        MUIA_Application_Base, (IPTR)"AUDITPROBE",
        MUIA_Application_Menustrip, (IPTR)(MenustripObject,
            Child, (IPTR)(MenuObject, MUIA_Menu_Title, (IPTR)"Project",
                Child, (IPTR)(item = MenuitemObject, MUIA_Menuitem_Title, (IPTR)"Check",
                    MUIA_Menuitem_Checkit, TRUE, MUIA_Menuitem_Checked, TRUE, End),
                Child, (IPTR)(MenuitemObject, MUIA_Menuitem_Title, (IPTR)"Other", End),
                End), End),
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"AuditProbe",
            WindowContents, (IPTR)(VGroup, Child, (IPTR)SimpleButton((IPTR)"B"), End), End), End;
    if (!app) { printf("menucheck: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    DateStamp(&a);
    for (i = 0; i < 2000; i++)
        set(item, MUIA_Menuitem_Checked, TRUE);
    DateStamp(&b);
    printf("menucheck: 2000 unchanged sets took %ld ticks\n",
        (long)((b.ds_Minute - a.ds_Minute) * 3000 + b.ds_Tick - a.ds_Tick));
    MUI_DisposeObject(app);
}

/* RMBTRAP follows the pointer over an object with a context menu: the
 * object's centre is printed, the runner moves the pointer there and away;
 * the window's RMBTRAP is printed each second for 6 s (#82) */
static void case_ctxtrap(void)
{
    Object *app, *win, *txt, *strip;
    struct Window *w = NULL;
    ULONG sigs = 0;
    int t;
    strip = MenustripObject, Child, (IPTR)(MenuObject, MUIA_Menu_Title, (IPTR)"Ctx",
        Child, (IPTR)(MenuitemObject, MUIA_Menuitem_Title, (IPTR)"Item", End), End), End;
    /* a menu strip of its own: without one the window traps the right
     * button anyway */
    app = ApplicationObject, MUIA_Application_Title, (IPTR)"AuditProbe",
        MUIA_Application_Base, (IPTR)"AUDITPROBE",
        MUIA_Application_Menustrip, (IPTR)(MenustripObject,
            Child, (IPTR)(MenuObject, MUIA_Menu_Title, (IPTR)"Project",
                Child, (IPTR)(MenuitemObject, MUIA_Menuitem_Title, (IPTR)"Quit", End), End), End),
        SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"AuditProbe",
            WindowContents, (IPTR)(VGroup, Child, (IPTR)(txt = TextObject, TextFrame,
                MUIA_Text_Contents, (IPTR)"Context menu here", MUIA_ContextMenu, (IPTR)strip, End),
                Child, (IPTR)SimpleButton((IPTR)"Plain button here"), End), End), End;
    if (!app) { printf("ctxtrap: no application\n"); return; }
    set(win, MUIA_Window_Open, TRUE);
    get(win, MUIA_Window_Window, &w);
    printf("ctxtrap: at %d %d\n", w->LeftEdge + (_mleft(txt) + _mright(txt)) / 2,
        w->TopEdge + (_mtop(txt) + _mbottom(txt)) / 2);
    fflush(stdout);
    for (t = 0; t < 60; t++) {
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        if (t % 10 == 9) { printf("ctxtrap: RMBTRAP %d\n", (w->Flags & WFLG_RMBTRAP) != 0); fflush(stdout); }
        Delay(5);
    }
    MUI_DisposeObject(app);
    MUI_DisposeObject(strip);
}

/* a scrolled list with an active row cleared, against an empty one:
 * the same pixels (#87: one repaint instead of three) */
static ULONG listclear_run(int fill)
{
    Object *app, *win, *list;
    static const char *many[51];
    static char names[50][12];
    ULONG sum;
    int i;
    for (i = 0; i < 50; i++) { sprintf(names[i], "Row %d", i); many[i] = names[i]; }
    many[50] = NULL;
    app = app_with_tags(VGroup, Child, (IPTR)(ListviewObject, MUIA_Listview_List,
        (IPTR)(list = ListObject, InputListFrame, End), End), End, &win, MUIA_Window_Height, 150);
    if (!app) return 0;
    set(win, MUIA_Window_Open, TRUE);
    if (fill) {
        DoMethod(list, MUIM_List_Insert, (IPTR)many, -1, MUIV_List_Insert_Bottom);
        set(list, MUIA_List_First, 20);
        set(list, MUIA_List_Active, 25);
        Delay(2);
        DoMethod(list, MUIM_List_Clear);
    }
    Delay(3);
    sum = area_sum(list);
    MUI_DisposeObject(app);
    return sum;
}

static void case_listclear(void)
{
    ULONG a = listclear_run(1), b = listclear_run(0);
    printf("listclear: cleared %s (%08lx %08lx)\n", a == b ? "same" : "DIFFERENT", a, b);
}

/* a window with an ID moved, closed, the application disposed (its
 * positions saved), a new one made: where does the window open (#68) */
static void winpos_run(int move)
{
    Object *app, *win;
    struct Window *w = NULL;
    app = app_with_tags(VGroup, Child, (IPTR)SimpleButton((IPTR)"Button"), End, &win,
        MUIA_Window_ID, 0x41554431UL);   /* 'AUD1' */
    if (!app) return;
    set(win, MUIA_Window_Open, TRUE);
    get(win, MUIA_Window_Window, &w);
    if (w && move) { MoveWindow(w, 100 - w->LeftEdge, 50 - w->TopEdge); Delay(10); }
    get(win, MUIA_Window_Window, &w);
    printf("winpos: %s at %d,%d\n", move ? "moved to" : "opened", w ? w->LeftEdge : -1, w ? w->TopEdge : -1);
    set(win, MUIA_Window_Open, FALSE);
    MUI_DisposeObject(app);
}

static void case_winpos(void)
{
    winpos_run(1);
    winpos_run(0);
}

/* a Dirlist given its directory while shown, against one made with it
 * (#81: read quiet, one repaint) */
static ULONG dirlist_run(int later)
{
    Object *app, *win, *dl;
    ULONG sum;
    app = app_with_tags(VGroup, Child, (IPTR)(ListviewObject, MUIA_Listview_List,
        (IPTR)(dl = DirlistObject, InputListFrame,
            later ? TAG_IGNORE : MUIA_Dirlist_Directory, (IPTR)"SYS:Prefs", End), End),
        End, &win, MUIA_Window_Height, 150);
    if (!app) return 0;
    set(win, MUIA_Window_Open, TRUE);
    if (later) set(dl, MUIA_Dirlist_Directory, (IPTR)"SYS:Prefs");
    Delay(5);
    sum = area_sum(dl);
    MUI_DisposeObject(app);
    return sum;
}

static void case_dirlist(void)
{
    ULONG a = dirlist_run(1), b = dirlist_run(0);
    printf("dirlist: set while shown %s (%08lx %08lx)\n", a == b ? "same" : "DIFFERENT", a, b);
}

int main(int argc, char **argv)
{
    static char var[32];
    const char *c = argc > 1 ? argv[1] : "";
    /* memtally runs the program without arguments: the case from ENV:auditcase */
    if (!*c && GetVar("auditcase", var, sizeof(var), 0) > 0) c = var;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    if (!strcmp(c, "bodychunk")) case_bodychunk();
    else if (!strcmp(c, "radio")) case_radio();
    else if (!strcmp(c, "gauge")) case_gauge();
    else if (!strcmp(c, "gauge2")) case_gauge2();
    else if (!strcmp(c, "screen")) case_screen();
    else if (!strcmp(c, "popwin")) case_popwin();
    else if (!strcmp(c, "cfgwin")) case_cfgwin();
    else if (!strcmp(c, "listquiet")) case_listquiet();
    else if (!strcmp(c, "listsort")) case_listsort();
    else if (!strcmp(c, "ctxoff")) case_ctxoff();
    else if (!strcmp(c, "pages")) case_pages();
    else if (!strcmp(c, "volumes")) case_volumes();
    else if (!strcmp(c, "cfgswap")) case_cfgswap();
    else if (!strcmp(c, "dtpic")) case_dtpic();
    else if (!strcmp(c, "frame0")) case_frame0();
    else if (!strcmp(c, "dragclose")) case_dragclose();
    else if (!strcmp(c, "popscreen")) case_popscreen();
    else if (!strcmp(c, "round")) case_round();
    else if (!strcmp(c, "input")) case_input();
    else if (!strcmp(c, "cx")) case_cx();
    else if (!strcmp(c, "listscroll")) case_listscroll();
    else if (!strcmp(c, "listdims")) case_listdims();
    else if (!strcmp(c, "numwidth")) case_numwidth();
    else if (!strcmp(c, "menucheck")) case_menucheck();
    else if (!strcmp(c, "ctxtrap")) case_ctxtrap();
    else if (!strcmp(c, "listclear")) case_listclear();
    else if (!strcmp(c, "winpos")) case_winpos();
    else if (!strcmp(c, "dirlist")) case_dirlist();
    else if (!strcmp(c, "request40")) case_request40();
    else printf("unknown case %s\n", c);
    CloseLibrary(MUIMasterBase);
    return 0;
}
