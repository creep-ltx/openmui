/* popscrhook: what MUI's own Popscreen does to its popup window (MUIA_Popobject_WindowHook).
 * A subclass takes the hook that Popscreen's OM_NEW sets, calls it from a hook of its own and
 * prints the window's readable attributes that differ after the call, then opens the popup
 * (with a second public screen, TESTSCR, in the list: Down and Return must choose it).
 * Black-box: works on MUI 3.8 and OpenMUI. Output: RAM:p.log; runs until Ctrl-C.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -I<build>/include -o popscrhook tests/lean/popscrhook.c -lamiga
 */
#include <stdio.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <proto/utility.h>
#include <clib/alib_protos.h>
#include <intuition/classusr.h>
struct Library *MUIMasterBase; ULONG __stack = 32768;
static FILE *f; static struct Hook *theirs; static Object *listview, *list, *str; static char force;
static const struct { ULONG id; const char *name; } at[] = {
    { MUIA_Window_DefaultObject, "DefaultObject" }, { MUIA_Window_ActiveObject, "ActiveObject" },
    { MUIA_Window_RootObject, "RootObject" }, { MUIA_Window_Title, "Title" }, { MUIA_Window_ID, "ID" },
    { MUIA_Window_Activate, "Activate" }, { MUIA_Window_NoMenus, "NoMenus" }, { MUIA_Window_RefWindow, "RefWindow" },
    { MUIA_Window_Width, "Width" }, { MUIA_Window_Height, "Height" }, { MUIA_Window_LeftEdge, "LeftEdge" },
    { MUIA_Window_TopEdge, "TopEdge" }, { MUIA_Window_ScreenTitle, "ScreenTitle" }, { MUIA_Window_PublicScreen, "PublicScreen" },
    { MUIA_Window_Sleep, "Sleep" }, { MUIA_Window_IsSubWindow, "IsSubWindow" }, { MUIA_Window_Menustrip, "Menustrip" },
    { MUIA_UserData, "UserData" }, { MUIA_HelpNode, "HelpNode" }, { MUIA_ObjectID, "ObjectID" } };
#define N (sizeof(at) / sizeof(at[0]))
/* a MUI class has no cl_ID: what the object answers to */
static const char *cid(ULONG v)
{
    static char t[80]; ULONG x = 0, e = 0, d = 0, p = 0;
    if (v < 0x1000 || (v & 1)) return "other";
    e = GetAttr(MUIA_List_Entries, (Object *)v, &x); d = GetAttr(MUIA_Listview_DoubleClick, (Object *)v, &x);
    x = 0; p = GetAttr(MUIA_Listview_List, (Object *)v, &x);
    sprintf(t, "%s%s%s object", e ? "List " : "", d ? "DoubleClick " : "", p ? x == v ? "its-own-list " : x == (ULONG)list ? "has-the-list " : "has-a-list " : ""); return t;
}
static const char *who(ULONG v, Object *win)
{ return v == (ULONG)listview ? "the Listview" : v == (ULONG)list ? "the List" : v == (ULONG)str ? "the String" : v == (ULONG)win ? "the window" : v == (ULONG)-1 ? "none/unread" : v ? cid(v) : "0"; }
static ULONG mine(struct Hook *h __asm("a0"), Object *popup __asm("a2"), Object *win __asm("a1"))
{
    ULONG a[N], b[N], r; unsigned i;
    listview = popup; get(listview, MUIA_Listview_List, &list);
    for (i = 0; i < N; i++) { a[i] = b[i] = -1; get(win, at[i].id, &a[i]); }
    r = theirs ? CallHookPkt(theirs, popup, win) : 0;
    fprintf(f, "window hook: theirs %s, default object before: %s, popup object: %s\n", theirs ? "called" : "none", who(a[0], win), cid((ULONG)listview));
    for (i = 0; i < N; i++) { get(win, at[i].id, &b[i]);
        if (a[i] != b[i]) fprintf(f, "  %s: %s -> %s\n", at[i].name, who(a[i], win), who(b[i], win)); }
    if (force) set(win, MUIA_Window_DefaultObject, force == 'l' ? list : listview);
    fprintf(f, "end\n"); return r;
}
static struct Hook hook = { {0}, (HOOKFUNC)mine };
static ULONG disp(struct IClass *cl __asm("a0"), Object *obj __asm("a2"), Msg msg __asm("a1"))
{
    if (msg->MethodID == OM_SET) { struct TagItem *t = FindTagItem(MUIA_Popobject_WindowHook, ((struct opSet *)msg)->ops_AttrList);
        if (t && t->ti_Data != (ULONG)&hook) theirs = (struct Hook *)t->ti_Data; }
    return DoSuperMethodA(cl, obj, msg);
}
int main(int argc, char **argv)
{
    struct MUI_CustomClass *mcc; Object *app, *win, *pop, *act = NULL, *pw = NULL; ULONG sigs = 0; struct Screen *scr;
    if (argc > 1 && *argv[1] != 'n') force = *argv[1];   /* l: the List, v: the Listview as default object instead */
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 11)) || !(f = fopen("RAM:p.log", "w"))) return 20;
    scr = OpenScreenTags(NULL, SA_LikeWorkbench, TRUE, SA_Behind, TRUE, SA_PubName, (ULONG)"TESTSCR", SA_Title, (ULONG)"TESTSCR", TAG_DONE);
    if (scr) PubScreenStatus(scr, 0);
    if (!(mcc = MUI_CreateCustomClass(NULL, MUIC_Popscreen, NULL, 4, (APTR)disp))) return 20;
    pop = NewObject(mcc->mcc_Class, NULL, MUIA_Popstring_String, (ULONG)(str = StringObject, StringFrame, MUIA_String_Contents, "Workbench", End),
        MUIA_Popstring_Button, (ULONG)PopButton(MUII_PopUp), TAG_DONE);
    app = ApplicationObject, MUIA_Application_Title, "popscrhook", MUIA_Application_Base, "POPSCRHOOK",
        SubWindow, win = WindowObject, MUIA_Window_Title, "popscrhook", MUIA_Window_LeftEdge, 40, MUIA_Window_TopEdge, 30,
            WindowContents, VGroup, Child, pop, End, End, End;
    if (!pop || !app) return 20;
    fprintf(f, "Popscreen sets a window hook: %s\n", theirs ? "yes" : "no");
    set(pop, MUIA_Popobject_WindowHook, &hook); set(win, MUIA_Window_Open, TRUE);
    DoMethod(app, MUIM_Application_InputBuffered); Delay(10);
    DoMethod(pop, MUIM_Popstring_Open); fflush(f); Delay(10); DoMethod(app, MUIM_Application_InputBuffered);
    if (listview) get(listview, MUIA_WindowObject, &pw);
    if (pw) { get(pw, MUIA_Window_ActiveObject, &act); fprintf(f, "popup open, active object: %s\n", who((ULONG)act, pw)); }
    { ULONG a = -1; if (list) get(list, MUIA_List_Active, &a); fprintf(f, "list active before keys: %ld\n", a); fclose(f); }
    while (DoMethod(app, MUIM_Application_NewInput, (ULONG)&sigs) != MUIV_Application_ReturnID_Quit)
        if (sigs && ((sigs = Wait(sigs | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    { char *s = NULL; get(str, MUIA_String_Contents, &s); if ((f = fopen("RAM:p.log", "a"))) { fprintf(f, "string at the end: %s\n", s ? s : "-"); fclose(f); } }
    MUI_DisposeObject(app); MUI_DeleteCustomClass(mcc); if (scr) CloseScreen(scr); CloseLibrary(MUIMasterBase); return 0;
}
