/* argstring18: Argstring.mui: a form from a ReadArgs() template, its Contents both ways (needs muimaster.library 20).
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o argstring18 tests/lean/argstring18.c
 * SYS:T16/arg.log; the window stays until Ctrl-C with an argument. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#define A_Contents 0x80429456
#define A_Template 0x80422904
static FILE *lf; static Object *app, *win, *a, *b; static int nc;
#define P(...) (fprintf(lf, __VA_ARGS__), fflush(lf))
static ULONG cf(struct Hook *h __asm("a0"), Object *o __asm("a2"), ULONG *p __asm("a1")) { nc++; P("    told \"%s\"\n", p[0] ? (char *)p[0] : "NULL"); return 0; }
static struct Hook ch = { { NULL, NULL }, (HOOKFUNC)cf, NULL, NULL };
static void show(const char *w, Object *o) { ULONG c = 0x7777, t = 0x7777, k, k2; k = GetAttr(A_Contents, o, &c); k2 = GetAttr(A_Template, o, &t); P("%s: contents %ld \"%s\", template %ld \"%s\"\n", w, k, c && c != 0x7777 ? (char *)c : "-", k2, t && t != 0x7777 ? (char *)t : "-"); }
static void tree(Object *o, int d) { struct List *l = 0; Object *s = 0, *c; char *n = (char *)OCLASS(o)->cl_ID; ULONG t = 0;
    P("%*s%s %ldx%ld", d * 2 + 2, "", n ? n : "?", (LONG)_width(o), (LONG)_height(o)); if (n && !strcmp(n, "Text.mui") && GetAttr(MUIA_Text_Contents, o, &t) && t) P(" \"%s\"", (char *)t); if (n && !strcmp(n, "String.mui")) { GetAttr(MUIA_String_Contents, o, &t); P(" \"%s\"", t ? (char *)t : "NULL"); t = 0; GetAttr(MUIA_String_Accept, o, &t); if (t) P(" accept %s", (char *)t); }
    if (n && !strcmp(n, "Image.mui")) { GetAttr(MUIA_Selected, o, &t); P(" selected %ld", t); } P("\n");
    if (GetAttr(MUIA_Group_ChildList, o, (ULONG *)&l) && l && d < 6) { s = (Object *)l->lh_Head; while ((c = NextObject(&s))) tree(c, d + 1); } }
static void pump(int n) { ULONG z = 0; while (n--) { DoMethod(app, MUIM_Application_NewInput, &z); if (z) SetSignal(0, z); Delay(1); } }
int main(int argc, char **argv)
{
    ULONG z = 0; if (!(lf = fopen("SYS:T16/arg.log", "w"))) return 20;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 20))) { P("no 20\n"); return 20; }
    app = ApplicationObject, MUIA_Application_Base, "ARG18", MUIA_Application_Title, "argstring18", SubWindow, win = WindowObject, MUIA_Window_Title, "argstring18", MUIA_Window_ID, 0, MUIA_Window_Width, 400, WindowContents, VGroup,
        Child, a = MUI_NewObject("Argstring.mui", A_Template, "NAME/A,COUNT/K/N,ALL/S,TO=AS/K,FILES/M,REST/F", A_Contents, "\"my file\" COUNT 12 ALL TO ram:x", TAG_DONE),
        Child, b = MUI_NewObject("Argstring.mui", A_Template, "FROM,QUICK/T", TAG_DONE), End, End, End;
    if (!app) { P("no app %ld\n", MUI_Error()); return 20; }
    show("made", a); show("made 2", b);
    SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); pump(5); P("open %d\n", (int)!!_win(a)); tree(a, 0); tree(b, 0); show("open", a);
    DoMethod(a, MUIM_Notify, A_Contents, MUIV_EveryTime, app, 3, MUIM_CallHook, &ch, MUIV_TriggerValue);
    SetAttrs(a, A_Contents, "other COUNT 3", TAG_DONE); show("set contents", a); tree(a, 0);
    SetAttrs(a, A_Contents, "", TAG_DONE); show("set empty", a);
    SetAttrs(a, A_Contents, "x COUNT bad", TAG_DONE); show("not a number", a);
    SetAttrs(a, A_Contents, "one two three \"fo ur\"", TAG_DONE); show("many", a);
    SetAttrs(b, A_Template, "NEW/K,NUM/N,YES/S", TAG_DONE); show("new template", b); pump(5); tree(b, 0); SetAttrs(b, A_Contents, "NEW a YES", TAG_DONE); show("its contents", b);
    P("ready\n"); if (argc > 1) while (DoMethod(app, MUIM_Application_NewInput, &z) != (ULONG)MUIV_Application_ReturnID_Quit) if (z && ((z = Wait(z | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    show("last", a); show("last 2", b); MUI_DisposeObject(app); P("disposed\n"); CloseLibrary(MUIMasterBase); return 0;
}
