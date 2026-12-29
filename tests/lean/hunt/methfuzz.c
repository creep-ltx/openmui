/* methfuzz: the same random operations on MUI 3.8 and OpenMUI; the state after each goes to SYS:b.log.
 *   methfuzz KIND SEED STEPS OPEN(0/1)     KIND: list, multi, sorted, family, group, numeric, data, notify */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; static BPTR f; static char t[1500]; static ULONG seed;
static void say(const char *s, ...) { va_list a; int n = strlen(t); va_start(a, s); vsnprintf(t + n, sizeof(t) - n, s, a); va_end(a); }
static void end(void) { strcat(t, "\n"); Write(f, t, strlen(t)); t[0] = 0; }
static ULONG rnd(ULONG n) { seed = seed * 1103515245UL + 12345UL; return ((seed >> 16) & 0x7fff) % n; }
static ULONG hits; static ULONG hv[6];
static LONG hf(void) { register APTR *m __asm("a1"); ULONG v = (ULONG)m[0]; if (hits < 6) hv[hits] = v; hits++; return 0; }
static struct Hook hk = { { 0, 0 }, (HOOKFUNC)hf, 0, 0 };
static LONG cf(void) { register char *a __asm("a1"); register char *b __asm("a2"); return strcmp(b, a); }
static struct Hook ch = { { 0, 0 }, (HOOKFUNC)cf, 0, 0 };
static char pool[64][4];
static LONG g(Object *o, ULONG a) { ULONG v = 0x7777; GetAttr(a, o, &v); return (LONG)v; }
static void ev(Object *o, ULONG a) { DoMethod(o, MUIM_Notify, a, MUIV_EveryTime, (ULONG)MUIV_Notify_Self, 3, MUIM_CallHook, (ULONG)&hk, MUIV_TriggerValue); }
static void tell(void) { ULONG i; for (i = 0; i < hits && i < 6; i++) say(" n%ld", hv[i]); hits = 0; }
static Object *app, *win, *o, *extra;
static LONG pos(void) { static const LONG sp[] = { -1, -2, -3, 0, 1, 2, 3, 5, 8, 13, 30, -4 }; return sp[rnd(12)]; }

static void liststep(void)
{
    LONG a = pos(), b = pos(), i, n; ULONG op = rnd(20); APTR e; static STRPTR many[9];
    switch (op)
    {
    case 0: case 1: case 2: if (a < -3) a = 0; if (a == -2 && 0) a = 0; e = pool[rnd(64)]; say("insert %s at %ld", e, a); DoMethod(o, MUIM_List_InsertSingle, (ULONG)e, a); break;
    case 3: if (a < -3) a = 0; n = rnd(5); for (i = 0; i < n; i++) many[i] = pool[rnd(64)]; say("insert %ld at %ld", n, a); DoMethod(o, MUIM_List_Insert, (ULONG)many, n, a); break;
    case 4: case 5: if (a < -2) a = 0; say("remove %ld", a); DoMethod(o, MUIM_List_Remove, a); break;
    case 6: say("active %ld", a); set(o, MUIA_List_Active, a == -1 ? MUIV_List_Active_Off : a); break;
    case 7: { static const LONG m[] = { MUIV_List_Active_Top, MUIV_List_Active_Bottom, MUIV_List_Active_Up, MUIV_List_Active_Down }; i = rnd(4); if (!g(o, MUIA_List_Entries)) break; say("active key %ld", i); set(o, MUIA_List_Active, m[i]); break; }
    case 8: n = g(o, MUIA_List_Entries); if (!n) break; a = rnd(n); b = rnd(n); say("exchange %ld %ld", a, b); DoMethod(o, MUIM_List_Exchange, a, b); break;
    case 9: n = g(o, MUIA_List_Entries); if (!n) break; a = rnd(n); b = rnd(n); say("move %ld %ld", a, b); DoMethod(o, MUIM_List_Move, a, b); break;
    case 10: say("sort"); DoMethod(o, MUIM_List_Sort); break;
    case 11: case 12: { static const LONG w[] = { MUIV_List_Select_All, MUIV_List_Select_Active }; LONG st = 99; i = rnd(4); n = g(o, MUIA_List_Entries); b = rnd(4); a = i < 2 ? w[i] : n ? (LONG)rnd(n) : 0; say("select %ld %ld", a, b); DoMethod(o, MUIM_List_Select, a, b, (ULONG)&st); say(" info %ld", st); break; }
    case 13: n = rnd(12); if (n) break; say("clear"); DoMethod(o, MUIM_List_Clear); break;
    case 14: { static const LONG j[] = { MUIV_List_Jump_Top, MUIV_List_Jump_Bottom, MUIV_List_Jump_Active, 7 }; i = rnd(4); say("jump %ld", j[i]); DoMethod(o, MUIM_List_Jump, j[i]); break; }
    case 15: e = (APTR)1; say("get %ld", a); if (a < -1) a = -1; DoMethod(o, MUIM_List_GetEntry, a, (ULONG)&e); say(" = %s", e ? (char *)e : "NULL"); break;
    case 16: i = rnd(2); say("quiet %ld", i); set(o, MUIA_List_Quiet, i); break;
    case 17: { static const LONG m[] = { MUIV_List_Exchange_Active, MUIV_List_Exchange_Next, MUIV_List_Exchange_Previous }; if (g(o, MUIA_List_Active) < 0) break; i = rnd(2); say("exchange active,%ld", m[1 + i]); DoMethod(o, MUIM_List_Exchange, m[0], m[1 + i]); break; }
    case 18: { static const LONG m[] = { MUIV_List_Move_Active, MUIV_List_Move_Top, MUIV_List_Move_Bottom, MUIV_List_Move_Next, MUIV_List_Move_Previous }; if (g(o, MUIA_List_Active) < 0) break; i = 1 + rnd(4); say("move active,%ld", m[i]); DoMethod(o, MUIM_List_Move, m[0], m[i]); break; }
    case 19: if (a < -1 || a > 5) a = 0; say("remove selected/last"); DoMethod(o, MUIM_List_Remove, a == 0 ? MUIV_List_Remove_Selected : MUIV_List_Remove_Last); break;
    }
    tell(); n = g(o, MUIA_List_Entries);
    say(" | n=%ld act=%ld first=%ld ins=%ld:", n, g(o, MUIA_List_Active), g(o, MUIA_List_First), g(o, MUIA_List_InsertPosition));
    for (i = 0; i < n && i < 60; i++) { LONG st = 0; e = 0; DoMethod(o, MUIM_List_GetEntry, i, (ULONG)&e); DoMethod(o, MUIM_List_Select, i, MUIV_List_Select_Ask, (ULONG)&st); say(" %s%s", e ? (char *)e : "?", st ? "*" : ""); }
    { LONG p = MUIV_List_NextSelected_Start; int k = 0; say(" next:"); while (k++ < 60) { DoMethod(o, MUIM_List_NextSelected, (ULONG)&p); if (p == MUIV_List_NextSelected_End) break; say(" %ld", p); } }
    end();
}
static Object *kid(void) { static ULONG nr = 100; return MUI_NewObject(MUIC_Text, MUIA_Text_Contents, (ULONG)pool[nr % 64], MUIA_UserData, nr++, MUIA_Frame, MUIV_Frame_Text, TAG_DONE); }
static Object *item(void) { static ULONG nr = 100; return MUI_NewObject(MUIC_Menuitem, MUIA_Menuitem_Title, (ULONG)"x", MUIA_UserData, nr++, TAG_DONE); }
static Object *nth(struct List *l, LONG n) { Object *s = (Object *)l->lh_Head, *x; while ((x = NextObject(&s))) if (!n--) return x; return NULL; }
static void famstep(int group)
{
    struct List *l; LONG n = 0; Object *s, *x, *y; ULONG op = rnd(7);
    if (group) { static const UBYTE m[] = { 5, 5, 6, 6, 4, 5, 6 }; op = m[op]; }
    get(o, group ? MUIA_Group_ChildList : MUIA_Family_List, &l); s = (Object *)l->lh_Head; while (NextObject(&s)) n++;
    if (group) DoMethod(o, MUIM_Group_InitChange);
    switch (op)
    {
    case 0: x = group ? kid() : item(); say("addtail"); DoMethod(o, MUIM_Family_AddTail, (ULONG)x); break;
    case 1: x = group ? kid() : item(); say("addhead"); DoMethod(o, MUIM_Family_AddHead, (ULONG)x); break;
    case 2: if (!n) break; x = group ? kid() : item(); y = nth(l, rnd(n)); say("insert after %ld", g(y, MUIA_UserData)); DoMethod(o, MUIM_Family_Insert, (ULONG)x, (ULONG)y); break;
    case 3: if (n < 2) break; y = nth(l, rnd(n)); say("remove %ld", g(y, MUIA_UserData)); DoMethod(o, MUIM_Family_Remove, (ULONG)y); MUI_DisposeObject(y); break;
    case 4: if (n < 2 || n > 20) break; { ULONG m[24]; int i; m[0] = group ? MUIM_Group_Sort : MUIM_Family_Sort; for (i = 0; i < n; i++) m[1 + i] = (ULONG)nth(l, n - 1 - i); m[1 + n] = 0; say("sort"); DoMethodA(o, (Msg)m); } break;
    case 5: if (n > 5) break; x = group ? kid() : item(); say("addmember"); DoMethod(o, OM_ADDMEMBER, (ULONG)x); break;
    case 6: if (n < 2) break; y = nth(l, rnd(n)); say("remmember %ld", g(y, MUIA_UserData)); DoMethod(o, OM_REMMEMBER, (ULONG)y); MUI_DisposeObject(y); break;
    }
    if (group) DoMethod(o, MUIM_Group_ExitChange);
    say(" |"); s = (Object *)l->lh_Head; while ((x = NextObject(&s))) say(" %ld%s", g(x, MUIA_UserData), (Object *)g(x, MUIA_Parent) == o ? "" : "?");
    end();
}
static void numstep(void)
{
    static const LONG v[] = { 0, 1, -1, 5, 50, 100, -100, 250, 99, 7 }; LONG a = v[rnd(10)], b = v[rnd(10)], c = v[rnd(10)]; ULONG op = rnd(12);
    switch (op)
    {
    case 0: case 1: say("value %ld", a); set(o, MUIA_Numeric_Value, a); break;
    case 2: if (a >= g(o, MUIA_Numeric_Max)) break; say("min %ld", a); set(o, MUIA_Numeric_Min, a); break;
    case 3: if (a <= g(o, MUIA_Numeric_Min)) break; say("max %ld", a); set(o, MUIA_Numeric_Max, a); break;
    case 4: say("inc %ld", a); DoMethod(o, MUIM_Numeric_Increase, a); break;
    case 5: say("dec %ld", a); DoMethod(o, MUIM_Numeric_Decrease, a); break;
    case 6: say("reverse"); set(o, MUIA_Numeric_Reverse, rnd(2)); break;
    case 7: say("default %ld", a); set(o, MUIA_Numeric_Default, a); break;
    case 8: say("setdefault"); DoMethod(o, MUIM_Numeric_SetDefault); break;
    case 9: say("v2s %ld %ld = %ld", a, b, (LONG)DoMethod(o, MUIM_Numeric_ValueToScale, a, b)); break;
    case 10: say("s2v %ld %ld %ld = %ld", a, b, c, (LONG)DoMethod(o, MUIM_Numeric_ScaleToValue, a, b, c)); break;
    case 11: say("str %ld = %s", a, (char *)DoMethod(o, MUIM_Numeric_Stringify, a)); break;
    }
    tell(); say(" | v=%ld min=%ld max=%ld def=%ld", g(o, MUIA_Numeric_Value), g(o, MUIA_Numeric_Min), g(o, MUIA_Numeric_Max), g(o, MUIA_Numeric_Default)); end();
}
static void datastep(void)
{
    ULONG id = 1 + rnd(12), op = rnd(6), i; LONG len = 1 + rnd(20); char buf[32]; ULONG *p; for (i = 0; i < 32; i++) buf[i] = 'a' + rnd(26);
    switch (op)
    {
    case 0: case 1: case 2: say("add %ld len %ld = %ld", id, len, DoMethod(o, MUIM_Dataspace_Add, (ULONG)buf, len, id) ? 1L : 0L); break;
    case 3: say("remove %ld = %ld", id, DoMethod(o, MUIM_Dataspace_Remove, id) ? 1L : 0L); break;
    case 4: DoMethod(extra, MUIM_Dataspace_Add, (ULONG)buf, len, id); say("merge"); DoMethod(o, MUIM_Dataspace_Merge, (ULONG)extra); break;
    case 5: if (rnd(6)) break; say("clear"); DoMethod(o, MUIM_Dataspace_Clear); DoMethod(extra, MUIM_Dataspace_Clear); break;
    }
    say(" |"); for (i = 1; i <= 12; i++) { p = (ULONG *)DoMethod(o, MUIM_Dataspace_Find, i); if (p) say(" %ld:%.1s", i, (char *)p); } end();
}
static void notstep(void)
{   /* Text a (o), b (extra): notifications that lead to each other, killed at random */
    ULONG op = rnd(9); Object *a = rnd(2) ? o : extra, *b = rnd(2) ? o : extra; ULONG v = rnd(5); ULONG at = rnd(2) ? MUIA_Selected : MUIA_UserData;
    switch (op)
    {
    case 0: say("notify"); DoMethod(a, MUIM_Notify, at, rnd(2) ? MUIV_EveryTime : v, (ULONG)b, 3, MUIM_Set, MUIA_UserData, rnd(2) ? MUIV_TriggerValue : v); break;
    case 1: say("kill"); say(" %ld", DoMethod(a, MUIM_KillNotify, at) ? 1L : 0L); break;
    case 2: say("killobj"); say(" %ld", DoMethod(a, MUIM_KillNotifyObj, at, (ULONG)b) ? 1L : 0L); break;
    case 3: case 4: case 5: say("set %ld", v); set(a, at, at == MUIA_Selected ? v & 1 : v); break;
    case 6: say("nnset %ld", v); DoMethod(a, MUIM_NoNotifySet, at, v & 1); break;
    case 7: say("find %ld = %s", v, (Object *)DoMethod(win, MUIM_FindUData, v) == o ? "a" : (Object *)DoMethod(win, MUIM_FindUData, v) == extra ? "b" : "-"); break;
    case 8: say("setudata %ld", v); DoMethod(win, MUIM_SetUData, v, MUIA_Selected, rnd(2)); break;
    }
    tell(); say(" | %ld %ld / %ld %ld", g(o, MUIA_UserData), g(o, MUIA_Selected), g(extra, MUIA_UserData), g(extra, MUIA_Selected)); end();
}
static Object *tog(void) { return MUI_NewObject(MUIC_Text, MUIA_Text_Contents, (ULONG)"t", MUIA_Frame, MUIV_Frame_Button, MUIA_InputMode, MUIV_InputMode_Toggle, TAG_DONE); }
#define K(s) (!strcmp(v[1], s))
int main(int c, char **v)
{
    int i, steps = c > 3 ? atoi(v[3]) : 100, open = c > 4 && atoi(v[4]); Object *shown = NULL; ULONG s = 0;
    if (c < 3) return 20;
    seed = atoi(v[2]); f = Open("SYS:b.log", MODE_READWRITE); Seek(f, 0, OFFSET_END); MUIMasterBase = OpenLibrary("muimaster.library", 11);
    for (i = 0; i < 64; i++) { pool[i][0] = 'a' + (i * 7) % 26; pool[i][1] = 'a' + i % 23; pool[i][2] = 0; }
    say("== %s %s", v[1], v[2]); end();
    if (K("list") || K("multi") || K("sorted"))
    {
        o = MUI_NewObject(MUIC_List, MUIA_Frame, MUIV_Frame_InputList, K("sorted") ? MUIA_List_CompareHook : TAG_IGNORE, (ULONG)&ch, TAG_DONE);
        shown = MUI_NewObject(MUIC_Listview, MUIA_Listview_List, (ULONG)o, K("multi") ? MUIA_Listview_MultiSelect : TAG_IGNORE, MUIV_Listview_MultiSelect_Default, TAG_DONE);
        ev(o, MUIA_List_Active);
    }
    else if (K("family")) o = MUI_NewObject(MUIC_Menu, MUIA_Menu_Title, (ULONG)"m", TAG_DONE);
    else if (K("group")) { o = MUI_NewObject(MUIC_Group, MUIA_Group_Child, (ULONG)kid(), TAG_DONE); shown = MUI_NewObject(MUIC_Group, MUIA_Group_Child, (ULONG)o, TAG_DONE); }
    else if (K("numeric")) { shown = o = MUI_NewObject(MUIC_Slider, TAG_DONE); ev(o, MUIA_Numeric_Value); }
    else if (K("data")) { o = MUI_NewObject(MUIC_Dataspace, TAG_DONE); extra = MUI_NewObject(MUIC_Dataspace, TAG_DONE); }
    else if (K("notify")) { o = tog(); extra = tog(); shown = MUI_NewObject(MUIC_Group, MUIA_Group_Child, (ULONG)o, MUIA_Group_Child, (ULONG)extra, TAG_DONE); ev(o, MUIA_UserData); }
    if (!o) { say("no object"); end(); return 20; }
    if (shown)
    {
        win = MUI_NewObject(MUIC_Window, MUIA_Window_Title, (ULONG)"methfuzz", MUIA_Window_LeftEdge, 0, MUIA_Window_TopEdge, 20, MUIA_Window_Width, 300, MUIA_Window_Height, 110, MUIA_Window_RootObject, (ULONG)shown, TAG_DONE);
        app = MUI_NewObject(MUIC_Application, MUIA_Application_Base, (ULONG)"MF", MUIA_Application_Window, (ULONG)win, TAG_DONE); if (!app) return 20;
        if (open) set(win, MUIA_Window_Open, TRUE);
    }
    for (i = 0; i < steps; i++)
    {
        say("%ld ", (LONG)i);
        if (K("family")) famstep(0); else if (K("group")) famstep(1); else if (K("numeric")) numstep(); else if (K("data")) datastep(); else if (K("notify")) notstep(); else liststep();
        if (open && app) DoMethod(app, MUIM_Application_NewInput, (ULONG)&s);
    }
    if (app) { set(win, MUIA_Window_Open, FALSE); MUI_DisposeObject(app); } else { MUI_DisposeObject(o); if (extra) MUI_DisposeObject(extra); }
    say("== end"); end(); Close(f); CloseLibrary(MUIMasterBase); return 0;
}
