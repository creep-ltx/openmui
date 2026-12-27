/*
    GIFAnim.mcc for OpenMUI: shows a GIF picture or plays a GIF animation
    (Alfonso Ranieri's).

    Written from the class's public documentation and the GIF89a
    specification. Only a program that asks for it opens this file. No
    datatype is used. The file stays packed in memory with one picture of the
    animation's size beside it: a frame is unpacked when it is shown.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dosextens.h>
#include <graphics/gfxbase.h>
#include <graphics/view.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>

#include <string.h>

#include "GIFAnim_mcc.h"

/* private: the next frame's time has come */
#define MUIM_GIFAnim_Tick 0xfec901ff

/* the loops over every pixel */
#define HOT __attribute__((optimize("O2")))

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#define MAXPIXELS (4L << 20)
#define OPAQUE    0x100         /* a palette screen's pixel: pen + this */

struct Frame
{
    ULONG at;                   /* its image descriptor in the file */
    WORD trans;                 /* the transparent colour number or -1 */
    UWORD millis;
    UBYTE disposal;             /* what becomes of it: 2 cleared, 3 as before it */
};

struct Area { LONG x0, y0, x1, y1; };       /* x1, y1 are outside it */

struct GIFAnim_DATA
{
    char *name;                 /* our copy or NULL */
    const UBYTE *src;           /* the file, or the program's data */
    UBYTE *file;                /* the file when we read it */
    LONG size;
    ULONG scale, precision;
    BOOL loaded, fallback, transparent;
    BOOL playing, once, shown, armed;
    struct Frame *frames;
    LONG count, current;
    LONG w, h, vw, vh;          /* the size, and on the screen */

    /* only while the object is set up */
    APTR canvas;                /* ULONG ARGB, or UWORD OPAQUE | pen; 0 transparent */
    APTR saved;                 /* the canvas before a frame with disposal 3 */
    LONG composed;              /* the frame on the canvas, -1 none */
    BOOL truecolor, erased;
    struct Area dirty;
    struct ColorMap *cm;
    UBYTE held[256];            /* the pens we have */
    struct MUI_InputHandlerNode ihn;
};

/*** The file ***************************************************************/

/* past a row of data blocks; the end of the file when it is cut off */
static LONG skip_blocks(const UBYTE *s, LONG p, LONG size)
{
    while (p < size && s[p]) p += s[p] + 1;
    return MIN(p + 1, size);
}

/* the frames counted, and described when there is an array for them */
static LONG find_frames(struct GIFAnim_DATA *data, struct Frame *f)
{
    const UBYTE *s = data->src;
    LONG size = data->size, p = 13, n = 0;
    struct Frame next = {0, -1, 100, 0};

    if (s[10] & 0x80) p += 3 << ((s[10] & 7) + 1);
    while (p < size)
    {
        UBYTE kind = s[p++];
        if (kind == 0x21 && p + 6 < size)
        {
            if (s[p] == 0xf9 && s[p + 1] >= 4)
            {
                ULONG delay = s[p + 3] | (s[p + 4] << 8);
                /* 0 and 1 hundredth mean "as you like": 10, as in browsers */
                next.millis = delay < 2 ? 100 : delay > 6000 ? 60000 : delay * 10;
                next.trans = s[p + 2] & 1 ? s[p + 5] : -1;
                next.disposal = (s[p + 2] >> 2) & 7;
            }
            p = skip_blocks(s, p + 1, size);
        }
        else if (kind == 0x2c && p + 10 < size)
        {
            if (f)
            {
                f[n] = next;
                f[n].at = p;
            }
            n++;
            p += 9;
            if (s[p - 1] & 0x80) p += 3 << ((s[p - 1] & 7) + 1);
            p = skip_blocks(s, p + 1, size);
            next.trans = -1;
            next.millis = 100;
            next.disposal = 0;
        }
        else break;             /* the end, or no GIF from here on */
    }
    return n;
}

static void load(struct GIFAnim_DATA *data)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR window = me->pr_WindowPtr;
    BPTR fh;

    data->loaded = TRUE;
    if (!data->src && data->name)
    {
        me->pr_WindowPtr = (APTR)-1;        /* no "insert volume" for a picture */
        if ((fh = Open(data->name, MODE_OLDFILE)))
        {
            LONG size;
            Seek(fh, 0, OFFSET_END);
            size = Seek(fh, 0, OFFSET_BEGINNING);
            if (size > 13 && (data->file = AllocVec(size, MEMF_ANY)))
                data->size = Read(fh, data->file, size);
            data->src = data->file;
            Close(fh);
        }
        me->pr_WindowPtr = window;
    }
    if (data->src && data->size > 13 && !memcmp(data->src, "GIF8", 4))
    {
        const UBYTE *s = data->src;
        LONG n = find_frames(data, NULL);
        data->w = s[6] | (s[7] << 8);
        data->h = s[8] | (s[9] << 8);
        if (n && data->w && data->h && data->h <= MAXPIXELS / data->w
            && (data->frames = AllocVec(n * sizeof(struct Frame), MEMF_ANY)))
        {
            find_frames(data, data->frames);
            data->count = n;
        }
    }
    if (!data->count)
    {
        FreeVec(data->file);
        data->file = NULL;
        data->src = NULL;
        data->current = -1;
        data->playing = FALSE;
        return;
    }
    data->vw = MAX(MIN((data->w * data->scale + 50) / 100, MUI_MAXMAX), 1);
    data->vh = MAX(MIN((data->h * data->scale + 50) / 100, MUI_MAXMAX), 1);
    data->current = MAX(MIN(data->current, data->count - 1), 0);
}

/*** Unpacking **************************************************************/

struct Work
{
    UWORD prefix[4096];
    UBYTE suffix[4096], stack[4097];
    ULONG map[256];             /* the colours as the canvas has them */
    UBYTE row[1];
};

static void add_dirty(struct GIFAnim_DATA *data, const struct Area *a)
{
    if (a->x0 >= a->x1 || a->y0 >= a->y1) return;
    if (data->dirty.x0 >= data->dirty.x1) { data->dirty = *a; return; }
    data->dirty.x0 = MIN(data->dirty.x0, a->x0);
    data->dirty.y0 = MIN(data->dirty.y0, a->y0);
    data->dirty.x1 = MAX(data->dirty.x1, a->x1);
    data->dirty.y1 = MAX(data->dirty.y1, a->y1);
}

static ULONG make_color(struct GIFAnim_DATA *data, const UBYTE *rgb)
{
    struct TagItem tags[] = {{OBP_Precision, data->precision}, {TAG_DONE, 0}};
    LONG pen;

    if (data->truecolor)
        return 0xff000000UL | ((ULONG)rgb[0] << 16) | ((UWORD)rgb[1] << 8) | rgb[2];
    pen = ObtainBestPenA(data->cm, rgb[0] * 0x01010101UL, rgb[1] * 0x01010101UL, rgb[2] * 0x01010101UL, tags);
    if (pen < 0 || pen > 255)
    {
        if (pen >= 0) ReleasePen(data->cm, pen);
        return OPAQUE;
    }
    if (data->held[pen]) ReleasePen(data->cm, pen);     /* once is enough */
    data->held[pen] = TRUE;
    return OPAQUE | pen;
}

/* where frame f is on the canvas */
static void frame_area(struct GIFAnim_DATA *data, const struct Frame *f, struct Area *a)
{
    const UBYTE *s = data->src + f->at;

    a->x0 = MIN(s[0] | (s[1] << 8), data->w);
    a->y0 = MIN(s[2] | (s[3] << 8), data->h);
    a->x1 = MIN(a->x0 + (s[4] | (s[5] << 8)), data->w);
    a->y1 = MIN(a->y0 + (s[6] | (s[7] << 8)), data->h);
}

/* a part of the canvas without a picture: transparent, or the background */
static void clear_area(struct GIFAnim_DATA *data, const struct Area *a)
{
    const UBYTE *s = data->src;
    ULONG c = 0;
    LONG x, y;

    if (!data->transparent && (s[10] & 0x80) && s[11] < 2 << (s[10] & 7)
        && 13 + s[11] * 3 + 3 <= data->size)
        c = make_color(data, s + 13 + s[11] * 3);
    for (y = a->y0; y < a->y1; y++)
        if (data->truecolor)
            for (x = a->x0; x < a->x1; x++) ((ULONG *)data->canvas)[y * data->w + x] = c;
        else
            for (x = a->x0; x < a->x1; x++) ((UWORD *)data->canvas)[y * data->w + x] = c;
    if (!c) data->erased = TRUE;
}

HOT static void put_row(struct GIFAnim_DATA *data, struct Work *w, const struct Area *a, LONG y, WORD trans)
{
    LONG n = a->x1 - a->x0, i;
    const UBYTE *p = w->row;

    if (data->truecolor)
    {
        ULONG *q = (ULONG *)data->canvas + y * data->w + a->x0;
        for (i = 0; i < n; i++, q++)
            if (p[i] != trans) *q = w->map[p[i]];
    }
    else
    {
        UWORD *q = (UWORD *)data->canvas + y * data->w + a->x0;
        for (i = 0; i < n; i++, q++)
            if (p[i] != trans) *q = w->map[p[i]];
    }
}

/* frame f unpacked onto the canvas; what is missing of a file that was cut
 * off stays as it was */
HOT static void unpack(struct GIFAnim_DATA *data, const struct Frame *f)
{
    static const UBYTE first_row[4] = {0, 4, 2, 1}, row_step[4] = {8, 8, 4, 2};
    const UBYTE *s = data->src, *end = s + data->size, *colors = s + 13;
    LONG p = f->at, fw = s[p + 4] | (s[p + 5] << 8), fh = s[p + 6] | (s[p + 7] << 8), i;
    UBYTE flags = s[p + 8], first = 0;
    LONG used = s[10] & 0x80 ? 2 << (s[10] & 7) : 0, x = 0, y = 0, pass = 0;
    UWORD min, bits, clear, avail, code, in, sp;
    LONG old = -1, block = 0, nacc = 0;
    ULONG acc = 0;
    struct Area a;
    struct Work *w;

    if (!fw || !fh || !(w = AllocVec(sizeof(*w) + fw, MEMF_ANY))) return;
    frame_area(data, f, &a);
    add_dirty(data, &a);
    s += p + 9;
    if (flags & 0x80)
    {
        colors = s;
        used = 2 << (flags & 7);
        s += used * 3;
    }
    for (i = 0; i < 256; i++)
        w->map[i] = 0;
    /* pens only for the colours the picture has: looked for when met */
    if (s >= end || (min = *s++) < 1 || min > 8) { FreeVec(w); return; }
    clear = 1 << min;
    avail = clear + 2;
    bits = min + 1;
    for (;;)
    {
        while (nacc < bits)
        {
            if (!block)
            {
                if (s >= end || !(block = *s++)) goto done;
            }
            if (s >= end) goto done;
            acc |= (ULONG)*s++ << nacc;
            nacc += 8;
            block--;
        }
        code = acc & ((1 << bits) - 1);
        acc >>= bits;
        nacc -= bits;
        if (code == clear)
        {
            avail = clear + 2;
            bits = min + 1;
            old = -1;
            continue;
        }
        if (code == clear + 1) break;
        sp = 0;
        in = code;
        if (old < 0)
        {
            if (code > clear) break;
        }
        else if (code >= avail)
        {
            if (code > avail) break;
            w->stack[sp++] = first;
            code = old;
        }
        while (code > clear)
        {
            w->stack[sp++] = w->suffix[code];
            code = w->prefix[code];
        }
        first = code;
        w->stack[sp++] = first;
        if (old >= 0 && avail < 4096)
        {
            w->prefix[avail] = old;
            w->suffix[avail++] = first;
            if (!(avail & (avail - 1)) && avail < 4096) bits++;
        }
        old = in;
        while (sp)
        {
            UBYTE v = w->stack[--sp];
            w->row[x] = v;
            if (!w->map[v] && v != f->trans)
            {
                static const UBYTE black[3] = {0, 0, 0};
                const UBYTE *c = colors + v * 3;
                w->map[v] = make_color(data, v < used && c + 3 <= end ? c : black);
            }
            if (++x < fw) continue;
            x = 0;
            if (a.y0 + y < a.y1) put_row(data, w, &a, a.y0 + y, f->trans);
            if (flags & 0x40)
            {
                y += row_step[pass];
                while (y >= fh && pass < 3) y = first_row[++pass];
            }
            else y++;
            if (y >= fh) goto done;
        }
    }
done:
    FreeVec(w);
}

/* the canvas under frame f before it is drawn, or put back */
static void keep(struct GIFAnim_DATA *data, const struct Frame *f, BOOL back)
{
    LONG each = data->truecolor ? 4 : 2, y, bytes;
    struct Area a;
    UBYTE *c, *k;

    frame_area(data, f, &a);
    bytes = (a.x1 - a.x0) * each;
    if (bytes <= 0 || a.y1 <= a.y0) return;
    if (!back)
    {
        FreeVec(data->saved);
        data->saved = AllocVec(bytes * (a.y1 - a.y0), MEMF_ANY);
    }
    if (!(k = data->saved)) return;
    c = (UBYTE *)data->canvas + (a.y0 * data->w + a.x0) * each;
    for (y = a.y0; y < a.y1; y++, c += data->w * each, k += bytes)
        CopyMem(back ? k : c, back ? c : k, bytes);
    if (back)
    {
        add_dirty(data, &a);
        data->erased = TRUE;
        FreeVec(data->saved);
        data->saved = NULL;
    }
}

/* frame n made on the canvas, from the one that is there when it comes later */
static void compose(struct GIFAnim_DATA *data, LONG n)
{
    struct Area all = {0, 0, data->w, data->h};

    if (!data->canvas || n < 0 || n == data->composed) return;
    if (n < data->composed) data->composed = -1;
    while (data->composed < n)
    {
        struct Frame *f = &data->frames[data->composed];
        struct Area a;
        if (data->composed < 0)
        {
            clear_area(data, &all);
            add_dirty(data, &all);
        }
        else if (f->disposal == 2)
        {
            frame_area(data, f, &a);
            clear_area(data, &a);
            add_dirty(data, &a);
        }
        else if (f->disposal == 3)
            keep(data, f, TRUE);
        f = &data->frames[++data->composed];
        if (f->disposal == 3) keep(data, f, FALSE);
        unpack(data, f);
    }
}

/*** Drawing ****************************************************************/

/* The screen's pixels x..x+w-1, y..y+h-1 of the picture, a pixel each byte or
 * ULONG in out, whose rows are mod pixels long; what is transparent stays as
 * it is there. The number of transparent pixels. */
HOT static LONG scale_part(struct GIFAnim_DATA *data, APTR out, LONG x, LONG y, LONG w, LONG h, LONG mod)
{
    LONG whole = data->w / data->vw, part = data->w % data->vw, holes = 0, start = x * data->w, i, j;

    for (j = 0; j < h; j++)
    {
        LONG at = (y + j) * data->h / data->vh * data->w + start / data->vw, rest = start % data->vw;
        if (data->truecolor)
        {
            const ULONG *p = (const ULONG *)data->canvas + at;
            ULONG *q = (ULONG *)out + j * mod;
            for (i = 0; i < w; i++, q++)
            {
                if (*p) *q = *p; else holes++;
                p += whole;
                if ((rest += part) >= data->vw) { rest -= data->vw; p++; }
            }
        }
        else
        {
            const UWORD *p = (const UWORD *)data->canvas + at;
            UBYTE *q = (UBYTE *)out + j * mod;
            for (i = 0; i < w; i++, q++)
            {
                if (*p) *q = *p; else holes++;
                p += whole;
                if ((rest += part) >= data->vw) { rest -= data->vw; p++; }
            }
        }
    }
    return holes;
}

static void draw(Object *obj, struct GIFAnim_DATA *data, const struct Area *a)
{
    LONG ox = _mleft(obj) + (_mwidth(obj) - data->vw) / 2, oy = _mtop(obj) + (_mheight(obj) - data->vh) / 2;
    LONG x0 = (a->x0 * data->vw + data->w - 1) / data->w, x1 = (a->x1 * data->vw + data->w - 1) / data->w;
    LONG y0 = (a->y0 * data->vh + data->h - 1) / data->h, y1 = (a->y1 * data->vh + data->h - 1) / data->h;
    LONG w, h, mod, holes;
    struct RastPort *rp = _rp(obj), temp;
    APTR out;

    /* only what is inside the object */
    x0 = MAX(x0, _mleft(obj) - ox);
    y0 = MAX(y0, _mtop(obj) - oy);
    x1 = MIN(x1, _mright(obj) + 1 - ox);
    y1 = MIN(y1, _mbottom(obj) + 1 - oy);
    w = x1 - x0;
    h = y1 - y0;
    if (w < 1 || h < 1) return;
    mod = (w + 15) & ~15;
    if (!(out = AllocVec(mod * h * (data->truecolor ? 4 : 1), MEMF_ANY))) return;
    ox += x0;
    oy += y0;
    holes = scale_part(data, out, x0, y0, w, h, mod);
    if (data->truecolor)
    {
        if (holes)
        {
            ReadPixelArray(out, 0, 0, mod * 4, rp, ox, oy, w, h, RECTFMT_ARGB);
            scale_part(data, out, x0, y0, w, h, mod);
        }
        WritePixelArray(out, 0, 0, mod * 4, rp, ox, oy, w, h, RECTFMT_ARGB);
    }
    else
    {
        InitRastPort(&temp);
        if ((temp.BitMap = AllocBitMap(mod + 16, 1, GetBitMapAttr(rp->BitMap, BMA_DEPTH), 0, NULL)))
        {
            if (holes)
            {
                ReadPixelArray8(rp, ox, oy, ox + w - 1, oy + h - 1, out, &temp);
                scale_part(data, out, x0, y0, w, h, mod);
            }
            if (((struct GfxBase *)GfxBase)->LibNode.lib_Version >= 40)
                WriteChunkyPixels(rp, ox, oy, ox + w - 1, oy + h - 1, out, mod);
            else
                WritePixelArray8(rp, ox, oy, ox + w - 1, oy + h - 1, out, &temp);
            WaitBlit();
            FreeBitMap(temp.BitMap);
        }
    }
    FreeVec(out);
}

/*** Playing ****************************************************************/

/* the timer as the state wants it */
static void arm(Object *obj, struct GIFAnim_DATA *data)
{
    BOOL want = data->shown && data->playing && data->count > 1;
    UWORD millis = want ? data->frames[data->current].millis : 0;

    if (want == data->armed && (!want || data->ihn.ihn_Millis == millis)) return;
    if (data->armed) DoMethod(_app(obj), MUIM_Application_RemInputHandler, (IPTR)&data->ihn);
    if ((data->armed = want))
    {
        data->ihn.ihn_Object = obj;
        data->ihn.ihn_Method = MUIM_GIFAnim_Tick;
        data->ihn.ihn_Flags = MUIIHNF_TIMER;
        data->ihn.ihn_Millis = millis;
        DoMethod(_app(obj), MUIM_Application_AddInputHandler, (IPTR)&data->ihn);
    }
}

/* frame n is the current one: shown when the object is */
static void show(Object *obj, struct GIFAnim_DATA *data, LONG n)
{
    data->current = n;
    compose(data, n);
    if (data->canvas) MUI_Redraw(obj, MADF_DRAWUPDATE);
    arm(obj, data);
}

/* the same by a method: told */
static IPTR go(Class *cl, Object *obj, LONG n)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);

    if (!data->count) return FALSE;
    if (n < 0) n = data->count - 1;
    else if (n >= data->count) n = 0;
    if (n != data->current)
    {
        show(obj, data, n);
        SetSuperAttrs(cl, obj, MUIA_GIFAnim_Current, n, TAG_DONE);
    }
    return TRUE;
}

IPTR GIFAnim__MUIM_GIFAnim_First(Class *cl, Object *obj, Msg msg)
{
    return go(cl, obj, 0);
}

IPTR GIFAnim__MUIM_GIFAnim_Last(Class *cl, Object *obj, Msg msg)
{
    return go(cl, obj, -1);
}

IPTR GIFAnim__MUIM_GIFAnim_Next(Class *cl, Object *obj, Msg msg)
{
    return go(cl, obj, ((struct GIFAnim_DATA *)INST_DATA(cl, obj))->current + 1);
}

IPTR GIFAnim__MUIM_GIFAnim_Pred(Class *cl, Object *obj, Msg msg)
{
    return go(cl, obj, ((struct GIFAnim_DATA *)INST_DATA(cl, obj))->current - 1);
}

IPTR GIFAnim__MUIM_GIFAnim_Play(Class *cl, Object *obj, struct MUIP_GIFAnim_Play *msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);

    if (data->loaded && !data->count) return FALSE;
    data->playing = (msg->flags & MUIV_GIFAnim_Play_On) != 0;
    data->once = (msg->flags & MUIV_GIFAnim_Play_Once & ~MUIV_GIFAnim_Play_On) != 0;
    if (data->playing && (msg->flags & MUIV_GIFAnim_Play_Rewind & ~MUIV_GIFAnim_Play_On)) go(cl, obj, 0);
    arm(obj, data);
    return data->count != 0;
}

IPTR GIFAnim__MUIM_GIFAnim_Tick(Class *cl, Object *obj, Msg msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);

    if (!data->armed) return 0;
    if (data->once && data->current >= data->count - 1)
    {
        data->playing = data->once = FALSE;
        arm(obj, data);
    }
    else
        go(cl, obj, data->current + 1);
    return 0;
}

/*** Methods ****************************************************************/

IPTR GIFAnim__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct TagItem *tags = msg->ops_AttrList;
    struct GIFAnim_DATA *data;
    const char *name;

    if (!(obj = (Object *)DoSuperMethodA(cl, obj, (Msg)msg))) return 0;
    data = INST_DATA(cl, obj);
    data->src = (const UBYTE *)GetTagData(MUIA_GIFAnim_Data, 0, tags);
    data->size = GetTagData(MUIA_GIFAnim_DataSize, 0, tags);
    name = (const char *)GetTagData(MUIA_GIFAnim_File, 0, tags);
    data->fallback = GetTagData(MUIA_GIFAnim_Fallback, TRUE, tags) != 0;
    data->transparent = GetTagData(MUIA_GIFAnim_Transparent, TRUE, tags) != 0;
    data->playing = GetTagData(MUIA_GIFAnim_Anim, TRUE, tags) != 0;
    data->current = GetTagData(MUIA_GIFAnim_Current, 0, tags);
    data->precision = GetTagData(MUIA_GIFAnim_Precision, PRECISION_IMAGE, tags);
    data->scale = GetTagData(MUIA_GIFAnim_Scale, 100, tags);
    data->scale = MAX(MIN(data->scale, 16383), 1);
    data->composed = -1;
    if (!data->src && name && (data->name = AllocVec(strlen(name) + 1, MEMF_ANY)))
        strcpy(data->name, name);
    if (!data->src && !data->name)
    {
        /* like MUI 5's: no object without a picture */
        CoerceMethod(cl, obj, OM_DISPOSE);
        return 0;
    }
    return (IPTR)obj;
}

IPTR GIFAnim__OM_DISPOSE(Class *cl, Object *obj, Msg msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);

    FreeVec(data->frames);
    FreeVec(data->file);
    FreeVec(data->name);
    data->frames = NULL;
    data->file = NULL;
    data->name = NULL;
    data->count = 0;
    return DoSuperMethodA(cl, obj, msg);
}

IPTR GIFAnim__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tags = msg->ops_AttrList, *tag;

    while ((tag = NextTagItem(&tags)))
        if (tag->ti_Tag == MUIA_GIFAnim_Current)
        {
            LONG n = tag->ti_Data;
            if (!data->loaded) data->current = MAX(n, 0);
            else if (data->count) show(obj, data, MAX(MIN(n, data->count - 1), 0));
        }
        else if (tag->ti_Tag == MUIA_GIFAnim_Transparent && !tag->ti_Data != !data->transparent)
        {
            data->transparent = tag->ti_Data != 0;
            data->composed = -1;
            compose(data, data->current);
            MUI_Redraw(obj, MADF_DRAWOBJECT);
        }
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR GIFAnim__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);
    ULONG v;

    switch (msg->opg_AttrID)
    {
    case MUIA_GIFAnim_Anim: v = data->playing; break;
    case MUIA_GIFAnim_Decoded: v = data->loaded; break;
    case MUIA_GIFAnim_Invalid: v = data->loaded && !data->count; break;
    case MUIA_GIFAnim_Pics: v = data->loaded ? data->count : -1; break;
    case MUIA_GIFAnim_Current: v = data->current; break;
    default: return DoSuperMethodA(cl, obj, (Msg)msg);
    }
    *msg->opg_Storage = v;
    return TRUE;
}

IPTR GIFAnim__MUIM_Setup(Class *cl, Object *obj, struct MUIP_Setup *msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);
    BOOL first = !data->loaded;

    if (!DoSuperMethodA(cl, obj, (Msg)msg)) return FALSE;
    if (first) load(data);
    if (!data->count && !data->fallback)
    {
        CoerceMethod(cl, obj, MUIM_Cleanup);
        return FALSE;
    }
    if (data->count)
    {
        data->truecolor = CyberGfxBase && GetBitMapAttr(_screen(obj)->RastPort.BitMap, BMA_DEPTH) > 8;
        data->cm = _screen(obj)->ViewPort.ColorMap;
        data->canvas = AllocVec(data->w * data->h * (data->truecolor ? 4 : 2), MEMF_ANY);
        data->composed = -1;
        compose(data, data->current);
    }
    if (first) SetSuperAttrs(cl, obj, MUIA_GIFAnim_Decoded, TRUE, TAG_DONE);
    return TRUE;
}

IPTR GIFAnim__MUIM_Cleanup(Class *cl, Object *obj, Msg msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);
    WORD i;

    FreeVec(data->canvas);
    FreeVec(data->saved);
    data->canvas = data->saved = NULL;
    data->composed = -1;
    for (i = 0; i < 256; i++)
        if (data->held[i])
        {
            ReleasePen(data->cm, i);
            data->held[i] = FALSE;
        }
    return DoSuperMethodA(cl, obj, msg);
}

IPTR GIFAnim__MUIM_Show(Class *cl, Object *obj, Msg msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);
    IPTR rc = DoSuperMethodA(cl, obj, msg);

    data->shown = rc != 0;
    arm(obj, data);
    return rc;
}

IPTR GIFAnim__MUIM_Hide(Class *cl, Object *obj, Msg msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);

    data->shown = FALSE;
    arm(obj, data);
    return DoSuperMethodA(cl, obj, msg);
}

IPTR GIFAnim__MUIM_AskMinMax(Class *cl, Object *obj, struct MUIP_AskMinMax *msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);
    LONG w = data->count ? MIN(data->vw, MUI_MAXMAX) : 2, h = data->count ? MIN(data->vh, MUI_MAXMAX) : 2;
    struct MUI_MinMax *mm;

    DoSuperMethodA(cl, obj, (Msg)msg);
    mm = msg->MinMaxInfo;
    mm->MinWidth += w;
    mm->DefWidth += w;
    mm->MaxWidth += w;
    mm->MinHeight += h;
    mm->DefHeight += h;
    if (data->count) mm->MaxHeight += h;
    else mm->MaxHeight = MUI_MAXMAX;
    return 0;
}

IPTR GIFAnim__MUIM_Draw(Class *cl, Object *obj, struct MUIP_Draw *msg)
{
    struct GIFAnim_DATA *data = INST_DATA(cl, obj);
    struct Area all = {0, 0, data->w, data->h}, dirty = data->dirty;

    DoSuperMethodA(cl, obj, (Msg)msg);
    if (!data->canvas || _mwidth(obj) < 1 || _mheight(obj) < 1) return 0;
    if (msg->flags & MADF_DRAWOBJECT) dirty = all;
    else if (!(msg->flags & MADF_DRAWUPDATE) || dirty.x0 >= dirty.x1) return 0;
    else if (data->erased && data->transparent)
        DoMethod(obj, MUIM_DrawBackground, _mleft(obj), _mtop(obj), _mwidth(obj), _mheight(obj),
            _mleft(obj), _mtop(obj), 0);
    if (data->erased && data->transparent) dirty = all;
    draw(obj, data, &dirty);
    data->dirty.x0 = data->dirty.x1 = data->dirty.y0 = data->dirty.y1 = 0;
    data->erased = FALSE;
    return 0;
}
