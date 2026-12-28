/* psipens: MUIA_Penadjust_PSIMode (MUI 3.8): the pen editor with the system pens. Three
 * editors: PSIMode as made, PSIMode told s7, PSIMode told m3 (not a system pen: ignored); prints each
 * one's specification and register page (RAM:x.log); runs until Ctrl-C.
 *   m68k-amigaos-gcc -m68000 -noixemul -Os -s -I<build>/include -o psipens tests/lean/psipens.c -lamiga
 */
#include <stdio.h>
#include <string.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#ifndef MUIA_Penadjust_Spec
#define MUIA_Penadjust_Spec (MUIB_ZUNE | 0x00001f00) /* OpenMUI's own, private; MUI 3.8 answers get 0 */
#endif
struct Library *MUIMasterBase; ULONG __stack = 32768;
int main(void)
{
    static const char *told[] = { NULL, "s7", "m3" }; Object *a, *w, *p[3]; ULONG sig = 0; int i; FILE *f;
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 11))) return 20;
    for (i = 0; i < 3; i++) p[i] = MUI_NewObject(MUIC_Penadjust, MUIA_Penadjust_PSIMode, TRUE, TAG_DONE);
    a = ApplicationObject, MUIA_Application_Base, "PSIPENS", SubWindow, w = WindowObject, MUIA_Window_Title, "psipens",
        MUIA_Window_Height, MUIV_Window_Height_Visible(90), WindowContents, HGroup, Child, p[0], Child, p[1], Child, p[2], End, End, End;
    if (!a) return 20;
    f = fopen("RAM:x.log", "w");
    for (i = 0; i < 3; i++)
    {
        struct MUI_PenSpec s = { { 0 } }, *g = NULL; ULONG page = 99, ok;
        if (told[i]) { strcpy((char *)s.buf, told[i]); set(p[i], MUIA_Penadjust_Spec, &s); }
        ok = GetAttr(MUIA_Penadjust_Spec, p[i], (ULONG *)&g); get(p[i], MUIA_Group_ActivePage, &page);
        fprintf(f, "told %s: get %ld '%s', page %ld\n", told[i] ? told[i] : "-", ok, ok && g ? (char *)g->buf : "", page);
    }
    fclose(f); set(w, MUIA_Window_Open, TRUE);
    while (DoMethod(a, MUIM_Application_NewInput, (ULONG)&sig) != MUIV_Application_ReturnID_Quit)
        if (sig && ((sig = Wait(sig | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C)) break;
    MUI_DisposeObject(a); CloseLibrary(MUIMasterBase); return 0;
}
