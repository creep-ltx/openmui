/* bars18: Textinputscroll.mcc with the program's own scrollbars (MUIA_Textinputscroll_VertBar, HorizBar), to the text's
 * left and above it, and one with its own.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o bars18 tests/lean/bars18.c
 * SYS:T16/bars.log; the window stays until Ctrl-C with an argument. */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
#define MUIA_Textinput_LeftOffset MCC_TI_ID(105)
static FILE *lf; static Object *app, *win, *v, *h, *t, *u;
#define P(...) (fprintf(lf, __VA_ARGS__), fflush(lf))
static ULONG g(Object *o, ULONG a) { ULONG r = 0x7777; GetAttr(a, o, &r); return r; }
static void show(const char *w) { P("%s: vert first %ld entries %ld visible %ld, horiz first %ld entries %ld visible %ld, top line %ld, left %ld\n", w, g(v, MUIA_Prop_First), g(v, MUIA_Prop_Entries), g(v, MUIA_Prop_Visible), g(h, MUIA_Prop_First), g(h, MUIA_Prop_Entries), g(h, MUIA_Prop_Visible), g(t, MUIA_Textinput_TopLine), g(t, MUIA_Textinput_LeftOffset)); }
static void box(const char *w, Object *o) { P("%s %ld,%ld %ldx%ld\n", w, (LONG)_left(o), (LONG)_top(o), (LONG)_width(o), (LONG)_height(o)); }
static void pump(int n) { ULONG z = 0; while (n--) { DoMethod(app, MUIM_Application_NewInput, &z); if (z) SetSignal(0, z); Delay(1); } }
int main(int argc, char **argv)
{
    static const char text[] = "1\n2\n3\n4\n5\n6 a long line that does not fit the window's width, so that the lower bar has something to do as well\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20";
    ULONG z = 0; if (!(lf = fopen("SYS:T16/bars.log", "w"))) return 20;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) { P("no 19\n"); return 20; }
    v = ScrollbarObject, End; h = ScrollbarObject, MUIA_Group_Horiz, TRUE, End;
    app = ApplicationObject, MUIA_Application_Base, "BARS18", MUIA_Application_Title, "bars18", SubWindow, win = WindowObject, MUIA_Window_Title, "bars18", MUIA_Window_ID, 0, MUIA_Window_Width, 400, MUIA_Window_Height, 200, WindowContents, VGroup,
        Child, h, Child, HGroup, Child, v,
            Child, t = MUI_NewObject("Textinputscroll.mcc", MUIA_Textinputscroll_VertBar, v, MUIA_Textinputscroll_HorizBar, h, MUIA_Textinput_Multiline, TRUE, MUIA_Textinput_WordWrap, 0, MUIA_Textinput_Contents, text, TAG_DONE), End,
        Child, u = MUI_NewObject("Textinputscroll.mcc", MUIA_Textinput_Multiline, TRUE, MUIA_Textinput_Contents, text, TAG_DONE),
        End, End, End;
    P("text %ld own %ld app %ld\n", (LONG)!!t, (LONG)!!u, (LONG)!!app); if (!app) { P("no app\n"); return 20; }
    set(win, MUIA_Window_Open, TRUE); P("open %ld\n", g(win, MUIA_Window_Open)); pump(15);
    box("vert", v); box("horiz", h); box("text", t); box("own", u); show("start");
    set(v, MUIA_Prop_First, 3); pump(5); show("vert 3"); set(h, MUIA_Prop_First, 40); pump(5); show("horiz 40"); set(t, MUIA_Textinput_TopLine, 0); pump(5); show("top 0");
    P("ready\n"); if (argc > 1) while (DoMethod(app, MUIM_Application_NewInput, &z) != (ULONG)MUIV_Application_ReturnID_Quit) if (z && ((z = Wait(z | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    MUI_DisposeObject(app); P("disposed\n"); CloseLibrary(MUIMasterBase); return 0;
}
