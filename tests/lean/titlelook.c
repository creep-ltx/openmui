/* titlelook: the extra title bar gadgets (Popup, Prefs, Snapshot, Iconify)
 * with a theme program's pictures ("tbiclass": ReFrame, VisualPrefs,
 * titlebar.image) or, without one, our own drawings. Opens two windows with
 * all four, prints each border gadget's box and whether it has a picture,
 * and waits for Ctrl-C or for the first window's close gadget; the mouse
 * does the rest. The output goes to RAM:titlelook.log, readable while it runs.
 * Argument N: open and close N times first and print the
 * memory that did not come back.
 * Build: as borderarrows.c. Writes ENV:OpenMUI/TITLELOOK.prefs.
 */
#include <stdio.h>
#include <stdlib.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include "classes/configdata.h"

struct Library *MUIMasterBase;
static FILE *out;
ULONG __stack = 65536;
#define MO(name, ...) ({ ULONG t[] = {__VA_ARGS__}; \
    MUI_NewObjectA(name, (struct TagItem *)t); })

static Object *window(const char *title, LONG x, LONG y, ULONG id)
{
    return MO(MUIC_Window, MUIA_Window_Title, (ULONG)title, MUIA_Window_ID, id,
        MUIA_Window_LeftEdge, x, MUIA_Window_TopEdge, y,
        MUIA_Window_Width, 260, MUIA_Window_Height, 80,
        MUIA_Window_RootObject, (ULONG)MO(MUIC_Rectangle, TAG_DONE), TAG_DONE);
}

static void boxes(Object *win)
{
    struct Window *w = NULL;
    struct Gadget *g;
    get(win, MUIA_Window_Window, &w);
    if (!w)
        return;
    fprintf(out, "%s: window %d,%d %dx%d, title bar %d\n", w->Title, w->LeftEdge,
        w->TopEdge, w->Width, w->Height, w->BorderTop);
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (g->TopEdge < w->BorderTop && (g->Flags & GFLG_RELRIGHT))
            fprintf(out, "  %s %d,%d %dx%d%s\n",
                g->GadgetType & GTYP_SYSGADGET ? "system" : "ours",
                w->LeftEdge + w->Width - 1 + g->LeftEdge,
                w->TopEdge + g->TopEdge, g->Width, g->Height,
                !(g->GadgetType & GTYP_SYSGADGET) && g->GadgetRender
                ? " picture" : "");
}

int main(int argc, char **argv)
{
    Object *app, *a, *b, *c;
    ULONG sigs = 0, before = 0;
    int i, n = argc > 1 ? atoi(argv[1]) : 0;

    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 19)))
        return 20;
    if (!(out = fopen("RAM:titlelook.log", "w")))
        return 20;
    UnLock(CreateDir("ENV:OpenMUI"));  /* there already: no lock, harmless */
    c = MO(MUIC_Configdata, TAG_DONE);
    DoMethod(c, MUIM_Configdata_SetULong, MUICFG_Window_Buttons,
        MUIV_Window_Button_Popup | MUIV_Window_Button_MUI
        | MUIV_Window_Button_Snapshot | MUIV_Window_Button_Iconify);
    DoMethod(c, MUIM_Configdata_Save, "ENV:OpenMUI/TITLELOOK.prefs");
    MUI_DisposeObject(c);
    a = window("First window", 40, 40, 0x54494131);
    b = window("Second", 40, 150, 0);
    app = MO(MUIC_Application, MUIA_Application_SingleTask, TRUE,
        MUIA_Application_Base, (ULONG)"TITLELOOK",
        MUIA_Application_Title, (ULONG)"titlelook",
        MUIA_Application_Window, (ULONG)a, MUIA_Application_Window, (ULONG)b,
        TAG_DONE);
    if (!app)
        return 20;
    DoMethod(a, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, app, 2,
        MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    for (i = 0; i < n + 3; i++)
    {
        if (i == 3)
            before = AvailMem(MEMF_ANY);
        set(a, MUIA_Window_Open, TRUE);
        set(b, MUIA_Window_Open, TRUE);
        set(b, MUIA_Window_Open, FALSE);
        set(a, MUIA_Window_Open, FALSE);
    }
    if (n)
        fprintf(out, "%d opens: %ld bytes not back\n", n,
            (long)(before - AvailMem(MEMF_ANY)));
    set(b, MUIA_Window_Open, TRUE);
    set(a, MUIA_Window_Open, TRUE);
    boxes(a);
    boxes(b);
    fclose(out);
    while (DoMethod(app, MUIM_Application_NewInput, &sigs)
        != MUIV_Application_ReturnID_Quit)
        if (sigs)
        {
            sigs = Wait(sigs | SIGBREAKF_CTRL_C);
            if (sigs & SIGBREAKF_CTRL_C)
                break;
        }
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    return 0;
}
