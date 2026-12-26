/* reopen: the outer size a window gets when it is closed and opened again after its contents
 * or the user changed its size while it was open. "low": the contents' largest size below the
 * window's; "high": their smallest size above it; "free": back to stretchable. */
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>
struct Library *MUIMasterBase;
unsigned long __stack = 65536;
static Object *app, *win, *grp, *cur;
static void show(const char *s)
{
    struct Window *w = 0;
    ULONG sig = 0;
    int i;
    for (i = 0; i < 6; i++) { DoMethod(app, MUIM_Application_NewInput, (ULONG)&sig); Delay(3); }
    get(win, MUIA_Window_Window, &w);
    if (w) printf(" %s %dx%d", s, w->Width, w->Height); else printf(" %s closed", s);
}
static Object *box(int fw, int fh)
{
    if (fw) return RectangleObject, MUIA_FixWidth, fw, MUIA_FixHeight, fh, End;
    return RectangleObject, End;
}
static void put(Object *n)
{
    Object *old = cur;
    DoMethod(grp, MUIM_Group_InitChange); DoMethod(grp, OM_REMMEMBER, old);
    DoMethod(grp, OM_ADDMEMBER, n); DoMethod(grp, MUIM_Group_ExitChange);
    MUI_DisposeObject(old); cur = n;
}
static void op(int c)
{
    struct Window *w = 0;
    switch (c) {
    case 'o': set(win, MUIA_Window_Open, TRUE); show("open"); break;
    case 'c': set(win, MUIA_Window_Open, FALSE); break;
    case 'l': put(box(80, 40)); show("low"); break;
    case 'h': put(box(330, 170)); show("high"); break;
    case 'f': put(box(0, 0)); show("free"); break;
    case 'u': get(win, MUIA_Window_Window, &w); if (w) SizeWindow(w, 30, 20); show("user+30+20"); break;
    case 'r': set(win, MUIA_Window_Height, 130); break;
    case 'i': set(app, MUIA_Application_Iconified, TRUE); Delay(10); set(app, MUIA_Application_Iconified, FALSE); show("icon"); break;
    }
}
int main(void)
{
    static const char *seq[] = { "oco", "olco", "olcfo", "olfco", "ohco", "ohfco", "ohcfo", "ouco", "oulfco", "oulcfo", "ouhfco",
        "olufco", "olfuco", "olicfo", "olfi", "oui", "oucro", "olfcoco", "oucoco", 0 };
    int k, i;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19))) return 20;
    for (k = 0; k < 4; k++) for (i = 0; seq[i]; i++) {
        const char *p;
        /* 0 pixel sizes, 1 default sizes, 2 a share of the screen, 3 pixel sizes and a window id */
        app = ApplicationObject, MUIA_Application_Base, "REOPEN",
            SubWindow, win = WindowObject, MUIA_Window_Title, "reopen", MUIA_Window_LeftEdge, 20, MUIA_Window_TopEdge, 12,
                k == 1 ? TAG_IGNORE : MUIA_Window_Width, k == 2 ? MUIV_Window_Width_Screen(40) : 260,
                k == 1 ? TAG_IGNORE : MUIA_Window_Height, k == 2 ? MUIV_Window_Height_Screen(50) : 150,
                k == 3 ? MUIA_Window_ID : TAG_IGNORE, 0x52454f00 + i,
                WindowContents, grp = VGroup, Child, cur = box(0, 0), End, End, End;
        if (!app) { printf("no app\n"); return 20; }
        printf("%d %-8s", k, seq[i]);
        for (p = seq[i]; *p; p++) op(*p);
        printf("\n"); fflush(stdout);
        MUI_DisposeObject(app);
    }
    CloseLibrary(MUIMasterBase); return 0;
}
