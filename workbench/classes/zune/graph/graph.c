/*
    Copyright (C) 2017-2022, The AROS Development Team. All rights reserved.
    Copyright (C) 2027, OpenMUI.

    Graph.mcc: values read by a hook at an interval, drawn as curves that
    move to the left. The names and numbers are AROS's (graph.h); the code
    is written anew: whole numbers only, drawn off screen, source handles
    that stay valid when more sources are added.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfxmacros.h>

#include <aros/debug.h>
#include <aros/asmcall.h>

#include <proto/alib.h>
#include <proto/exec.h>
#include <proto/muimaster.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include <string.h>

#include "graph.h"
#include "graph_intern.h"

#define ForSources(d, s) \
    for (s = (struct Graph_Source *)(d)->sources.mlh_Head; s->node.mln_Succ; \
         s = (struct Graph_Source *)s->node.mln_Succ)

/* v of max as a part of size (at most 16 bits), without overflow */
static ULONG scale(ULONG v, ULONG size, ULONG max)
{
    if (v >= max)
        return size;
    while (max > 0xffff)
    {
        max >>= 1;
        v >>= 1;
    }
    return v * size / max;
}

static ULONG *new_values(ULONG room)
{
    return AllocVec(room * sizeof(ULONG), MEMF_ANY | MEMF_CLEAR);
}

/* room for the values of a whole period; the newest are kept */
static void resize(struct Graph_DATA *data)
{
    ULONG room = data->entries ? data->entries : data->permax / data->interval + 1;
    ULONG keep;
    struct Graph_Source *s;

    if (room < 2)
        room = 2;
    if (room > 16000)
        room = 16000;
    if (room == data->room)
        return;
    keep = data->used < room ? data->used : room;

    /* all or nothing: every source has the same number */
    {
        struct Graph_Source *t;
        ULONG **fresh = AllocVec(data->sourcecount * sizeof(ULONG *) + 4, MEMF_ANY);
        ULONG i = 0;

        if (!fresh)
            return;
        ForSources(data, s)
        {
            if (!(fresh[i] = new_values(room)))
            {
                while (i)
                    FreeVec(fresh[--i]);
                FreeVec(fresh);
                return;
            }
            i++;
        }
        i = 0;
        ForSources(data, t)
        {
            CopyMem(t->values + data->used - keep, fresh[i], keep * sizeof(ULONG));
            FreeVec(t->values);
            t->values = fresh[i++];
        }
        FreeVec(fresh);
    }
    data->room = room;
    data->used = keep;
}

static struct Graph_Source *add_source(struct Graph_DATA *data)
{
    struct Graph_Source *s = AllocVec(sizeof(*s), MEMF_ANY | MEMF_CLEAR);

    if (s)
    {
        if (!(s->values = new_values(data->room)))
        {
            FreeVec(s);
            return NULL;
        }
        s->own[0] = s->own[1] = s->pen[0] = s->pen[1] = -1;
        AddTail((struct List *)&data->sources, (struct Node *)s);
        data->sourcecount++;
    }
    return s;
}

static LONG get_pen(Object *obj, ULONG r, ULONG g, ULONG b)
{
    return ObtainBestPen(_screen(obj)->ViewPort.ColorMap, r, g, b,
        OBP_Precision, PRECISION_GUI, OBP_FailIfBad, FALSE, TAG_DONE);
}

static void free_pen(Object *obj, LONG *pen)
{
    if (*pen != -1)
        ReleasePen(_screen(obj)->ViewPort.ColorMap, *pen);
    *pen = -1;
}

static void source_pen(Object *obj, struct Graph_Source *s, int i)
{
    free_pen(obj, &s->pen[i]);
    if (s->rgb[i])
        s->pen[i] = get_pen(obj, s->rgb[i][0], s->rgb[i][1], s->rgb[i][2]);
}

static LONG use_pen(struct Graph_Source *s, int i)
{
    return s->own[i] != -1 ? s->own[i] : s->pen[i];
}

/* the timer runs while the object is set up and has an interval */
static void set_timer(Object *obj, struct Graph_DATA *data, BOOL on)
{
    if (data->timer == on)
        return;
    data->timer = on;
    DoMethod(_app(obj), on ? MUIM_Application_AddInputHandler :
        MUIM_Application_RemInputHandler, (IPTR)&data->ihn);
}

static void parse_tags(Object *obj, struct Graph_DATA *data, struct TagItem *tags)
{
    struct TagItem *tag;
    BOOL redraw = FALSE, size = FALSE;

    while ((tag = NextTagItem(&tags)))
    {
        ULONG v = tag->ti_Data;

        switch (tag->ti_Tag)
        {
        case MUIA_Graph_InfoText:
            FreeVec(data->text);
            data->text = NULL;
            if (v && (data->text = AllocVec(strlen((char *)v) + 1, MEMF_ANY)))
                strcpy(data->text, (char *)v);
            redraw = TRUE;
            break;
        case MUIA_Graph_Aggregate:
            data->aggregate = v != 0;
            redraw = TRUE;
            break;
        case MUIA_Graph_ManualRefresh:
            data->manual = v != 0;
            break;
        case MUIA_Graph_ValueCeiling:
            data->valmax = v ? v : 1;
            redraw = TRUE;
            break;
        case MUIA_Graph_ValueStep:
            data->valstep = v ? v : 1;
            redraw = TRUE;
            break;
        case MUIA_Graph_PeriodCeiling:
            data->permax = v ? v : 1;
            redraw = size = TRUE;
            break;
        case MUIA_Graph_PeriodStep:
            data->perstep = v ? v : 1;
            data->elapsed = 0;
            redraw = TRUE;
            break;
        case MUIA_Graph_EntryCount:
            data->entries = v;
            redraw = size = TRUE;
            break;
        case MUIA_Graph_PeriodInterval:
            if (data->timer)
                set_timer(obj, data, FALSE);
            if ((data->periodic = v != 0))
            {
                data->interval = v > 65535 ? 65535 : v;
                data->ihn.ihn_Millis = data->interval;
                redraw = size = TRUE;
                if (data->setup)
                    set_timer(obj, data, TRUE);
            }
            break;
        }
    }
    if (size)
        resize(data);
    if (redraw && data->shown)
        MUI_Redraw(obj, MADF_DRAWUPDATE);
}

/*** Methods ****************************************************************/
IPTR Graph__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct Graph_DATA *data;

    obj = (Object *)DoSuperNewTags(cl, obj, NULL,
        MUIA_InnerLeft,   4,
        MUIA_InnerTop,    4,
        MUIA_InnerRight,  4,
        MUIA_InnerBottom, 4,
        TAG_MORE, (IPTR)msg->ops_AttrList);
    if (!obj)
        return 0;

    data = INST_DATA(cl, obj);
    NEWLIST((struct List *)&data->sources);
    data->back = data->axis = data->grid = -1;
    data->valmax = 100;
    data->valstep = 10;
    data->permax = 10000;
    data->perstep = 1000;
    data->interval = 1000;
    data->ihn.ihn_Flags = MUIIHNF_TIMER;
    data->ihn.ihn_Method = MUIM_Graph_Timer;
    data->ihn.ihn_Object = obj;
    data->ihn.ihn_Millis = 1000;
    resize(data);
    parse_tags(obj, data, msg->ops_AttrList);

    if (!data->room || !add_source(data))
    {
        CoerceMethod(cl, obj, OM_DISPOSE);
        return 0;
    }
    return (IPTR)obj;
}

IPTR Graph__OM_DISPOSE(Class *cl, Object *obj, Msg msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    struct Graph_Source *s;

    while ((s = (struct Graph_Source *)RemHead((struct List *)&data->sources)))
    {
        FreeVec(s->values);
        FreeVec(s);
    }
    FreeVec(data->text);
    data->text = NULL;
    return DoSuperMethodA(cl, obj, msg);
}

IPTR Graph__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    parse_tags(obj, INST_DATA(cl, obj), msg->ops_AttrList);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Graph__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    ULONG v;

    switch (msg->opg_AttrID)
    {
    case MUIA_Graph_InfoText:       v = (ULONG)data->text; break;
    case MUIA_Graph_EntryCount:     v = data->entries ? data->room : data->room - 1; break;
    case MUIA_Graph_Aggregate:      v = data->aggregate; break;
    case MUIA_Graph_ManualRefresh:  v = data->manual; break;
    case MUIA_Graph_PeriodCeiling:  v = data->permax; break;
    case MUIA_Graph_PeriodStep:     v = data->perstep; break;
    case MUIA_Graph_PeriodInterval: v = data->interval; break;
    case MUIA_Graph_ValueCeiling:   v = data->valmax; break;
    case MUIA_Graph_ValueStep:      v = data->valstep; break;
    default:
        return DoSuperMethodA(cl, obj, (Msg)msg);
    }
    *msg->opg_Storage = v;
    return TRUE;
}

IPTR Graph__MUIM_Setup(Class *cl, Object *obj, struct MUIP_Setup *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    struct Graph_Source *s;

    if (!DoSuperMethodA(cl, obj, (Msg)msg))
        return FALSE;

    data->back = get_pen(obj, 0xF2F2F2F2, 0xF8F8F8F8, 0xFAFAFAFA);
    data->axis = get_pen(obj, 0x7A7A7A7A, 0xC5C5C5C5, 0xDEDEDEDE);
    data->grid = get_pen(obj, 0x85858585, 0xD3D3D3D3, 0xEDEDEDED);
    ForSources(data, s)
    {
        source_pen(obj, s, 0);
        source_pen(obj, s, 1);
    }
    data->setup = TRUE;
    if (data->periodic)
        set_timer(obj, data, TRUE);
    return TRUE;
}

IPTR Graph__MUIM_Cleanup(Class *cl, Object *obj, struct MUIP_Cleanup *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    struct Graph_Source *s;

    set_timer(obj, data, FALSE);
    data->setup = FALSE;
    ForSources(data, s)
    {
        free_pen(obj, &s->pen[0]);
        free_pen(obj, &s->pen[1]);
    }
    free_pen(obj, &data->back);
    free_pen(obj, &data->axis);
    free_pen(obj, &data->grid);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Graph__MUIM_Show(Class *cl, Object *obj, struct MUIP_Show *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);

    return data->shown = DoSuperMethodA(cl, obj, (Msg)msg) != 0;
}

IPTR Graph__MUIM_Hide(Class *cl, Object *obj, struct MUIP_Hide *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);

    data->shown = FALSE;
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Graph__MUIM_AskMinMax(Class *cl, Object *obj, struct MUIP_AskMinMax *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    ULONG w = data->permax / data->perstep, h = data->valmax / data->valstep;

    DoSuperMethodA(cl, obj, (Msg)msg);
    if (w > 40)
        w = 40;
    if (h > 20)
        h = 20;
    msg->MinMaxInfo->MinWidth  += w * 2;
    msg->MinMaxInfo->MinHeight += h * 2;
    msg->MinMaxInfo->DefWidth  += w * 10;
    msg->MinMaxInfo->DefHeight += h * 10;
    msg->MinMaxInfo->MaxWidth   = MUI_MAXMAX;
    msg->MinMaxInfo->MaxHeight  = MUI_MAXMAX;
    return TRUE;
}

/* where the curves go: a rectangle of a RastPort */
struct canvas
{
    struct RastPort *rp;
    WORD x, y, w, h;
};

static ULONG value_at(struct Graph_DATA *data, struct Graph_Source *s, ULONG i)
{
    ULONG sum = 0;

    if (!data->aggregate)
        return s->values[i];
    ForSources(data, s)
        sum += s->values[i] / data->sourcecount;
    return sum;
}

/* A curve ends at the right edge with its newest value. As an area it needs
   the RastPort's AreaInfo and TmpRas. */
static void curve(struct Graph_DATA *data, struct Graph_Source *s, struct canvas *c, BOOL area)
{
    WORD right = c->x + c->w - 1, bottom = c->y + c->h - 1, x = right, y = bottom;
    ULONG i = data->used, age = 0;
    BOOL first = TRUE;

    while (i-- && age <= data->permax)
    {
        x = right - scale(age, c->w - 1, data->permax);
        y = bottom - scale(value_at(data, s, i), c->h - 1, data->valmax);
        if (area)
        {
            if (first)
                AreaMove(c->rp, x, bottom);
            AreaDraw(c->rp, x, y);
        }
        else
        {
            if (first)
                Move(c->rp, x, y);
            Draw(c->rp, x, y);
        }
        first = FALSE;
        age += data->interval;
    }
    if (area && !first)
    {
        AreaDraw(c->rp, x, bottom);
        AreaEnd(c->rp);
    }
}

static void areas(struct Graph_DATA *data, struct canvas *c)
{
    static const UWORD dither[] = { 0x5555, 0xAAAA };
    struct AreaInfo ai;
    struct TmpRas tr;
    struct Graph_Source *s;
    UWORD points = data->used + 4;
    PLANEPTR ras;
    APTR vectors;

    if (data->used < 2 || !(vectors = AllocVec(points * 5, MEMF_ANY | MEMF_CLEAR)))
        return;
    if ((ras = AllocRaster(c->x + c->w, c->h)))
    {
        InitArea(&ai, vectors, points);
        InitTmpRas(&tr, ras, RASSIZE(c->x + c->w, c->h));
        c->rp->AreaInfo = &ai;
        c->rp->TmpRas = &tr;
        ForSources(data, s)
        {
            LONG pen = use_pen(s, 1);

            if (pen == -1)
            {
                /* no colour of its own: the line's, every other pixel */
                if ((pen = use_pen(s, 0)) == -1)
                    continue;
                SetAfPt(c->rp, (UWORD *)dither, 1);
            }
            SetAPen(c->rp, pen);
            curve(data, s, c, TRUE);
            SetAfPt(c->rp, NULL, 0);
            if (data->aggregate)
                break;
        }
        WaitBlit();
        c->rp->AreaInfo = NULL;
        c->rp->TmpRas = NULL;
        FreeRaster(ras, c->x + c->w, c->h);
    }
    FreeVec(vectors);
}

static void line(struct RastPort *rp, WORD x1, WORD y1, WORD x2, WORD y2)
{
    Move(rp, x1, y1);
    Draw(rp, x2, y2);
}

static void paint(Object *obj, struct Graph_DATA *data, struct canvas *c)
{
    struct RastPort *rp = c->rp;
    WORD right = c->x + c->w - 1, bottom = c->y + c->h - 1;
    LONG back = data->back, axis = data->axis, grid = data->grid;
    struct Graph_Source *s;
    ULONG v, step;

    /* few colours: the best match for the lines can be the background */
    if (axis == back)
        axis = _pens(obj)[MPEN_SHADOW];
    if (grid == back)
        grid = _pens(obj)[MPEN_HALFSHADOW];

    SetDrMd(rp, JAM1);
    SetAPen(rp, back);
    RectFill(rp, c->x, c->y, right, bottom);
    areas(data, c);

    /* the grid, no closer than two pixels */
    SetAPen(rp, grid);
    step = data->perstep;
    if (step < data->permax / (c->w / 2 + 1))
        step = data->permax / (c->w / 2 + 1);
    for (v = data->elapsed % step; v < data->permax; v += step)
    {
        WORD x = right - scale(v, c->w - 1, data->permax);

        line(rp, x, c->y, x, bottom);
        if (v + step < v)
            break;
    }
    step = data->valstep;
    if (step < data->valmax / (c->h / 2 + 1))
        step = data->valmax / (c->h / 2 + 1);
    for (v = step; v < data->valmax; v += step)
    {
        WORD y = bottom - scale(v, c->h - 1, data->valmax);

        line(rp, c->x, y, right, y);
        if (v + step < v)
            break;
    }

    SetAPen(rp, axis);
    line(rp, c->x, c->y, right, c->y);
    Draw(rp, right, bottom);
    Draw(rp, c->x, bottom);
    Draw(rp, c->x, c->y);

    ForSources(data, s)
    {
        LONG pen = use_pen(s, 0);

        SetAPen(rp, pen != -1 ? pen : _pens(obj)[MPEN_TEXT]);
        curve(data, s, c, FALSE);
        if (data->aggregate)
            break;
    }

    if (data->text && *data->text)
    {
        CONST_STRPTR p = data->text, e;
        struct TextFont *font = _font(obj);
        WORD y, lines = 1;

        for (e = p; *e; e++)
            lines += *e == '\n';
        SetFont(rp, font);
        SetAPen(rp, _pens(obj)[MPEN_TEXT]);
        for (y = c->y + (c->h - lines * font->tf_YSize) / 2; *p; y += font->tf_YSize)
        {
            struct TextExtent te;
            ULONG n;

            for (e = p; *e && *e != '\n'; e++)
                ;
            if (y >= c->y && y + font->tf_YSize <= c->y + c->h
                && (n = TextFit(rp, p, e - p, &te, NULL, 1, c->w, font->tf_YSize)))
            {
                Move(rp, c->x + (c->w - te.te_Width) / 2, y + font->tf_Baseline);
                Text(rp, p, n);
            }
            p = *e ? e + 1 : e;
        }
    }
}

IPTR Graph__MUIM_Draw(Class *cl, Object *obj, struct MUIP_Draw *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    struct RastPort off;
    struct canvas c;
    struct BitMap *bm;

    DoSuperMethodA(cl, obj, (Msg)msg);
    if (!(msg->flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE)))
        return 0;
    c.w = _mwidth(obj);
    c.h = _mheight(obj);
    if (c.w < 2 || c.h < 2)
        return 0;

    /* off screen, so that it does not flicker; without memory for that, straight
       to the window */
    bm = AllocBitMap(c.w, c.h, GetBitMapAttr(_rp(obj)->BitMap, BMA_DEPTH),
        BMF_MINPLANES, _rp(obj)->BitMap);
    if (bm)
    {
        InitRastPort(&off);
        off.BitMap = bm;
        c.x = c.y = 0;
    }
    else
    {
        off = *_rp(obj);
        c.x = _mleft(obj);
        c.y = _mtop(obj);
    }
    c.rp = &off;
    paint(obj, data, &c);
    if (bm)
    {
        BltBitMapRastPort(bm, 0, 0, _rp(obj), _mleft(obj), _mtop(obj), c.w, c.h, 0xC0);
        WaitBlit();
        FreeBitMap(bm);
    }
    return 0;
}

IPTR Graph__MUIM_Graph_GetSourceHandle(Class *cl, Object *obj, struct MUIP_Graph_GetSourceHandle *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    struct Graph_Source *s;
    ULONG n = msg->SourceNo;

    while (data->sourcecount <= n)
        if (!add_source(data))
            return 0;
    ForSources(data, s)
        if (!n--)
            break;
    return (IPTR)s;
}

IPTR Graph__MUIM_Graph_SetSourceAttrib(Class *cl, Object *obj, struct MUIP_Graph_SetSourceAttrib *msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    struct Graph_Source *s = msg->SourceHandle;
    int i = 0;

    if (!s)
        return FALSE;
    switch (msg->Attrib)
    {
    case MUIV_Graph_Source_ReadHook:
        s->read = (struct Hook *)msg->AttribVal;
        break;
    case MUIV_Graph_Source_FillPenSrc:
        i = 1;
        /* fall through */
    case MUIV_Graph_Source_PenSrc:
        s->rgb[i] = (const ULONG *)msg->AttribVal;
        if (data->setup)
            source_pen(obj, s, i);
        break;
    case MUIV_Graph_Source_FillPen:
        i = 1;
        /* fall through */
    case MUIV_Graph_Source_Pen:
        s->own[i] = (LONG)msg->AttribVal;
        break;
    default:
        return FALSE;
    }
    return TRUE;
}

IPTR Graph__MUIM_Graph_Reset(Class *cl, Object *obj, Msg msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);

    data->used = 0;
    data->elapsed = 0;
    if (data->shown)
        MUI_Redraw(obj, MADF_DRAWUPDATE);
    return TRUE;
}

IPTR Graph__MUIM_Graph_Timer(Class *cl, Object *obj, Msg msg)
{
    struct Graph_DATA *data = INST_DATA(cl, obj);
    struct Graph_Source *s;

    if (!data->periodic)
        return 0;

    data->elapsed = (data->elapsed + data->interval) % data->perstep;
    if (data->used == data->room)
    {
        ForSources(data, s)
            memmove(s->values, s->values + 1, (data->room - 1) * sizeof(ULONG));
        data->used--;
    }
    ForSources(data, s)
    {
        ULONG *value = &s->values[data->used];

        *value = 0;
        if (s->read)
            CallHookPkt(s->read, value, s->read->h_Data);
    }
    data->used++;

    if (data->shown && !data->manual)
        MUI_Redraw(obj, MADF_DRAWUPDATE);
    SET(obj, MUIA_Graph_PeriodicTick, TRUE);
    return 0;
}
