/* attrdiff: every documented MUI 3.8 attribute of every class, black-box: what it reads, what each
 * set changes, which notifications come and what the window looks like, with the object alone and in
 * an open window. The same binary on MUI 3.8 and OpenMUI; the two logs must be the same.
 *   attrdiff CLASS [FROM [ONLY]]   CLASS "all" is not offered: one process per class
 * Lines go to SYS:a.log at once (a crash keeps them). attrs.h: gen.py from MUI 3.8's mui.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <libraries/mui.h>
#include <graphics/gfxmacros.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include "attrs.h"
#define NATTRS (sizeof(attrs) / sizeof(attrs[0]))
struct Library *MUIMasterBase; ULONG __stack = 60000;
static BPTR lf; static char line[1400];
static void add(const char *f, ...) { va_list a; int n = strlen(line); va_start(a, f); vsnprintf(line + n, sizeof(line) - n, f, a); va_end(a); }
static void put(void) { strcat(line, "\n"); Write(lf, line, strlen(line)); line[0] = 0; }

/* the superclass chain, without Area and Notify (those are tested on the classes marked *) */
static const struct { const char *cls, *chain; int area, win; } chains[] = {
 {"Rectangle","Rectangle",1,1},{"Text","Text",1,1},{"Image","Image",1,1},{"String","String",1,1},{"Prop","Prop",0,1},
 {"Gauge","Gauge",0,1},{"Scale","Scale",0,1},{"Colorfield","Colorfield",0,1},{"List","List",0,1},{"Listview","Listview List Group",1,1},
 {"Floattext","Floattext List",0,1},{"Dirlist","Dirlist List",0,1},{"Volumelist","List",0,1},{"Numeric","Numeric",0,1},{"Knob","Numeric",0,1},{"Levelmeter","Levelmeter Numeric",0,1},
 {"Numericbutton","Numeric",0,1},{"Slider","Slider Numeric",1,1},{"Pendisplay","Pendisplay",0,1},{"Poppen","Pendisplay",0,1},{"Group","Group",1,1},
 {"Register","Register Group",0,1},{"Virtgroup","Virtgroup Group",0,1},{"Scrollgroup","Scrollgroup Group",0,1},{"Scrollbar","Scrollbar Prop Group",0,1},
 {"Radio","Radio Group",0,1},{"Cycle","Cycle Group",1,1},{"Coloradjust","Coloradjust Group",0,1},{"Palette","Palette Group",0,1},
 {"Popstring","Popstring Group",0,1},{"Popobject","Popobject Popstring",0,1},{"Poplist","Poplist Popobject Popstring",0,1},{"Popscreen","Popobject Popstring",0,1},{"Popasl","Popasl Popstring",0,1},
 {"Balance","",0,1},{"Menuitem","Menuitem",0,0},{"Menu","Menu",0,0},{"Menustrip","Menustrip",0,0},{"Family","Family",0,0},{"Dataspace","Dataspace",0,0},{"Notify","",2,0},{"Bitmap","Bitmap",0,1},{"Bodychunk","Bodychunk Bitmap",0,1},
 {"Window","Window",3,2},{"Application","Application",3,3},
};
static STRPTR few[] = { "one", "two", "three", "four", "five", "six", "seven", "eight", NULL };
static struct MUI_Palette_Entry pal[] = { { 0, 0x11111111, 0x22222222, 0x33333333, 0 }, { 1, 0x44444444, 0x55555555, 0x66666666, 1 }, { MUIV_Palette_Entry_End } };
static Object *text(const char *s) { return MUI_NewObject(MUIC_Text, MUIA_Text_Contents, (ULONG)s, MUIA_Frame, MUIV_Frame_Text, TAG_DONE); }
static Object *mklist(void) { return MUI_NewObject(MUIC_List, MUIA_Frame, MUIV_Frame_InputList, MUIA_List_SourceArray, (ULONG)few, TAG_DONE); }
static Object *str(void) { return MUI_NewObject(MUIC_String, MUIA_Frame, MUIV_Frame_String, MUIA_String_Contents, (ULONG)"text", TAG_DONE); }
static Object *popb(void) { return MUI_MakeObject(MUIO_PopButton, MUII_PopUp); }

static Object *make(const char *c, ULONG tag, ULONG val)
{
#define X tag, val, TAG_DONE
#define IS(n) (!strcmp(c, n))
    if (IS("Text")) return MUI_NewObject(MUIC_Text, MUIA_Frame, MUIV_Frame_Button, MUIA_Text_Contents, (ULONG)"Some text", MUIA_InputMode, MUIV_InputMode_Toggle, X);
    if (IS("Image")) return MUI_NewObject(MUIC_Image, MUIA_Image_Spec, MUII_CheckMark, MUIA_Frame, MUIV_Frame_ImageButton, MUIA_InputMode, MUIV_InputMode_Toggle, X);
    if (IS("String")) return MUI_NewObject(MUIC_String, MUIA_Frame, MUIV_Frame_String, MUIA_String_Contents, (ULONG)"some words here", X);
    if (IS("Prop")) return MUI_NewObject(MUIC_Prop, MUIA_Frame, MUIV_Frame_Prop, MUIA_Prop_Entries, 50, MUIA_Prop_Visible, 10, MUIA_Prop_First, 5, X);
    if (IS("Gauge")) return MUI_NewObject(MUIC_Gauge, MUIA_Frame, MUIV_Frame_Gauge, MUIA_Gauge_Horiz, TRUE, MUIA_FixHeight, 14, MUIA_Gauge_Current, 3, X);
    if (IS("List")) return MUI_NewObject(MUIC_List, MUIA_Frame, MUIV_Frame_InputList, MUIA_List_SourceArray, (ULONG)few, X);
    if (IS("Listview")) return MUI_NewObject(MUIC_Listview, MUIA_Listview_List, (ULONG)mklist(), X);
    if (IS("Floattext")) return MUI_NewObject(MUIC_Floattext, MUIA_Frame, MUIV_Frame_ReadList, MUIA_Floattext_Text, (ULONG)"The quick brown fox jumps over the lazy dog.\nAnd\tagain it does so, a second time over.", X);
    if (IS("Dirlist")) return MUI_NewObject(MUIC_Dirlist, MUIA_Frame, MUIV_Frame_InputList, MUIA_Dirlist_Directory, (ULONG)"SYS:dirt", X);
    if (IS("Group")) return MUI_NewObject(MUIC_Group, MUIA_Group_Child, (ULONG)text("a"), MUIA_Group_Child, (ULONG)text("bbbb"), MUIA_Group_Child, (ULONG)text("cc"), MUIA_Group_Child, (ULONG)text("d"), X);
    if (IS("Register")) return MUI_NewObject(MUIC_Register, MUIA_Register_Titles, (ULONG)(few + 5), MUIA_Group_Child, (ULONG)text("page 1"), MUIA_Group_Child, (ULONG)text("page 2"), MUIA_Group_Child, (ULONG)text("page 3"), X);
    if (IS("Virtgroup")) return MUI_NewObject(MUIC_Virtgroup, MUIA_Group_Child, (ULONG)MUI_NewObject(MUIC_Rectangle, MUIA_FixWidth, 600, MUIA_FixHeight, 400, MUIA_Background, MUII_MARKBACKGROUND, TAG_DONE), X);
    if (IS("Scrollgroup")) return MUI_NewObject(MUIC_Scrollgroup, MUIA_Scrollgroup_Contents, (ULONG)MUI_NewObject(MUIC_Virtgroup, MUIA_Group_Child, (ULONG)MUI_NewObject(MUIC_Rectangle, MUIA_FixWidth, 600, MUIA_FixHeight, 400, MUIA_Background, MUII_MARKBACKGROUND, TAG_DONE), TAG_DONE), X);
    if (IS("Scrollbar")) return MUI_NewObject(MUIC_Scrollbar, MUIA_Prop_Entries, 50, MUIA_Prop_Visible, 10, X);
    if (IS("Radio")) return MUI_NewObject(MUIC_Radio, MUIA_Radio_Entries, (ULONG)(few + 4), X);
    if (IS("Cycle")) return MUI_NewObject(MUIC_Cycle, MUIA_Cycle_Entries, (ULONG)(few + 4), X);
    if (IS("Palette")) return MUI_NewObject(MUIC_Palette, MUIA_Palette_Entries, (ULONG)pal, X);
    if (IS("Popstring")) return MUI_NewObject(MUIC_Popstring, MUIA_Popstring_String, (ULONG)str(), MUIA_Popstring_Button, (ULONG)popb(), X);
    if (IS("Popobject")) return MUI_NewObject(MUIC_Popobject, MUIA_Popstring_String, (ULONG)str(), MUIA_Popstring_Button, (ULONG)popb(), MUIA_Popobject_Object, (ULONG)MUI_NewObject(MUIC_Listview, MUIA_Listview_List, (ULONG)mklist(), TAG_DONE), X);
    if (IS("Poplist")) return MUI_NewObject(MUIC_Poplist, MUIA_Popstring_String, (ULONG)str(), MUIA_Popstring_Button, (ULONG)popb(), MUIA_Poplist_Array, (ULONG)few, X);
    if (IS("Popscreen")) return MUI_NewObject(MUIC_Popscreen, MUIA_Popstring_String, (ULONG)str(), MUIA_Popstring_Button, (ULONG)popb(), X);
    if (IS("Popasl")) return MUI_NewObject(MUIC_Popasl, MUIA_Popstring_String, (ULONG)str(), MUIA_Popstring_Button, (ULONG)popb(), X);
    if (IS("Bitmap")) return MUI_NewObject(MUIC_Bitmap, MUIA_FixWidth, 20, MUIA_FixHeight, 20, X);
    if (IS("Bodychunk")) return MUI_NewObject(MUIC_Bodychunk, MUIA_FixWidth, 20, MUIA_FixHeight, 20, X);
    if (IS("Balance")) return MUI_NewObject(MUIC_Balance, X);
    if (IS("Menuitem")) return MUI_NewObject(MUIC_Menuitem, MUIA_Menuitem_Title, (ULONG)"Item", X);
    if (IS("Menu")) return MUI_NewObject(MUIC_Menu, MUIA_Menu_Title, (ULONG)"Menu", MUIA_Family_Child, (ULONG)MUI_NewObject(MUIC_Menuitem, MUIA_Menuitem_Title, (ULONG)"Item", TAG_DONE), X);
    if (IS("Menustrip")) return MUI_NewObject(MUIC_Menustrip, MUIA_Family_Child, (ULONG)MUI_NewObject(MUIC_Menu, MUIA_Menu_Title, (ULONG)"Menu", TAG_DONE), X);
    { static char n[40]; sprintf(n, "%s.mui", c); return MUI_NewObject(n, X); }
}

static ULONG hits; static ULONG hv[4];
static LONG __saveds hook_f(void) { register APTR *m __asm("a1"); ULONG v = (ULONG)m[0]; if (hits < 4) hv[hits] = v; hits++; return 0; }
static struct Hook hk = { { NULL, NULL }, (HOOKFUNC)hook_f, NULL, NULL };

static Object *app, *win, *root;
static void drain(void) { ULONG s = 0; int i; for (i = 0; i < 3; i++) DoMethod(app, MUIM_Application_NewInput, (ULONG)&s); }
/* the window's pixels as a number (planar screen, window at 0,20) */
static ULONG look(void)
{
    struct Window *w = NULL; struct BitMap *bm; ULONG c = 0; int y, x, p, e;
    get(win, MUIA_Window_Window, &w); if (!w) return 0;
    WaitBlit(); bm = w->WScreen->RastPort.BitMap; e = (w->LeftEdge + w->Width) >> 3;
    for (p = 0; p < bm->Depth; p++) for (y = w->TopEdge; y < w->TopEdge + w->Height; y++)
    { UBYTE *r = bm->Planes[p] + y * bm->BytesPerRow; for (x = w->LeftEdge >> 3; x < e; x++) c = ((c << 5) | (c >> 27)) ^ (r[x] + 1) * 0x01000193UL; }
    return c;
}
static const char *strs[] = { "abc", "abc", NULL, "a longer text", "" };
static char copyabc[] = "abc";
static void showval(char kind, ULONG ok, ULONG v)
{
    if (!ok) add("-");
    else if (kind == 'S') add("%s%s%s", v ? "\"" : "", v ? (char *)v : "NULL", v ? "\"" : "");
    else if (kind == 'P') add(v ? "ptr" : "0");
    else if (kind == 'B') add("%ld", (LONG)(WORD)v == 0 && v ? (LONG)v : (LONG)v);
    else add("%ld", (LONG)v);
}
static void readv(Object *o, const struct Attr *a) { ULONG v = 0xDEADBEEF, ok = GetAttr(a->id, o, &v); showval(a->kind, ok, v); }

static int openobj(const char *cls, int kind, Object **o, ULONG tag, ULONG val)
{
    app = win = NULL;
    if (kind == 2)
    {
        *o = win = MUI_NewObject(MUIC_Window, MUIA_Window_Title, (ULONG)"attrdiff", MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 20, MUIA_Window_RootObject, (ULONG)MUI_NewObject(MUIC_Group, MUIA_Group_Child, (ULONG)text("window"), MUIA_Group_Child, (ULONG)str(), TAG_DONE), tag, val, TAG_DONE);
    }
    else if (kind == 3)
    {
        win = MUI_NewObject(MUIC_Window, MUIA_Window_Title, (ULONG)"attrdiff", MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 20, MUIA_Window_RootObject, (ULONG)text("app"), TAG_DONE);
        *o = app = MUI_NewObject(MUIC_Application, MUIA_Application_Base, (ULONG)"ATTRDIFF", MUIA_Application_Title, (ULONG)"AttrDiff", MUIA_Application_Window, (ULONG)win, tag, val, TAG_DONE);
    }
    else
    {
        if (!(*o = make(cls, tag, val))) return 0;
        win = MUI_NewObject(MUIC_Window, MUIA_Window_Title, (ULONG)"attrdiff", MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 20, MUIA_Window_Width, 300, MUIA_Window_Height, 120,
            MUIA_Window_RootObject, (ULONG)(root = MUI_NewObject(MUIC_Group, MUIA_Group_Child, (ULONG)*o, MUIA_Group_Child, (ULONG)text("below"), TAG_DONE)), TAG_DONE);
    }
    if (!app) app = MUI_NewObject(MUIC_Application, MUIA_Application_Base, (ULONG)"ATTRDIFF", MUIA_Application_Window, (ULONG)win, TAG_DONE);
    if (!app) return 0;
    set(win, MUIA_Window_Open, TRUE); drain(); return 1;
}
static void test(const char *cls, int kind, const struct Attr *a, int open)
{
    static const LONG nums[] = { 2, 2, 7, 1, 0, -1, 1000 }, bools[] = { 1, 1, 5, 0, 0 };
    Object *o; int i, n; ULONG last = 0;
    app = NULL;
    if (open) { if (!openobj(cls, kind, &o, TAG_IGNORE, 0)) { add(" no object"); return; } }
    else if (!(o = make(cls, TAG_IGNORE, 0))) { add(" no object"); return; }
    add(open ? " | open: " : " alone: ");
    if (a->g || a->kind != 'P') readv(o, a);
    if (open) { last = look(); add(" #%08lx", last); }
    if (a->s && a->kind != 'P')
    {
        DoMethod(o, MUIM_Notify, a->id, MUIV_EveryTime, (ULONG)MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&hk, MUIV_TriggerValue);
        n = a->kind == 'B' ? 5 : a->kind == 'S' ? 5 : a->kind == 'C' ? 3 : 7;
        for (i = 0; i < n; i++)
        {
            ULONG v = a->kind == 'B' ? bools[i] : a->kind == 'S' ? (ULONG)(i == 2 ? copyabc : strs[i]) : a->kind == 'C' ? (ULONG)"xxe"[i] : nums[i], k;
            hits = 0; set(o, a->id, v);
            if (open) drain();
            add("; "); if (a->kind == 'S') add("\"%s\"", (char *)v); else add("%ld", v);
            add("="); readv(o, a);
            for (k = 0; k < hits && k < 4; k++) { add(k ? "," : " n"); if (a->kind == 'S') add("\"%s\"", hv[k] ? (char *)hv[k] : "NULL"); else add("%ld", hv[k]); }
            if (open) { ULONG c = look(); if (c != last) add(" #%08lx", c); last = c; }
        }
    }
    if (open) { set(win, MUIA_Window_Open, FALSE); MUI_DisposeObject(app); } else MUI_DisposeObject(o);
}
static void testnew(const char *cls, int kind, const struct Attr *a, int open)
{
    static const LONG nums[] = { 1, 7, -1 };
    int i;
    for (i = 0; i < (a->kind == 'B' ? 2 : a->kind == 'S' ? 1 : 3); i++)
    {
        ULONG v = a->kind == 'S' ? (ULONG)"abc" : a->kind == 'C' ? 'x' : a->kind == 'B' ? 1 - i : nums[i]; Object *o;
        add(i ? "; " : " | new: "); if (a->kind == 'S') add("\"abc\""); else add("%ld", v); add("=");
        if (open) { if (!openobj(cls, kind, &o, a->id, v)) { add("no object"); continue; } } else if (!(o = make(cls, a->id, v))) { add("no object"); continue; }
        readv(o, a);
        if (open) { add(" #%08lx", look()); set(win, MUIA_Window_Open, FALSE); MUI_DisposeObject(app); } else MUI_DisposeObject(o);
    }
}
/* what must not be set here: opens, hides or ends things, or takes a pointer in disguise */
static const char *const skip[] = { "Window_Open", "Window_Sleep", "Window_Screen", "Window_ScreenTitle0", "Application_Iconified", "Application_Sleep",
    "Popasl_Type", "Image_OldImage", "Text_SetMax0", "Boopsi_Class", "Window_Menu", "Background", "Image_Spec", "Window_MouseObject", "Font", NULL };
int main(int argc, char **argv)
{
    unsigned c, i, n = 0, from = argc > 2 ? atoi(argv[2]) : 0, only = argc > 3; int k;
    if (argc < 2 || !(MUIMasterBase = OpenLibrary("muimaster.library", 11))) return 20;
    if ((lf = Open("SYS:a.log", MODE_READWRITE))) Seek(lf, 0, OFFSET_END); else return 20;
    for (c = 0; c < sizeof(chains) / sizeof(chains[0]); c++) if (!strcmp(chains[c].cls, argv[1])) break;
    if (c == sizeof(chains) / sizeof(chains[0])) return 20;
    if (argc > 2 && !strcmp(argv[2], "show"))   /* CLASS show [ATTR VALUE]: open it and wait */
    {
        Object *o; ULONG id = TAG_IGNORE, v = 0;
        for (i = 0; i < NATTRS && argc > 4; i++) if (!strcmp(attrs[i].name, argv[3])) { id = attrs[i].id; v = attrs[i].kind == 'S' ? (ULONG)argv[4] : (ULONG)atol(argv[4]); }
        if (openobj(argv[1], chains[c].win, &o, id, v)) { for (i = 0; i < 40 && !(SetSignal(0, 0) & SIGBREAKF_CTRL_C); i++) { Delay(10); drain(); } set(win, MUIA_Window_Open, FALSE); MUI_DisposeObject(app); }
        Close(lf); return 0;
    }
    for (i = 0; i < NATTRS; i++)
    {
        const struct Attr *a = &attrs[i]; char pat[40]; int in, open = chains[c].win;
        sprintf(pat, " %s ", a->cls); { char ch[100]; sprintf(ch, " %s ", chains[c].chain); in = strstr(ch, pat) != NULL; }
        if (!strcmp(a->cls, "Area")) in = chains[c].area == 1;
        if (!strcmp(a->cls, "Notify")) in = chains[c].area != 0;
        if (!in) continue;
        for (k = 0; skip[k]; k++) if (!strcmp(skip[k], a->name)) in = 0;
        if (!in || n++ < from) continue;
        sprintf(line, "@%s %ld %s", chains[c].cls, (LONG)(n - 1), a->name); Write(lf, line, strlen(line)); line[0] = 0;
        if (open < 2) test(chains[c].cls, open, a, 0);
        if (open) test(chains[c].cls, open, a, 1);
        if (a->i && a->kind != 'P') testnew(chains[c].cls, open, a, open);
        put();
        if (only || SetSignal(0, 0) & SIGBREAKF_CTRL_C) break;
    }
    sprintf(line, "@%s end", chains[c].cls); put(); Close(lf); CloseLibrary(MUIMasterBase); return 0;
}
