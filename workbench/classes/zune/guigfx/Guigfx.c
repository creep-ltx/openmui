/*
    Guigfx.mcc for OpenMUI: shows a picture from a file, a bitmap or an
    Intuition image, scaled, with transparency (iGame, AmigaGPT).

    Written from the class's public documentation. Only a program that asks for
    it opens this file. The original draws through guigfx.library and
    render.library; this one needs neither: files are read through datatypes,
    and scaling, choice of colours and dithering are here. A picture made with
    guigfx.library (MUIA_Guigfx_Picture) is therefore only remembered.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <exec/memory.h>
#include <datatypes/datatypes.h>
#include <datatypes/datatypesclass.h>
#include <datatypes/pictureclass.h>
#include <dos/dosextens.h>
#include <graphics/displayinfo.h>
#include <graphics/gfxmacros.h>
#include <graphics/modeid.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/cybergraphics.h>
#include <proto/datatypes.h>
#include <cybergraphx/cybergraphics.h>

#include <string.h>

#include "Guigfx_mcc.h"

#define MAXPENS 128

/* the loops over every pixel */
#define HOT __attribute__((optimize("O2")))

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

struct Guigfx_DATA
{
    char *name;             /* our copy (AllocVec) or NULL */
    APTR picture;
    BOOL pending;           /* a new name's file is not read yet: at the next setup */
    BOOL setup;
    BOOL hasalpha;          /* the picture says what is transparent */
    ULONG quality, scale, transparency, transcolor;
    struct Rect32 rect;
    BOOL hasrect;

    /* the picture: rows of colour numbers, or of (alpha,) red, green, blue */
    UBYTE *pix;
    UBYTE (*pal)[4];        /* the numbers' alpha, red, green, blue */
    LONG pw, ph;
    UWORD ax, ay;           /* a pixel's shape, 0 unknown */
    UBYTE bpp;              /* 1, 3, or 4 with alpha */

    /* what is on the screen: made at the first draw of a size */
    LONG vw, vh;
    BOOL valid;
    UBYTE *view;            /* true colour; may be pix itself */
    LONG viewmod;
    UBYTE viewbpp;
    struct BitMap *bm;      /* up to 256 colours */
    UBYTE *mask;
    struct ColorMap *cm;
    WORD npens;
    UBYTE pens[MAXPENS];
};

/*** The picture ************************************************************/

/* everything made for the screen */
static void free_view(struct Guigfx_DATA *data)
{
    if (data->bm || data->mask) WaitBlit();
    if (data->bm) FreeBitMap(data->bm);
    FreeVec(data->mask);
    if (data->view != data->pix) FreeVec(data->view);
    while (data->npens) ReleasePen(data->cm, data->pens[--data->npens]);
    data->bm = NULL;
    data->mask = data->view = NULL;
    data->valid = FALSE;
}

static void free_picture(struct Guigfx_DATA *data)
{
    free_view(data);
    FreeVec(data->pix);
    FreeVec(data->pal);
    data->pix = NULL;
    data->pal = NULL;
    data->pw = data->ph = 0;
    data->ax = data->ay = 0;
}

static BOOL new_pixels(struct Guigfx_DATA *data, LONG w, LONG h, LONG bpp)
{
    if (w < 1 || h < 1 || w > 16383 || h > 32767) return FALSE;
    if (bpp == 1 && !(data->pal = AllocVec(256 * 4, MEMF_ANY))) return FALSE;
    if (!(data->pix = AllocVec(w * h * bpp, MEMF_ANY))) return FALSE;
    data->pw = w;
    data->ph = h;
    data->bpp = bpp;
    data->hasalpha = bpp == 4;
    return TRUE;
}

/* a palette picture being read: colour numbers in, colours out */
struct Planar
{
    struct BitMap *bm;
    PLANEPTR mask;
    LONG maskmod;
    UBYTE *idx;             /* a row of colour numbers */
    UBYTE depth, ham;
    WORD used;              /* the number of colours */
    UBYTE pal[256][4];      /* alpha, red, green, blue */
};

HOT static void planar_row(struct Planar *p, LONG w, LONG y)
{
    LONG bytes = (w + 7) >> 3, x;
    UWORD plane;

    memset(p->idx, 0, bytes * 8);
    for (plane = 0; plane < p->depth; plane++)
    {
        UBYTE *s = p->bm->Planes[plane], bit = 1 << plane, *q = p->idx;
        if (!s) continue;
        if (s != (UBYTE *)-1) s += y * p->bm->BytesPerRow;
        for (x = 0; x < bytes; x++, q += 8)
        {
            UBYTE v = s == (UBYTE *)-1 ? 0xff : s[x];
            if (v & 0x80) q[0] |= bit;
            if (v & 0x40) q[1] |= bit;
            if (v & 0x20) q[2] |= bit;
            if (v & 0x10) q[3] |= bit;
            if (v & 0x08) q[4] |= bit;
            if (v & 0x04) q[5] |= bit;
            if (v & 0x02) q[6] |= bit;
            if (v & 0x01) q[7] |= bit;
        }
    }
}

/* the row of colour numbers as colours at y of the picture */
HOT static void put_row(struct Guigfx_DATA *data, struct Planar *p, LONG y)
{
    UBYTE *q = data->pix + y * data->pw * data->bpp;
    UBYTE cur[4];
    WORD shift = p->ham ? p->depth - 2 : 0, low = (1 << shift) - 1;
    LONG x;

    if (data->bpp == 1)
    {
        CopyMem(p->idx, q, data->pw);
        return;
    }
    CopyMem(p->pal[0], cur, 4);
    for (x = 0; x < data->pw; x++)
    {
        UBYTE c = p->idx[x], *rgb = p->pal[c];
        if (p->ham)         /* each pixel changes one gun of the one before */
        {
            static const UBYTE gun[4] = {0, 3, 1, 2};
            UBYTE d = c & low;
            if (c >> shift) cur[gun[c >> shift]] = shift == 4 ? d * 17 : (d << 2) | (d >> 4);
            else CopyMem(p->pal[d], cur, 4);
            rgb = cur;
        }
        if (data->bpp == 4)
            *q++ = p->mask[y * p->maskmod + (x >> 3)] & (0x80 >> (x & 7)) ? 255 : 0;
        *q++ = rgb[1];
        *q++ = rgb[2];
        *q++ = rgb[3];
    }
}

/* memory for the pixels and, for colour numbers, their colours */
static BOOL new_planar(struct Guigfx_DATA *data, struct Planar *p, LONG w, LONG h)
{
    if (!(p->idx = AllocVec(w + 24, MEMF_ANY)) || !new_pixels(data, w, h, p->mask ? 4 : p->ham ? 3 : 1))
        return FALSE;
    if (data->pal)
    {
        LONG i;
        CopyMem(p->pal, data->pal, 256 * 4);
        for (i = 0; i < 256; i++)
            if (p->used > i && !p->pal[i][0]) data->hasalpha = TRUE;
    }
    return TRUE;
}

static void set_color(struct Planar *p, LONG i, const ULONG *rgb)
{
    p->pal[i][0] = 255;
    p->pal[i][1] = rgb[0] >> 24;
    p->pal[i][2] = rgb[1] >> 24;
    p->pal[i][3] = rgb[2] >> 24;
}

static BOOL is_plain(struct BitMap *bm)
{
    return (GetBitMapAttr(bm, BMA_FLAGS) & BMF_STANDARD) != 0;
}

/* the picture of an open datatypes object */
static BOOL read_datatype(struct Guigfx_DATA *data, Object *o, BOOL v43, struct Planar *p)
{
    struct BitMapHeader *bmh = NULL;
    ULONG *cregs = NULL, count = 0, mode = INVALID_ID, alpha = FALSE, i;
    LONG w, h, y;

    GetDTAttrs(o, PDTA_BitMapHeader, (ULONG)&bmh, PDTA_BitMap, (ULONG)&p->bm, TAG_DONE);
    if (!bmh) return FALSE;
    w = bmh->bmh_Width;
    h = bmh->bmh_Height;
    data->ax = bmh->bmh_XAspect;
    data->ay = bmh->bmh_YAspect;

    GetDTAttrs(o, PDTA_CRegs, (ULONG)&cregs, PDTA_NumColors, (ULONG)&count,
        PDTA_ModeID, (ULONG)&mode, TAG_DONE);
    for (i = 0; cregs && i < count && i < 256; i++)
        set_color(p, i, cregs + i * 3);
    p->used = i;
    if (bmh->bmh_Masking == mskHasTransparentColor)
        p->pal[bmh->bmh_Transparent & 255][0] = 0;

    if (v43)
    {
        GetDTAttrs(o, PDTA_AlphaChannel, (ULONG)&alpha, TAG_DONE);
        if (bmh->bmh_Masking == mskHasAlpha) alpha = TRUE;
        /* colour numbers where there are any: a third of the memory, and a
         * transparent colour is lost in full colour pixels */
        if (!alpha && cregs && count && bmh->bmh_Depth <= 8 && !(mode != INVALID_ID && (mode & HAM_KEY)))
        {
            if (new_planar(data, p, w, h)
                && DoMethod(o, PDTM_READPIXELARRAY, (ULONG)data->pix, PBPAFMT_LUT8, w, 0, 0, w, h))
                return TRUE;
            free_picture(data);
        }
        return new_pixels(data, w, h, alpha ? 4 : 3)
            && DoMethod(o, PDTM_READPIXELARRAY, (ULONG)data->pix,
                alpha ? PBPAFMT_ARGB : PBPAFMT_RGB, w * data->bpp, 0, 0, w, h);
    }

    /* picture.datatype 40 has its bitmap only after a layout */
    if (!p->bm)
    {
        DoDTMethod(o, NULL, NULL, DTM_PROCLAYOUT, NULL, 1);
        GetDTAttrs(o, PDTA_BitMap, (ULONG)&p->bm, TAG_DONE);
    }
    if (!p->bm || !is_plain(p->bm) || !cregs || !count) return FALSE;
    p->depth = GetBitMapAttr(p->bm, BMA_DEPTH);
    if (p->depth > 8) p->depth = 8;
    if (mode != INVALID_ID)
    {
        p->ham = (mode & HAM_KEY) && (p->depth == 6 || p->depth == 8);
        if (!p->ham && (mode & EXTRAHALFBRITE_KEY) && p->depth == 6)
            for (i = 0; i < 32; i++)
            {
                p->pal[i + 32][0] = 255;
                p->pal[i + 32][1] = p->pal[i][1] >> 1;
                p->pal[i + 32][2] = p->pal[i][2] >> 1;
                p->pal[i + 32][3] = p->pal[i][3] >> 1;
            }
    }
    if (!new_planar(data, p, w, h)) return FALSE;
    for (y = 0; y < h; y++)
    {
        planar_row(p, w, y);
        put_row(data, p, y);
    }
    return TRUE;
}

static void load_file(struct Guigfx_DATA *data)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    struct Library *pdt;
    struct Planar *p;
    BOOL v43 = FALSE;
    APTR window;
    Object *o;

    data->pending = FALSE;
    free_picture(data);
    if (!data->name || !*data->name || !DataTypesBase) return;
    if (!(p = AllocVec(sizeof(*p), MEMF_ANY | MEMF_CLEAR))) return;
    window = me->pr_WindowPtr;
    me->pr_WindowPtr = (APTR)-1;        /* no "insert volume" for a picture */
    if ((pdt = OpenLibrary("datatypes/picture.datatype", 0)))
    {
        v43 = pdt->lib_Version >= 43;
        CloseLibrary(pdt);
    }
    if ((o = NewDTObject(data->name, DTA_GroupID, GID_PICTURE, PDTA_Remap, FALSE,
            v43 ? PDTA_DestMode : TAG_IGNORE, PMODE_V43, TAG_DONE)))
    {
        if (!read_datatype(data, o, v43, p)) free_picture(data);
        DisposeDTObject(o);
    }
    me->pr_WindowPtr = window;
    FreeVec(p->idx);
    FreeVec(p);
}

/* a program's palette, or one of the MUIV_Guigfx_...Palette */
static void read_table(Object *obj, struct Guigfx_DATA *data, struct Planar *p, ULONG *table)
{
    LONG count = 1 << p->depth, i;
    struct Screen *pub = NULL;
    struct ColorMap *cm = NULL;
    ULONG rgb[3];

    if ((LONG)table == MUIV_Guigfx_CurrentPalette && data->setup)
        cm = _screen(obj)->ViewPort.ColorMap;
    else if ((LONG)table == MUIV_Guigfx_CurrentPalette || (LONG)table == MUIV_Guigfx_WBPalette)
    {
        if ((pub = LockPubScreen((LONG)table == MUIV_Guigfx_WBPalette ? "Workbench" : NULL)))
            cm = pub->ViewPort.ColorMap;
    }
    for (i = 0; i < count; i++)
    {
        if (cm)
            GetRGB32(cm, i, 1, rgb);
        else if (!table || (LONG)table < 0)
            rgb[0] = rgb[1] = rgb[2] = (i * 255 / (count - 1)) << 24;
        else
            CopyMem(table + i * 3, rgb, sizeof(rgb));
        set_color(p, i, rgb);
    }
    if (pub) UnlockPubScreen(NULL, pub);
}

/* a program's bitmap or image, copied: its pixels need not stay */
static void load_bitmap(Object *obj, struct Guigfx_DATA *data, struct BitMap *bm, LONG w, LONG h,
    LONG depth, ULONG *table, PLANEPTR mask, LONG maskmod, BOOL plain)
{
    struct RastPort rp, line;
    struct Planar *p;
    LONG y;

    if (!plain)
    {
        InitRastPort(&rp);
        rp.BitMap = bm;
    }
    if (depth > 8)
    {
        if (CyberGfxBase && new_pixels(data, w, h, 3))
            ReadPixelArray(data->pix, 0, 0, w * 3, &rp, 0, 0, w, h, RECTFMT_RGB);
        return;
    }
    if (depth < 1 || !(p = AllocVec(sizeof(*p), MEMF_ANY | MEMF_CLEAR))) return;
    p->bm = bm;
    p->depth = depth;
    p->mask = mask;
    p->maskmod = maskmod;
    read_table(obj, data, p, table);
    if (!plain)
    {
        line = rp;
        line.BitMap = AllocBitMap(w + 16, 1, depth, 0, NULL);
    }
    if ((plain || line.BitMap) && new_planar(data, p, w, h))
        for (y = 0; y < h; y++)
        {
            if (plain) planar_row(p, w, y);
            else ReadPixelLine8(&rp, 0, y, w, p->idx, &line);
            put_row(data, p, y);
        }
    if (!plain && line.BitMap) { WaitBlit(); FreeBitMap(line.BitMap); }
    FreeVec(p->idx);
    FreeVec(p);
}

static void load_bitmapinfo(Object *obj, struct Guigfx_DATA *data, struct MUIP_Guigfx_BitMapInfo *info)
{
    struct BitMap *bm;
    LONG w, mod;

    if (!info || info->Version != NEWIMAGE_BITMAPINFO_VERSION || !(bm = info->Bitmap)) return;
    w = GetBitMapAttr(bm, BMA_WIDTH);
    mod = GetBitMapAttr(bm, BMA_FLAGS) & BMF_INTERLEAVED ? ((w + 15) >> 4) << 1 : bm->BytesPerRow;
    load_bitmap(obj, data, bm, w, GetBitMapAttr(bm, BMA_HEIGHT), GetBitMapAttr(bm, BMA_DEPTH),
        info->ColorTable, info->Mask, mod, is_plain(bm));
    data->ax = info->AspectX;
    data->ay = info->AspectY;
}

static void load_imageinfo(Object *obj, struct Guigfx_DATA *data, struct MUIP_Guigfx_ImageInfo *info)
{
    struct Image *im;
    struct BitMap bm;
    UBYTE *plane;
    UWORD i;

    if (!info || info->Version != NEWIMAGE_IMAGEINFO_VERSION || !(im = info->Image)) return;
    memset(&bm, 0, sizeof(bm));
    bm.BytesPerRow = ((im->Width + 15) >> 4) << 1;
    plane = (UBYTE *)im->ImageData;
    for (i = 0; i < 8 && i < im->Depth; i++)
    {
        if (im->PlanePick & (1 << i))
        {
            bm.Planes[i] = plane;
            plane += (LONG)bm.BytesPerRow * im->Height;
        }
        else
            bm.Planes[i] = im->PlaneOnOff & (1 << i) ? (PLANEPTR)-1 : NULL;
    }
    load_bitmap(obj, data, &bm, im->Width, im->Height, i, info->ColorTable, NULL, 0, TRUE);
}

/*** Sizes ******************************************************************/

/* the part of the picture that is shown */
static void shown_part(struct Guigfx_DATA *data, struct Rect32 *r)
{
    r->MinX = r->MinY = 0;
    r->MaxX = data->pw - 1;
    r->MaxY = data->ph - 1;
    if (data->hasrect)
    {
        if (data->rect.MinX > 0) r->MinX = MIN(data->rect.MinX, r->MaxX);
        if (data->rect.MinY > 0) r->MinY = MIN(data->rect.MinY, r->MaxY);
        r->MaxX = MAX(MIN(data->rect.MaxX, r->MaxX), r->MinX);
        r->MaxY = MAX(MIN(data->rect.MaxY, r->MaxY), r->MinY);
    }
}

/* its size on this screen when nothing asks for another; 0x0 no picture */
static void natural_size(Object *obj, struct Guigfx_DATA *data, LONG *w, LONG *h)
{
    struct Rect32 r;

    *w = *h = 0;
    if (!data->pix) return;
    shown_part(data, &r);
    *w = r.MaxX - r.MinX + 1;
    *h = r.MaxY - r.MinY + 1;
    if ((data->scale & NISMF_KEEPASPECT_SCREEN) && data->setup)
    {
        struct DisplayInfo info;
        ULONG id = GetVPModeID(&_screen(obj)->ViewPort);
        ULONG up = data->ax && data->ay ? data->ay : 1, down = data->ax && data->ay ? data->ax : 1;
        if (id != INVALID_ID && GetDisplayInfoData(NULL, &info, sizeof(info), DTAG_DISP, id)
            && info.Resolution.x > 0 && info.Resolution.y > 0)
        {
            up *= info.Resolution.x;
            down *= info.Resolution.y;
        }
        while (up > 0xffff || down > 0xffff) { up >>= 1; down >>= 1; }
        if (down) *h = MIN(MAX((*h * up + down / 2) / down, 1), MUI_MAXMAX);
    }
}

/* the size it gets in an area of aw x ah */
static void fit_size(Object *obj, struct Guigfx_DATA *data, LONG aw, LONG ah, LONG *w, LONG *h)
{
    LONG nw, nh, tw = aw, th = ah;

    natural_size(obj, data, &nw, &nh);
    if (nw > 0 && (data->scale & NISMF_KEEPASPECT))
    {
        th = MAX(nh * aw / nw, 1);
        if (th > ah)
        {
            th = ah;
            tw = MAX(nw * ah / nh, 1);
        }
    }
    if (!(data->scale & NISMF_SCALEUP)) { tw = MIN(tw, nw); th = MIN(th, nh); }
    if (!(data->scale & NISMF_SCALEDOWN)) { tw = MAX(tw, nw); th = MAX(th, nh); }
    *w = tw;
    *h = th;
}

/*** Making the view ********************************************************/

/* the picture scaled, a row at a time */
struct Scaler
{
    struct Guigfx_DATA *data;
    struct Rect32 r;
    LONG w, h;              /* wanted */
    LONG sw, sh;
    BOOL alpha, usealpha, usecolor, smooth;
    ULONG color;
};

static void start_scaler(struct Scaler *s, struct Guigfx_DATA *data, LONG w, LONG h)
{
    s->data = data;
    shown_part(data, &s->r);
    s->sw = s->r.MaxX - s->r.MinX + 1;
    s->sh = s->r.MaxY - s->r.MinY + 1;
    s->w = w;
    s->h = h;
    s->usealpha = (data->transparency & NITRF_MASK) && data->hasalpha;
    s->usecolor = !s->usealpha && (data->transparency & NITRF_RGB);
    s->alpha = s->usealpha || s->usecolor;
    s->color = data->transcolor & 0xffffff;
    s->smooth = data->quality != MUIV_Guigfx_Quality_Low && (w < s->sw || h < s->sh);
}

/* the red, green, blue of a pixel; its alpha is before them when it has any */
static inline const UBYTE *rgb_at(struct Guigfx_DATA *data, const UBYTE *p)
{
    return data->pal ? data->pal[*p] + 1 : p + data->bpp - 3;
}

static inline UWORD alpha_of(struct Scaler *s, const UBYTE *rgb)
{
    if (s->usealpha) return rgb[-1];
    return s->usecolor && (((ULONG)rgb[0] << 16) | ((UWORD)rgb[1] << 8) | rgb[2]) == s->color ? 0 : 255;
}

/* row y as alpha, red, green, blue; smaller pictures are averages of the
 * pixels each one stands for (not in Quality_Low) */
HOT static void scale_row(struct Scaler *s, LONG y, UBYTE *out)
{
    LONG bpp = s->data->bpp, mod = s->data->pw * bpp, x;
    LONG y0 = y * s->sh / s->h, y1 = (y + 1) * s->sh / s->h;
    LONG x0, xf = 0, ystep;
    const LONG whole = s->sw / s->w, part = s->sw % s->w;
    UBYTE *base = s->data->pix + (s->r.MinY + y0) * mod + s->r.MinX * bpp;

    if (y1 <= y0) y1 = y0 + 1;
    ystep = (y1 - y0 + 7) >> 3;     /* 64 of the pixels are enough */
    for (x = 0, x0 = 0; x < s->w; x++, out += 4)
    {
        LONG x1 = x0 + whole, px, py, xstep;
        ULONG a = 0, r = 0, g = 0, b = 0, n = 0;
        if ((xf += part) >= s->w) { xf -= s->w; x1++; }
        if (!s->smooth || (x1 - x0 <= 1 && y1 - y0 == 1))
        {
            const UBYTE *p = rgb_at(s->data, base + x0 * bpp);
            out[0] = alpha_of(s, p);
            out[1] = p[0];
            out[2] = p[1];
            out[3] = p[2];
            x0 = x1;
            continue;
        }
        xstep = MAX((x1 - x0 + 7) >> 3, 1);
        for (py = y0; py < y1; py += ystep)
        {
            const UBYTE *at = base + (py - y0) * mod + x0 * bpp;
            px = x0;
            if (!s->alpha)
            {
                do
                {
                    const UBYTE *p = rgb_at(s->data, at);
                    r += p[0]; g += p[1]; b += p[2];
                    n++;
                    at += xstep * bpp;
                }
                while ((px += xstep) < x1);
                continue;
            }
            do
            {
                const UBYTE *p = rgb_at(s->data, at);
                UWORD alpha = alpha_of(s, p);
                if (alpha == 255) { r += p[0]; g += p[1]; b += p[2]; }
                else if (alpha)
                {
                    r += (UWORD)(p[0] * alpha) / 255;
                    g += (UWORD)(p[1] * alpha) / 255;
                    b += (UWORD)(p[2] * alpha) / 255;
                }
                a += alpha;
                n++;
                at += xstep * bpp;
            }
            while ((px += xstep) < x1);
        }
        x0 = x1;
        out[0] = s->alpha ? a / n : 255;
        if (s->alpha && a != n * 255) n = MAX(a / 255, 1);  /* the colour of what is there */
        r /= n; g /= n; b /= n;
        out[1] = MIN(r, 255);
        out[2] = MIN(g, 255);
        out[3] = MIN(b, 255);
    }
}

static void make_truecolor(struct Guigfx_DATA *data, struct Scaler *s)
{
    LONG x, y, bpp = s->alpha ? 4 : 3;
    UBYTE *row, *q;

    if (s->w == s->sw && s->h == s->sh && !s->usecolor && data->bpp != 1)
    {
        /* the picture as it is: no copy */
        data->view = data->pix;
        data->viewmod = data->pw * data->bpp;
        data->viewbpp = data->bpp;
        return;
    }
    if (!(row = AllocVec(s->w * 4, MEMF_ANY))) return;
    if ((data->view = q = AllocVec(s->w * s->h * bpp, MEMF_ANY)))
    {
        data->viewmod = s->w * bpp;
        data->viewbpp = bpp;
        for (y = 0; y < s->h; y++)
        {
            const UBYTE *p = row;
            scale_row(s, y, row);
            for (x = 0; x < s->w; x++, p += 4)
            {
                if (bpp == 4) *q++ = p[0];
                *q++ = p[1];
                *q++ = p[2];
                *q++ = p[3];
            }
        }
    }
    FreeVec(row);
}

/* Colours for a screen with a palette: how often each of 4096 colours is in
 * the picture, split into boxes (the box with most pixels times its longest
 * side first), a pen for each box's average. */
struct Box { UBYTE lo[3], hi[3]; ULONG count; };
struct Colors
{
    ULONG hist[4096];
    struct Box box[MAXPENS];
    UBYTE rgb[MAXPENS][3];      /* what each pen really shows */
    UBYTE near[4096];           /* the nearest of our pens + 1; 0 not looked for */
    UBYTE used[256];            /* the picture's own colours that are shown */
};
#define CELL(r, g, b) (((UWORD)(r) << 8) | ((UWORD)(g) << 4) | (b))

/* a box pulled in around its colours */
static void tighten(struct Colors *c, struct Box *b)
{
    struct Box t = {{15, 15, 15}, {0, 0, 0}, 0};
    UWORD i[3], k;

    for (i[0] = b->lo[0]; i[0] <= b->hi[0]; i[0]++)
        for (i[1] = b->lo[1]; i[1] <= b->hi[1]; i[1]++)
            for (i[2] = b->lo[2]; i[2] <= b->hi[2]; i[2]++)
            {
                ULONG n = c->hist[CELL(i[0], i[1], i[2])];
                if (!n) continue;
                t.count += n;
                for (k = 0; k < 3; k++)
                {
                    if (i[k] < t.lo[k]) t.lo[k] = i[k];
                    if (i[k] > t.hi[k]) t.hi[k] = i[k];
                }
            }
    *b = t;
}

static ULONG slice(struct Colors *c, struct Box *b, WORD axis, UWORD at)
{
    struct Box s = *b;
    UWORD i, j, k;
    ULONG n = 0;

    s.lo[axis] = s.hi[axis] = at;
    for (i = s.lo[0]; i <= s.hi[0]; i++)
        for (j = s.lo[1]; j <= s.hi[1]; j++)
            for (k = s.lo[2]; k <= s.hi[2]; k++)
                n += c->hist[CELL(i, j, k)];
    return n;
}

static WORD split_boxes(struct Colors *c, WORD wanted)
{
    WORD n = 1, i, k;

    c->box[0].lo[0] = c->box[0].lo[1] = c->box[0].lo[2] = 0;
    c->box[0].hi[0] = c->box[0].hi[1] = c->box[0].hi[2] = 15;
    tighten(c, &c->box[0]);
    if (!c->box[0].count) return 0;
    while (n < wanted)
    {
        struct Box *b = NULL;
        ULONG best = 0, half;
        WORD axis = 0;
        UWORD at;
        for (i = 0; i < n; i++)
            for (k = 0; k < 3; k++)
            {
                ULONG v = (c->box[i].hi[k] - c->box[i].lo[k]) * ((c->box[i].count >> 4) + 1);
                if (v > best) { best = v; b = &c->box[i]; axis = k; }
            }
        if (!b) break;
        half = slice(c, b, axis, at = b->lo[axis]);
        while (at + 1 < b->hi[axis] && half < b->count / 2)
            half += slice(c, b, axis, ++at);
        c->box[n] = *b;
        b->hi[axis] = at;
        c->box[n].lo[axis] = at + 1;
        tighten(c, b);
        tighten(c, &c->box[n++]);
    }
    return n;
}

static void add_pen(struct Guigfx_DATA *data, struct Colors *c, ULONG r, ULONG g, ULONG b)
{
    struct TagItem tags[] = {{OBP_Precision, data->quality >= MUIV_Guigfx_Quality_High
        ? PRECISION_IMAGE : PRECISION_ICON}, {TAG_DONE, 0}};
    ULONG rgb[3];
    LONG pen;
    WORD i;

    if (data->npens >= MAXPENS) return;
    pen = ObtainBestPenA(data->cm, r * 0x01010101UL, g * 0x01010101UL, b * 0x01010101UL, tags);
    if (pen < 0 || pen > 255)
    {
        if (pen >= 0) ReleasePen(data->cm, pen);
        return;
    }
    for (i = 0; i < data->npens; i++)
        if (data->pens[i] == pen) { ReleasePen(data->cm, pen); return; }
    GetRGB32(data->cm, pen, 1, rgb);
    c->rgb[i][0] = rgb[0] >> 24;
    c->rgb[i][1] = rgb[1] >> 24;
    c->rgb[i][2] = rgb[2] >> 24;
    data->pens[data->npens++] = pen;
}

HOT static void choose_pens(struct Guigfx_DATA *data, struct Scaler *s, struct Colors *c, LONG depth)
{
    LONG x, y, bpp = data->bpp, xs = (s->sw + 127) >> 7, ys = (s->sh + 127) >> 7;
    WORD n, i;

    for (y = s->r.MinY; y <= s->r.MaxY; y += ys)
    {
        const UBYTE *at = data->pix + (y * data->pw + s->r.MinX) * bpp;
        for (x = s->r.MinX; x <= s->r.MaxX; x += xs, at += bpp * xs)
        {
            const UBYTE *p = rgb_at(data, at);
            if (s->alpha && alpha_of(s, p) < 128) continue;
            if (data->pal) c->used[*at] = TRUE;
            c->hist[CELL(p[0] >> 4, p[1] >> 4, p[2] >> 4)]++;
        }
    }
    n = data->quality >= MUIV_Guigfx_Quality_High ? MAXPENS : 32;
    n = MIN(n, 1 << depth);
    for (i = x = 0; data->pal && i < 256; i++) x += c->used[i];
    if (data->pal && x <= n)
    {
        /* few enough: its own colours, exactly */
        for (i = 0; i < 256; i++)
            if (c->used[i]) add_pen(data, c, data->pal[i][1], data->pal[i][2], data->pal[i][3]);
        n = 0;
    }
    else
        n = split_boxes(c, n);
    for (i = 0; i < n; i++)
    {
        struct Box *b = &c->box[i];
        ULONG sum[3] = {0, 0, 0}, m;
        UWORD k[3], j;
        for (k[0] = b->lo[0]; k[0] <= b->hi[0]; k[0]++)
            for (k[1] = b->lo[1]; k[1] <= b->hi[1]; k[1]++)
                for (k[2] = b->lo[2]; k[2] <= b->hi[2]; k[2]++)
                    for (m = c->hist[CELL(k[0], k[1], k[2])], j = 0; j < 3; j++)
                        sum[j] += m * k[j] * 17;
        add_pen(data, c, sum[0] / b->count, sum[1] / b->count, sum[2] / b->count);
    }
    /* few colours: the screen's own help the dither */
    if (depth <= 4 && data->quality != MUIV_Guigfx_Quality_Low)
        for (i = 0; i < 1 << depth; i++)
        {
            ULONG rgb[3];
            GetRGB32(data->cm, i, 1, rgb);
            add_pen(data, c, rgb[0] >> 24, rgb[1] >> 24, rgb[2] >> 24);
        }
}

static UWORD nearest(struct Guigfx_DATA *data, struct Colors *c, WORD r, WORD g, WORD b)
{
    UWORD cell = CELL(r >> 4, g >> 4, b >> 4);

    if (!c->near[cell])
    {
        ULONG best = ~0UL;
        WORD i;
        r = (r >> 4) * 17;
        g = (g >> 4) * 17;
        b = (b >> 4) * 17;
        for (i = 0; i < data->npens; i++)
        {
            WORD dr = c->rgb[i][0] - r, dg = c->rgb[i][1] - g, db = c->rgb[i][2] - b;
            ULONG e = (LONG)dr * dr * 3 + (LONG)dg * dg * 5 + (LONG)db * db * 2;
            if (e < best) { best = e; c->near[cell] = i + 1; }
        }
    }
    return c->near[cell] - 1;
}

/* the colour error of a row's pixels, spread over the ones after it (Floyd
 * and Steinberg's way); err and next have a pixel more on both sides */
HOT static void dither_row(struct Guigfx_DATA *data, struct Colors *c, const UBYTE *row, UBYTE *out,
    LONG w, WORD *err, WORD *next)
{
    LONG x;
    WORD k;

    for (x = 0; x < w; x++, row += 4, err += 3, next += 3)
    {
        WORD v[3];
        UWORD i;
        if (row[0] < 128) { out[x] = 0; continue; }
        for (k = 0; k < 3; k++)
        {
            v[k] = row[k + 1] + (err[k + 3] >> 4);
            if (v[k] < 0) v[k] = 0;
            else if (v[k] > 255) v[k] = 255;
        }
        i = nearest(data, c, v[0], v[1], v[2]);
        out[x] = data->pens[i];
        for (k = 0; k < 3; k++)
        {
            WORD e = v[k] - c->rgb[i][k];
            err[k + 6] += e * 7;
            next[k] += e * 3;
            next[k + 3] += e * 5;
            next[k + 6] += e;
        }
    }
}

static BOOL make_planar(Object *obj, struct Guigfx_DATA *data, struct Scaler *s, LONG depth)
{
    LONG w = s->w, h = s->h, x, y, errsize = (w + 2) * 3 * sizeof(WORD), mod = ((w + 15) >> 4) << 1;
    BOOL dither = data->quality != MUIV_Guigfx_Quality_Low, ok = FALSE;
    struct Colors *c = AllocVec(sizeof(*c), MEMF_ANY | MEMF_CLEAR);
    UBYTE *row = AllocVec(w * 4 + w + 16, MEMF_ANY), *out = row + w * 4;
    WORD *err = AllocVec(errsize * 2, MEMF_ANY | MEMF_CLEAR), *next = err + (w + 2) * 3;
    struct RastPort rp, line;

    InitRastPort(&rp);
    InitRastPort(&line);
    data->cm = _screen(obj)->ViewPort.ColorMap;
    data->bm = AllocBitMap(w, h, depth, 0, NULL);
    line.BitMap = AllocBitMap(w + 16, 1, depth, 0, NULL);
    if (data->bm && is_plain(data->bm)) mod = data->bm->BytesPerRow;
    if (s->alpha) data->mask = AllocVec(mod * h, MEMF_CHIP | MEMF_CLEAR);
    if (c && row && err && data->bm && line.BitMap && (!s->alpha || data->mask))
    {
        rp.BitMap = data->bm;
        choose_pens(data, s, c, depth);
        for (y = 0; data->npens && y < h; y++)
        {
            scale_row(s, y, row);
            if (dither)
            {
                WORD *swap = err;
                dither_row(data, c, row, out, w, err, next);
                err = next;
                next = swap;
                memset(next, 0, errsize);
            }
            else
                for (x = 0; x < w; x++)
                    out[x] = row[x * 4] < 128 ? 0
                        : data->pens[nearest(data, c, row[x * 4 + 1], row[x * 4 + 2], row[x * 4 + 3])];
            if (data->mask)
                for (x = 0; x < w; x++)
                    if (row[x * 4] >= 128)
                        data->mask[y * mod + (x >> 3)] |= 0x80 >> (x & 7);
            WritePixelLine8(&rp, 0, y, w, out, &line);
        }
        ok = data->npens != 0;
    }
    if (line.BitMap) { WaitBlit(); FreeBitMap(line.BitMap); }
    FreeVec(MIN(err, next));        /* they changed places */
    FreeVec(row);
    FreeVec(c);
    return ok;
}

static void make_view(Object *obj, struct Guigfx_DATA *data, LONG w, LONG h)
{
    LONG depth = GetBitMapAttr(_screen(obj)->RastPort.BitMap, BMA_DEPTH);
    struct Scaler s;

    free_view(data);
    data->vw = w;
    data->vh = h;
    data->valid = TRUE;             /* not tried again when it fails */
    if (!data->pix || w < 1 || h < 1) return;
    start_scaler(&s, data, w, h);
    if (depth > 8)
        make_truecolor(data, &s);
    else if (!make_planar(obj, data, &s, depth))
    {
        free_view(data);
        data->valid = TRUE;
    }
}

/* true colour with alpha: over what is on the screen, row by row */
static void draw_alpha(struct Guigfx_DATA *data, struct RastPort *rp, LONG sx, LONG sy,
    LONG dx, LONG dy, LONG w, LONG h)
{
    UBYTE *row = AllocVec(w * 4, MEMF_ANY | MEMF_CLEAR);
    LONG x, y;

    if (!row) return;
    for (y = 0; y < h; y++)
    {
        const UBYTE *p = data->view + (sy + y) * data->viewmod + sx * 4;
        UBYTE *q = row;
        ReadPixelArray(row, 0, 0, w * 4, rp, dx, dy + y, w, 1, RECTFMT_ARGB);
        for (x = 0; x < w; x++, p += 4, q += 4)
        {
            UWORD a = p[0], i;
            if (a == 255)
                *(ULONG *)q = *(const ULONG *)p;
            else if (a)
                for (i = 1; i < 4; i++)
                    q[i] = (UWORD)(p[i] * a + q[i] * (255 - a) + 127) / 255;
        }
        WritePixelArray(row, 0, 0, w * 4, rp, dx, dy + y, w, 1, RECTFMT_ARGB);
    }
    FreeVec(row);
}

/*** Methods ****************************************************************/

#define NEW_PICTURE 1
#define NEW_LOOK    2

/* the attributes of a new object or a set; what changed */
static ULONG set_attrs(Object *obj, struct Guigfx_DATA *data, struct TagItem *tags)
{
    struct TagItem *tag;
    ULONG changed = 0;

    while ((tag = NextTagItem(&tags)))
    {
        ULONG v = tag->ti_Data, *field = NULL;
        switch (tag->ti_Tag)
        {
        case MUIA_Guigfx_Picture:
            data->picture = (APTR)v;
            break;
        case MUIA_Guigfx_FileName:
        {
            char *copy = NULL;
            if (v && (copy = AllocVec(strlen((char *)v) + 1, MEMF_ANY)))
                strcpy(copy, (char *)v);
            FreeVec(data->name);
            data->name = copy;
            free_picture(data);
            data->pending = copy != NULL;
            changed |= NEW_PICTURE;
            break;
        }
        case MUIA_Guigfx_BitmapInfo:
        case MUIA_Guigfx_ImageInfo:
            free_picture(data);
            data->pending = FALSE;
            if (tag->ti_Tag == MUIA_Guigfx_BitmapInfo) load_bitmapinfo(obj, data, (APTR)v);
            else load_imageinfo(obj, data, (APTR)v);
            changed |= NEW_PICTURE;
            break;
        case MUIA_Guigfx_ShowRect:
            data->hasrect = v != 0;
            if (v) data->rect = *(struct Rect32 *)v;
            changed |= NEW_LOOK;
            break;
        case MUIA_Guigfx_Transparency: field = &data->transparency; break;
        case MUIA_Guigfx_TransparentColor: field = &data->transcolor; break;
        case MUIA_Guigfx_Quality: field = &data->quality; break;
        case MUIA_Guigfx_ScaleMode: field = &data->scale; break;
        }
        if (field && *field != v)
        {
            *field = v;
            changed |= NEW_LOOK;
        }
    }
    return changed;
}

IPTR Guigfx__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct Guigfx_DATA *data;

    if (!(obj = (Object *)DoSuperMethodA(cl, obj, (Msg)msg))) return 0;
    data = INST_DATA(cl, obj);
    set_attrs(obj, data, msg->ops_AttrList);
    if (data->pending) load_file(data);
    if (!data->pix && !data->picture)
    {
        /* like MUI 5's: no object without a picture, so that a program can
         * use another one */
        CoerceMethod(cl, obj, OM_DISPOSE);
        return 0;
    }
    return (IPTR)obj;
}

IPTR Guigfx__OM_DISPOSE(Class *cl, Object *obj, Msg msg)
{
    struct Guigfx_DATA *data = INST_DATA(cl, obj);
    free_picture(data);
    FreeVec(data->name);
    data->name = NULL;
    return DoSuperMethodA(cl, obj, msg);
}

IPTR Guigfx__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct Guigfx_DATA *data = INST_DATA(cl, obj);
    LONG w = 0, h = 0, nw, nh;
    ULONG scale = data->scale, changed;
    Object *parent = NULL;
    IPTR rc;

    if (data->setup) natural_size(obj, data, &w, &h);
    changed = set_attrs(obj, data, msg->ops_AttrList);
    rc = DoSuperMethodA(cl, obj, (Msg)msg);
    if (!changed) return rc;
    if (data->setup)
    {
        if (data->pending) load_file(data);
        free_view(data);
        natural_size(obj, data, &nw, &nh);
        if (nw != w || nh != h || scale != data->scale) get(obj, MUIA_Parent, &parent);
        if (parent && DoMethod(parent, MUIM_Group_InitChange))
            DoMethod(parent, MUIM_Group_ExitChange);
        else
            MUI_Redraw(obj, MADF_DRAWOBJECT);
    }
    return rc;
}

IPTR Guigfx__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct Guigfx_DATA *data = INST_DATA(cl, obj);
    ULONG v;

    switch (msg->opg_AttrID)
    {
    case MUIA_Guigfx_Picture: v = (ULONG)data->picture; break;
    case MUIA_Guigfx_FileName: v = (ULONG)data->name; break;
    case MUIA_Guigfx_Transparency: v = data->transparency; break;
    case MUIA_Guigfx_TransparentColor: v = data->transcolor; break;
    case MUIA_Guigfx_Quality: v = data->quality; break;
    case MUIA_Guigfx_ScaleMode: v = data->scale; break;
    case MUIA_Guigfx_ShowRect:
        if (!data->hasrect) shown_part(data, &data->rect);
        v = (ULONG)&data->rect;
        break;
    default: return DoSuperMethodA(cl, obj, (Msg)msg);
    }
    *msg->opg_Storage = v;
    return TRUE;
}

IPTR Guigfx__MUIM_Setup(Class *cl, Object *obj, struct MUIP_Setup *msg)
{
    struct Guigfx_DATA *data = INST_DATA(cl, obj);
    if (!DoSuperMethodA(cl, obj, (Msg)msg)) return FALSE;
    data->setup = TRUE;
    if (data->pending) load_file(data);
    return TRUE;
}

IPTR Guigfx__MUIM_Cleanup(Class *cl, Object *obj, Msg msg)
{
    struct Guigfx_DATA *data = INST_DATA(cl, obj);
    free_view(data);
    data->setup = FALSE;
    return DoSuperMethodA(cl, obj, msg);
}

IPTR Guigfx__MUIM_AskMinMax(Class *cl, Object *obj, struct MUIP_AskMinMax *msg)
{
    struct Guigfx_DATA *data = INST_DATA(cl, obj);
    struct MUI_MinMax *mm;
    LONG w, h;

    DoSuperMethodA(cl, obj, (Msg)msg);
    mm = msg->MinMaxInfo;
    natural_size(obj, data, &w, &h);
    w = MIN(w, MUI_MAXMAX);
    if (!data->pix || (data->scale & NISMF_SCALEDOWN))
    {
        mm->MinWidth += 1;
        mm->MinHeight += 1;
    }
    else
    {
        mm->MinWidth += w;
        mm->MinHeight += h;
    }
    mm->DefWidth += MAX(w, 1);
    mm->DefHeight += MAX(h, 1);
    if (!data->pix || (data->scale & NISMF_SCALEUP))
        mm->MaxWidth = mm->MaxHeight = MUI_MAXMAX;
    else
    {
        mm->MaxWidth += w;
        mm->MaxHeight += h;
    }
    return 0;
}

IPTR Guigfx__MUIM_Draw(Class *cl, Object *obj, struct MUIP_Draw *msg)
{
    struct Guigfx_DATA *data = INST_DATA(cl, obj);
    LONG aw, ah, w, h, sx, sy, dx, dy;
    struct RastPort *rp;

    DoSuperMethodA(cl, obj, (Msg)msg);
    aw = _mwidth(obj);
    ah = _mheight(obj);
    if (!(msg->flags & MADF_DRAWOBJECT) || !data->pix || aw < 1 || ah < 1) return 0;
    fit_size(obj, data, aw, ah, &w, &h);
    if (!data->valid || w != data->vw || h != data->vh) make_view(obj, data, w, h);

    /* in the middle; a larger one shows its middle */
    sx = MAX((w - aw) / 2, 0);
    sy = MAX((h - ah) / 2, 0);
    dx = _mleft(obj) + MAX((aw - w) / 2, 0);
    dy = _mtop(obj) + MAX((ah - h) / 2, 0);
    w = MIN(w, aw);
    h = MIN(h, ah);
    rp = _rp(obj);
    if (data->bm && data->mask)
        BltMaskBitMapRastPort(data->bm, sx, sy, rp, dx, dy, w, h, ABC | ABNC | ANBC, data->mask);
    else if (data->bm)
        BltBitMapRastPort(data->bm, sx, sy, rp, dx, dy, w, h, ABC | ABNC);
    else if (data->view && CyberGfxBase)
    {
        if (data->viewbpp == 4 && (data->transparency & (NITRF_MASK | NITRF_RGB)))
            draw_alpha(data, rp, sx, sy, dx, dy, w, h);
        else
            WritePixelArray(data->view, sx, sy, data->viewmod, rp, dx, dy, w, h,
                data->viewbpp == 4 ? RECTFMT_ARGB : RECTFMT_RGB);
    }
    return 0;
}
