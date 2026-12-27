/* clsprobe18: which of MUI 5's lesser classes can be created, their size, type and pictures (needs muimaster.library 20).
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -o clsprobe18 tests/lean/clsprobe18.c
 * Arguments "x N": from class N on.
 * SYS:T16/cls.log (it survives a crash; Slave.mui without its object takes MUI 5 down); an argument: a window per class that opens, one after another at Ctrl-D ("next N" in the log) */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <libraries/mui.h>
#include <intuition/classes.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536;
static FILE *lf;
#define P(...) (fprintf(lf, __VA_ARGS__), fflush(lf))
static const char *names[] = { "Argstring.mui", "Scrmodelist.mui", "Screenmodelist.mui", "Screenmodepanel.mui", "Imagebrowser.mui", "Imagespace.mui", "Aboutpage.mui", "Backgroundadjust.mui",
    "Colorring.mui", "Pubscreenadjust.mui", "Pubscreenlist.mui", "Pubscreenpanel.mui", "Screenspace.mui", "Winborder.mui", "Frimagedisplay.mui", "Popfrimage.mui", "Applist.mui", "Cclist.mui", "Volumelist.mui", "Textdata.mui", "Slave.mui", 0 };
int main(int argc, char **argv)
{
    int i; Object *app; ULONG z = 0;
    if (!(lf = fopen("SYS:T16/cls.log", "w"))) return 20;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 20))) { P("no 20\n"); return 20; }
    P("muimaster %d.%d\n", MUIMasterBase->lib_Version, MUIMasterBase->lib_Revision);
    app = ApplicationObject, MUIA_Application_Base, "CLSP", MUIA_Application_Title, "clsprobe18", End;
    for (i = argc > 2 ? atoi(argv[2]) : 0; names[i]; i++)
    {
        struct MUI_CustomClass *mcc; Object *o, *win = 0; ULONG v = 0; BOOL area = FALSE, group = FALSE; struct IClass *c;
        P("%s\n", names[i]); o = MUI_NewObject((char *)names[i], TAG_DONE);
        if (!o) { P("%-22s no object (error %ld)\n", names[i], MUI_Error()); continue; }
        P("%-22s size %ld, classes:", names[i], (LONG)OCLASS(o)->cl_InstSize);
        for (c = OCLASS(o); c; c = c->cl_Super) { fprintf(lf, " %.30s(%ld)", c->cl_ID ? (char *)c->cl_ID : "?", (LONG)c->cl_InstSize); if (c->cl_ID && !strcmp((char *)c->cl_ID, "Area.mui")) area = TRUE; if (c->cl_ID && !strcmp((char *)c->cl_ID, "Group.mui")) group = TRUE; }
        P("\n");
        if (area && strcmp(names[i], "Aboutpage.mui"))
        {
            win = WindowObject, MUIA_Window_Title, names[i], MUIA_Window_ID, 0, MUIA_Window_LeftEdge, 0, WindowContents, VGroup, Child, o, End, End;
            DoMethod(app, OM_ADDMEMBER, win); SetAttrs(win, MUIA_Window_Open, TRUE, TAG_DONE); GetAttr(MUIA_Window_Open, win, &v);
            if (v) { P("   %ld x %ld, min %ld x %ld def %ld x %ld max %ld x %ld, frame %ld%s\n", (LONG)_width(o), (LONG)_height(o), (LONG)_minwidth(o), (LONG)_minheight(o), (LONG)_defwidth(o), (LONG)_defheight(o), (LONG)_maxwidth(o), (LONG)_maxheight(o), (LONG)(_mleft(o) - _left(o)), group ? " group" : "");
                if (argc == 2) { ULONG s = 0; P("next %d\n", i); for (;;) { DoMethod(app, MUIM_Application_NewInput, &s); if (s) { s = Wait(s | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D); if (s & (SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D)) break; } } } }
            else P("   window does not open (error %ld)\n", MUI_Error());
            SetAttrs(win, MUIA_Window_Open, FALSE, TAG_DONE); DoMethod(app, OM_REMMEMBER, win); MUI_DisposeObject(win);
            if (argc == 2 && (z & SIGBREAKF_CTRL_C)) break;
        }
        else if (!area) MUI_DisposeObject(o);
        (void)mcc;
    }
    P("ready\n"); MUI_DisposeObject(app); CloseLibrary(MUIMasterBase); return 0;
}
