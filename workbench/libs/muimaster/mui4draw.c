/* What only windows with MUI 4 settings draw (modules.h): the text colours
 * of the font presets (MUICFG_FontPen_*), the frames' tints and opacity
 * (MUICFG_FrameTint_*) and the backgrounds' brightness and centred
 * pictures (MUICFG_BackgroundMod_*), #14. Built as the module
 * Zmui4draw.mui (classes/zmui4draw.c), which the library loads at the
 * setup of a window whose settings have such an item (mui4_draw). Without
 * it, or without memory, text keeps the normal text pen. */
#include <exec/types.h>
#include <exec/memory.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "prefs.h"
#include "textengine.h"
#include "modules.h"
#include "frame.h"
#include "imspec.h"
#include "imspec_intern.h"
#include "datatypescache.h"
#include "classes/area.h"
#include "classes/window.h"
#include "classes/configdata.h"

extern struct Library *MUIMasterBase;

/* pct percent of colour a over colour b, both 0xRRGGBB */
static ULONG mui4_blend(ULONG a, ULONG b, ULONG pct)
{
    ULONG out = 0;
    int sh;

    for (sh = 16; sh >= 0; sh -= 8)
        out |= (((a >> sh) & 0xff) * pct + ((b >> sh) & 0xff) * (100 - pct))
            / 100 << sh;
    return out;
}

/* 0xRRGGBB of three 32-bit channels */
static ULONG mui4_rgb(const ULONG *c)
{
    return ((c[0] >> 8) & 0xff0000) | ((c[1] >> 16) & 0xff00) | (c[2] >> 24);
}

static ULONG mui4_pen_rgb(struct MUI_RenderInfo *mri, ULONG pen)
{
    ULONG c[3];

    GetRGB32(mri->mri_Colormap, pen, 1, c);
    return mui4_rgb(c);
}

/* "rRRRRRRRR,GGGGGGGG,BBBBBBBB", the penspec of 0xRRGGBB, at s */
static void mui4_rgb_spec(char *s, ULONG rgb)
{
    static const char hex[] = "0123456789abcdef";
    int sh, i;

    *s++ = 'r';
    for (sh = 16; sh >= 0; sh -= 8)
    {
        for (i = 0; i < 8; i++)
            *s++ = hex[(rgb >> (sh + (i & 1 ? 0 : 4))) & 15];
        *s++ = sh ? ',' : 0;
    }
}

/* The frame tints (MUICFG_FrameTint_*, "<penspec>[/<opacity 0-100>]"):
 * the tint over the window background at opacity percent, the tint
 * itself at 100 (the default); opacity 0 hides the frame, a tint-less
 * opacity changes nothing else */
static void mui4_open_frame_pens(Object *obj, struct MUI_RenderInfo *mri)
{
    LONG *fontpen = mri->mri_Tail->FontPen;
    struct MUI_PenSpec ps;
    CONST_STRPTR spec;
    ULONG i, n, opacity;
    LONG pen;

    for (i = 1; i <= 12; i++)
    {
        if (!(spec = (CONST_STRPTR)DoMethod(
                muiGlobalInfo(obj)->mgi_Configdata,
                MUIM_Configdata_GetString, MUICFG_FrameTint_Button + i - 1))
            || !spec[0])
            continue;
        for (n = 0; spec[n] && spec[n] != '/' && n < sizeof(ps.buf) - 1; n++)
            ps.buf[n] = spec[n];
        ps.buf[n] = 0;
        opacity = 100;
        if (spec[n] == '/')
            for (opacity = 0, n++; spec[n] >= '0' && spec[n] <= '9'; n++)
                opacity = opacity * 10 + spec[n] - '0';
        if (opacity == 0)
            fontpen[7] |= 1 << (16 + i);
        else if (ps.buf[0])
        {
            if (opacity < 100)
            {
                struct MUI_PenSpec_intern in;
                ULONG rgb;

                /* An RGB tint is blended as given: read back from its
                 * pen it is the screen's nearest colour, and the blend
                 * of that lands on another pen than the tint's own */
                if (zune_pen_spec_to_intern(&ps, &in)
                    && in.p_type == PST_RGB)
                    rgb = mui4_rgb((const ULONG *)&in.p_rgb);
                else if ((pen = MUI_ObtainPen(mri, &ps, 0)) != -1)
                {
                    rgb = mui4_pen_rgb(mri, MUIPEN(pen));
                    MUI_ReleasePen(mri, pen);
                }
                else
                    continue;
                mui4_rgb_spec((char *)ps.buf, mui4_blend(rgb,
                    mui4_pen_rgb(mri, mri->mri_Pens[MPEN_BACKGROUND]),
                    opacity));
            }
            if ((pen = MUI_ObtainPen(mri, &ps, 0)) == -1)
                continue;
            fontpen[7 + i] = pen;
            fontpen[7] |= 1 << i;
        }
    }
    if (fontpen[7])
        mri->mri_Flags |= MRIF_FRAMETINTS;
}

/* The colours' pens, once per window setup: drawing looks them up by the
 * preset the object keeps in mad_Flags2, no parent walk, no spec parsed per
 * text. They are kept behind the render info's tail, which is replaced by a
 * longer one the first time (MRIF_FONTPENS) and stays so until the window
 * is disposed; at setup nobody holds a pointer into it. */
static void mui4_open_pens(Object *obj, struct MUI_RenderInfo *mri)
{
    LONG *fontpen;
    CONST_STRPTR spec;
    LONG pen;
    int i;

    if (!(mri->mri_Flags & MRIF_FONTPENS))
    {
        struct MUI_RenderInfoTail *tail = AllocVec(sizeof(*tail)
            + 20 * sizeof(LONG), MEMF_ANY | MEMF_CLEAR);

        if (!tail)
            return;
        CopyMem(mri->mri_Tail, tail, sizeof(*tail));
        FreeVec(mri->mri_Tail);
        mri->mri_Tail = tail;
        mri->mri_Flags |= MRIF_FONTPENS;
    }
    fontpen = mri->mri_Tail->FontPen;
    for (i = 1; i <= 6; i++)
        if ((spec = (CONST_STRPTR)DoMethod(muiGlobalInfo(obj)->mgi_Configdata,
                MUIM_Configdata_GetString, MUICFG_FontPen_Normal + i - 1))
            && spec[0]
            && (pen = MUI_ObtainPen(mri, (struct MUI_PenSpec *)spec, 0)) != -1)
        {
            fontpen[i] = pen;
            fontpen[0] |= 1 << i;
        }
    mui4_open_frame_pens(obj, mri);
    /* the pictures of the register and the list cursor */
    {
        const struct MUI_FrameSpec_intern *frames =
            muiGlobalInfo(obj)->mgi_Prefs->frames;

        if (frames[MUIV_Frame_Register].type >= FST_CUSTOM1)
            mri->mri_Flags |= MRIF_REGISTERPIC;
        if (frames[MUIV_Frame_RegisterTab].type >= FST_CUSTOM1
            || frames[MUIV_Frame_ListCursor].type >= FST_CUSTOM1)
            mri->mri_Flags |= MRIF_PICFRAMES;
    }
}

static void mui4_close_pens(struct MUI_RenderInfo *mri)
{
    LONG *fontpen = mri->mri_Tail->FontPen;
    int i;

    for (i = 1; i <= 6; i++)
        if (fontpen[0] & (1 << i))
            MUI_ReleasePen(mri, fontpen[i]);
    fontpen[0] = 0;
    for (i = 1; i <= 12; i++)
        if (fontpen[7] & (1 << i))
            MUI_ReleasePen(mri, fontpen[7 + i]);
    fontpen[7] = 0;
    mri->mri_Flags &= ~(MRIF_FRAMETINTS | MRIF_BGCENTRE | MRIF_PICFRAMES
        | MRIF_REGISTERPIC);
}

/* The font preset (1 Normal .. 6 Big) whose colour the object takes, kept
 * in mad_Flags2 (MADF2_FONTPEN). Found as its font is: its own preset, or
 * its parent's (set up first), Normal under the window. Other presets and
 * TextFont pointers: 0, none. */
static void mui4_area_setup(Object *obj)
{
    struct MUI_AreaData *data = muiAreaData(obj);
    IPTR preset = data->mad_FontPreset;
    ULONG i = 0;

    if (preset == MUIV_Font_Inherit)
        i = _parent(obj) != NULL && _parent(obj) != _win(obj)
            ? (muiAreaData(_parent(obj))->mad_Flags2 & MADF2_FONTPEN)
                >> MADF2_FONTPEN_SHIFT
            : -MUIV_Font_Normal;
    else if (preset >= MUIV_Font_Big)   /* -6 .. -1 */
        i = -preset;
    data->mad_Flags2 = (data->mad_Flags2 & ~MADF2_FONTPEN)
        | (i << MADF2_FONTPEN_SHIFT);
}

/* The pen for text in the text pen: the colour of the object's preset, or
 * the text pen when the window has none for it */
static ULONG mui4_font_pen(Object *obj)
{
    struct MUI_RenderInfo *mri = muiRenderInfo(obj);
    ULONG i = (muiAreaData(obj)->mad_Flags2 & MADF2_FONTPEN)
        >> MADF2_FONTPEN_SHIFT;

    return (mri->mri_Flags & MRIF_FONTPENS)
        && (mri->mri_Tail->FontPen[0] & (1 << i))
        ? MUIPEN(mri->mri_Tail->FontPen[i]) : _pens(obj)[MPEN_TEXT];
}

/* Text drawn in the text pen in mui4_font_pen; highlight pens are left
 * alone. FgPen is a signed BYTE: compared unsigned, pens >= 128 match. */
static void mui4_text_draw(ZText *text, Object *obj, WORD left, WORD right,
    WORD top)
{
    struct RastPort *rp = _rp(obj);
    ULONG text_pen = _pens(obj)[MPEN_TEXT], pen;

    if ((UBYTE)rp->FgPen != text_pen
        || (pen = mui4_font_pen(obj)) == text_pen)
    {
        zune_text_draw_plain(text, obj, left, right, top);
        return;
    }
    SetAPen(rp, pen);
    zune_text_draw_plain(text, obj, left, right, top);
    SetAPen(rp, text_pen);
}

/* A frame in its tint: shine and shadow lines in the tint's pen; a hidden
 * one (opacity 0) is not drawn. Frames other than the twelve configured
 * ones (MUIA_Frame given as a string spec) are drawn as they are. */
static void mui4_frame_draw(Object *obj, const struct ZuneFrameGfx *zframe,
    struct dt_frame_image *frame_img,
    const struct MUI_FrameSpec_intern *framespec, WORD l, WORD t, WORD w,
    WORD h)
{
    struct MUI_RenderInfo *mri = muiRenderInfo(obj);
    const struct MUI_FrameSpec_intern *frames =
        muiGlobalInfo(obj)->mgi_Prefs->frames;
    LONG *fontpen = mri->mri_Tail->FontPen;
    UWORD pens[MPEN_COUNT], *save = mri->mri_Pens;

    if (framespec >= frames + 1 && framespec <= frames + 12)
    {
        ULONG i = framespec - frames;

        if (fontpen[7] & (1 << (16 + i)))
            return;
        if (fontpen[7] & (1 << i))
        {
            CopyMem(save, pens, sizeof(pens));
            pens[MPEN_SHINE] = pens[MPEN_HALFSHINE] = pens[MPEN_HALFSHADOW]
                = pens[MPEN_SHADOW] = MUIPEN(fontpen[7 + i]);
            mri->mri_Pens = pens;
        }
    }
    ZFRAME_DRAW(zframe, frame_img, mri, l, t, w, h);
    mri->mri_Pens = save;
}

/* A configured background with MUI 4 modifiers (MUICFG_BackgroundMod_*):
 * brightness (bits 0-6) turns a colour into the window background that
 * many percent toward white; bit 7 centres a picture in the object
 * (MRIF_BGCENTRE, mui4_bg_draw). NULL: no modifier, set up as usual. */
static struct MUI_ImageSpec_intern *mui4_bg_setup(ULONG img,
    CONST_STRPTR desc, struct MUI_RenderInfo *mri)
{
    ULONG mod = DoMethod(muiGlobalInfo(mri->mri_WindowObject)->mgi_Configdata,
        MUIM_Configdata_GetULong, MUICFG_BackgroundMod_Window + img);
    struct MUI_ImageSpec_intern *spec;
    char buf[2 + 28];

    if ((mod & 0x7f) && desc[0] == '2' && desc[1] == ':')
    {
        ULONG rgb = mui4_pen_rgb(mri, mri->mri_Pens[MPEN_BACKGROUND]);

        buf[0] = '2';
        buf[1] = ':';
        mui4_rgb_spec(buf + 2, mui4_blend(0xffffff, rgb,
            (mod & 0x7f) > 100 ? 100 : mod & 0x7f));
        return zune_imspec_setup((IPTR)buf, mri);
    }
    if (!(mod & 0x80) || !(spec = zune_imspec_setup((IPTR)desc, mri)))
        return NULL;
    if (spec->type == IST_BITMAP)
    {
        spec->u.bitmap.centre = TRUE;
        mri->mri_Flags |= MRIF_BGCENTRE;
    }
    return spec;
}

/* Area's background: a centred picture's offsets are its column and row
 * at msg->left/top with the picture mid-object */
static void mui4_bg_draw(Object *obj, struct MUI_ImageSpec_intern *bg,
    struct MUIP_DrawBackground *msg, LONG state, LONG ox, LONG oy)
{
    LONG xo = msg->xoffset, yo = msg->yoffset;

    if (bg->type == IST_BITMAP && bg->u.bitmap.centre && bg->u.bitmap.dt)
    {
        xo = msg->left - (_mleft(obj)
            + (_mwidth(obj) - dt_width(bg->u.bitmap.dt)) / 2);
        yo = msg->top - (_mtop(obj)
            + (_mheight(obj) - dt_height(bg->u.bitmap.dt)) / 2);
    }
    zune_imspec_draw_at(bg, muiRenderInfo(obj), msg->left, msg->top,
        msg->width, msg->height, xo, yo, state, ox, oy);
}

/* Zune-drawn menus (menu.c): a theme converted from MUI 4 has a
 * background for them (MUICFG_Background_Menu), one for the highlighted
 * entry (MUICFG_Background_MenuActive) and a picture frame
 * (MUICFG_Frame_Menu, a custom frame after the conversion). They are drawn
 * with the render info of the root object of the menu's window, its
 * RastPort pointed at the menu window for the call. */
struct Mui4MenuArt
{
    Object *obj;
    struct MUI_ImageSpec_intern *spec[2];   /* background, highlighted */
    struct MUI_FrameSpec_intern frame;      /* type 0: no picture frame */
};

static CONST_STRPTR mui4_menu_string(Object *obj, ULONG id, CONST_STRPTR def)
{
    CONST_STRPTR s = (CONST_STRPTR)DoMethod(
        muiGlobalInfo(obj)->mgi_Configdata, MUIM_Configdata_GetString, id);

    return s && s[0] ? s : def;
}

static void mui4_menu_close(APTR a)
{
    struct Mui4MenuArt *art = a;
    int i;

    for (i = 0; i < 2; i++)
        if (art->spec[i])
        {
            zune_imspec_hide(art->spec[i]);
            zune_imspec_cleanup(art->spec[i]);
        }
    FreeVec(art);
}

/* NULL (the stock menu) unless the settings have a menu background or a
 * menu picture frame */
static APTR mui4_menu_open(struct Window *wnd)
{
    Object *obj = (Object *)XGET((Object *)wnd->UserData,
        MUIA_Window_RootObject);
    struct Mui4MenuArt *art;
    CONST_STRPTR back, frame;
    int i;

    if (!obj || !muiRenderInfo(obj)
        || !(art = AllocVec(sizeof(*art), MEMF_CLEAR)))
        return NULL;
    art->obj = obj;
    back = mui4_menu_string(obj, MUICFG_Background_Menu, NULL);
    frame = mui4_menu_string(obj, MUICFG_Frame_Menu, NULL);
    if (!frame || !zune_frame_spec_to_intern(frame, &art->frame)
        || art->frame.type < FST_CUSTOM1)
        art->frame.type = 0;
    if (back || art->frame.type)
        for (i = 0; i < 2; i++)
        {
            /* MUI 4's defaults where the theme sets only one of them */
            art->spec[i] = zune_imspec_setup(i ? (IPTR)mui4_menu_string(obj,
                MUICFG_Background_MenuActive, (CONST_STRPTR)"2:m6")
                : back ? (IPTR)back : (IPTR)"0:130", muiRenderInfo(obj));
            if (art->spec[i])
                zune_imspec_show(art->spec[i], obj);
        }
    if (!art->spec[0])
    {
        mui4_menu_close(art);
        return NULL;
    }
    return art;
}

static BOOL mui4_menu_draw(APTR a, struct RastPort *rp, LONG what, WORD x,
    WORD y, WORD w, WORD h)
{
    struct Mui4MenuArt *art = a;
    struct MUI_RenderInfo *mri = muiRenderInfo(art->obj);
    struct RastPort *save = mri->mri_RastPort;
    const struct ZuneFrameGfx *zf;
    struct dt_frame_image tmp;
    BOOL drawn = TRUE;

    if (what == 2 && !(art->frame.type && w > 0 && h > 0
        && (zf = zune_zframe_get_with_state(art->obj, &art->frame, 0))))
        return FALSE;
    mri->mri_RastPort = rp;
    zune_imspec_draw_at(art->spec[what == 1 && art->spec[1]], mri, x, y, w,
        h, x, y, 0, 0, 0);
    if (what == 2)
        ZFRAME_DRAW(zf, zune_frame_prepare_for_drawing(zf, &art->frame,
            &tmp), mri, x, y, w, h);
    mri->mri_RastPort = save;
    return drawn;
}

/* A MUI 4 picture frame that no object owns: a register tab (state 1: the
 * active one), the list cursor, the register page. Nothing when the
 * settings give that frame no picture. */
static void mui4_pic_frame(Object *obj, ULONG frame, ULONG state, WORD l,
    WORD t, WORD w, WORD h)
{
    const struct MUI_FrameSpec_intern *fs =
        &muiGlobalInfo(obj)->mgi_Prefs->frames[frame];
    struct dt_frame_image tmp;
    const struct ZuneFrameGfx *zf;

    if (fs->type < FST_CUSTOM1 || w <= 0 || h <= 0)
        return;
    if ((zf = zune_zframe_get_with_state(obj, fs, state)))
        ZFRAME_DRAW(zf, zune_frame_prepare_for_drawing(zf, fs, &tmp),
            muiRenderInfo(obj), l, t, w, h);
}

/* Register's backfill: the page picture over the ordinary background. It
 * spans the page from the tab row's bottom line (top) down, as the stock
 * page frame does, clipped to the rectangle asked for. */
static void mui4_register_backfill(Object *obj,
    struct MUIP_CustomBackfill *msg, WORD top)
{
    APTR clip;

    if (msg->bottom < top)
        return;
    clip = MUI_AddClipping(muiRenderInfo(obj), msg->left, msg->top,
        msg->right - msg->left + 1, msg->bottom - msg->top + 1);
    mui4_pic_frame(obj, MUIV_Frame_Register, 0, _left(obj), top,
        _width(obj), _bottom(obj) - top + 1);
    MUI_RemoveClipping(muiRenderInfo(obj), clip);
}
