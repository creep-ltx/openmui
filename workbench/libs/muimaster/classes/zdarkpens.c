/* The dark screen module (modules.h): the default pens a window borrows
 * from a dark screen palette (a terminal theme written to the Workbench,
 * pen 0 near black). Followed like MUI 3.9, they give a black background
 * and a Shadow edge that matches it. The window loads the module only for
 * a screen whose Background is darker than SURFACE_FLOOR in every gun
 * (window.h); other screens keep their pens as MUI 3.8 draws them.
 *
 * The rule: each pen that borrows the screen is moved by the same step in
 * every gun, so its hue stays. The Background's brightest gun goes up to
 * SURFACE_FLOOR and, while its luminance is under LUMA_FLOOR, further. The
 * button face (ButtonBack) is drawn FACE_STEP above the Background, Shine
 * exactly EDGE_STEP above the face (a dark screen's own Shine is often its
 * bright text colour), Shadow at least EDGE_STEP below the Background.
 * Shine and Shadow are moved only when the Background was. */
#include <exec/types.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "prefs.h"
#include "modules.h"
#include "classes/window.h"

extern struct Library *MUIMasterBase;

#define EDGE_STEP 0x30
#define LUMA_FLOOR (0x2cUL * 0x2c * 10000) /* about 1.5:1 to black */
#define FACE_STEP 0x18

static LONG GunMax(const ULONG *c)
{
    ULONG m = c[0] > c[1] ? c[0] : c[1];
    return (LONG)((m > c[2] ? m : c[2]) >> 24);
}

static ULONG GunLuma(const ULONG *c)
{
    ULONG r = c[0] >> 24, g = c[1] >> 24, b = c[2] >> 24;
    return 2126 * r * r + 7152 * g * g + 722 * b * b;
}

/* Add d to each gun, clamped; TRUE when a gun changed. */
static BOOL GunAdd(ULONG *c, LONG d)
{
    BOOL changed = FALSE;
    int i;

    for (i = 0; i < 3; i++)
    {
        LONG v = (LONG)(c[i] >> 24) + d;
        ULONG n = (ULONG)(v < 0 ? 0 : v > 255 ? 255 : v) * 0x01010101;

        changed |= n != c[i];
        c[i] = n;
    }
    return changed;
}

/* TRUE when the settings' pen (MPEN_*) is the screen's own (a PST_SYS
 * spec, the default for Shine, Background and Shadow) */
static BOOL Borrows(Object *obj, int pen)
{
    CONST_STRPTR pref = muiGlobalInfo(obj)->mgi_Prefs->mui_pens[pen];

    return (pref[0] ? pref[0]
        : MUIMB(MUIMasterBase)->defaultPens[pen].buf[0]) == PST_SYS;
}

static ULONG LiftRGB(const ULONG *c)
{
    return LIFT_RGB | ((c[0] >> 8) & 0xff0000) | ((c[1] >> 16) & 0xff00)
        | (c[2] >> 24);
}

/* rgb: shine, background, shadow guns */
static ULONG darkpens_lift(Object *obj, struct MUI_RenderInfo *mri,
    ULONG *rgb)
{
    ULONG lifted, face[3];
    LONG m;

    if (!Borrows(obj, MPEN_BACKGROUND)
        || !GunAdd(rgb + 3, SURFACE_FLOOR - GunMax(rgb + 3)))
        return 0;
    while (GunLuma(rgb + 3) < LUMA_FLOOR && GunAdd(rgb + 3, 4))
        ;
    lifted = 1UL << MPEN_BACKGROUND;
    face[0] = rgb[3], face[1] = rgb[4], face[2] = rgb[5];
    GunAdd(face, FACE_STEP);
    mri->mri_Tail->WindowBackRGB = LiftRGB(rgb + 3);
    mri->mri_Tail->ButtonBackRGB = LiftRGB(face);
    m = GunMax(rgb + 3) + FACE_STEP + EDGE_STEP;
    if (Borrows(obj, MPEN_SHINE) && GunAdd(rgb, m - GunMax(rgb)))
        lifted |= 1UL << MPEN_SHINE;
    m = GunMax(rgb + 3) - EDGE_STEP;
    if (Borrows(obj, MPEN_SHADOW) && GunMax(rgb + 6) > m
        && GunAdd(rgb + 6, m - GunMax(rgb + 6)))
        lifted |= 1UL << MPEN_SHADOW;
    return lifted;
}

/* Not static: tests/check_window_pens.py finds the table by its name. */
const struct ZuneDarkpensModule darkpens_module = { darkpens_lift };

BOOPSI_DISPATCHER(IPTR, Zdarkpens_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
        return (IPTR)&darkpens_module;
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zdarkpens_desc =
{
    MUIC_Zdarkpens,
    ROOTCLASS,
    0,
    (void *) Zdarkpens_Dispatcher
};
