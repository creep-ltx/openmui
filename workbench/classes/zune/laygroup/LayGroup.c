/*
    LayGroup.mcc for OpenMUI: a virtual group that puts its objects in rows,
    as many in each as its width allows (Alessandro Zummo's).

    Written from the class's public documentation. Only a program that asks for
    it opens this file. The rows are a layout hook of the group; with
    MUIA_LayGroup_Selection a frame drawn with the mouse selects the objects
    it touches (with Ctrl it changes them).
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfxmacros.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include "LayGroup_mcc.h"

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

struct LayGroup_DATA
{
    struct Hook hook;
    LONG hspace, vspace, left, top;     /* left, top: -1 in the middle */
    ULONG number, columns, rows;        /* of the last layout */
    BOOL same, ask, select, listening, drawing;
    struct MUI_EventHandlerNode ehn;
    UBYTE *before;                      /* the objects' state before the frame */
    ULONG states;
    WORD x0, y0, x1, y1;                /* the frame, in the window */
};

/* the next object that is shown */
static Object *next_child(Object **state)
{
    Object *child;

    while ((child = NextObject(state)) && !XGET(child, MUIA_ShowMe));
    return child;
}

static ULONG count_children(Object *obj)
{
    struct List *list = NULL;
    Object *state;
    ULONG n = 0;

    get(obj, MUIA_Group_ChildList, &list);
    if (!list) return 0;
    state = (Object *)list->lh_Head;
    while (NextObject(&state)) n++;
    return n;
}

static void child_size(Object *obj, struct LayGroup_DATA *data, Object *child, struct MUI_LayGroup_Layout *l)
{
    l->lgl_Object = child;
    l->lgl_Width = _defwidth(child);
    l->lgl_Height = _defheight(child);
    if (data->ask && !data->same) DoMethod(obj, MUIM_LayGroup_AskLayout, (IPTR)l);
    l->lgl_Width = MAX(_minwidth(child), MIN(l->lgl_Width, _maxwidth(child)));
    l->lgl_Height = MAX(_minheight(child), MIN(l->lgl_Height, _maxheight(child)));
}

struct Rows
{
    LONG width, height;     /* what the objects take, without the offsets */
    ULONG columns, rows;
    BOOL failed;
};

/* the objects in rows of at most width pixels; placed at left, top or only
 * measured */
static void do_rows(Object *obj, struct LayGroup_DATA *data, struct MinList *list, LONG width,
    BOOL place, LONG left, LONG top, struct Rows *r)
{
    struct MUI_LayGroup_Layout l = {NULL, 0, 0};
    Object *state = (Object *)list->mlh_Head, *child;
    LONG x = 0, y = 0, high = 0;
    ULONG n = 0;

    r->width = r->height = 0;
    r->columns = r->rows = 0;
    r->failed = FALSE;
    while ((child = next_child(&state)))
    {
        if (!data->same || !l.lgl_Object) child_size(obj, data, child, &l);
        if (n && x + l.lgl_Width > width)
        {
            y += high + data->vspace;
            x = high = n = 0;
        }
        if (!n++) r->rows++;
        if (place && !MUI_Layout(child, left + x, top + y, l.lgl_Width, l.lgl_Height, 0)) r->failed = TRUE;
        if (n > r->columns) r->columns = n;
        if (x + l.lgl_Width > r->width) r->width = x + l.lgl_Width;
        if (l.lgl_Height > high) high = l.lgl_Height;
        r->height = y + high;
        x += l.lgl_Width + data->hspace;
    }
}

static ULONG layout(struct Hook *hook, Object *obj, struct MUI_LayoutMsg *lm)
{
    struct LayGroup_DATA *data = (struct LayGroup_DATA *)hook;
    LONG left = MAX(data->left, 0), top = MAX(data->top, 0), n = 0, side = 1;
    Object *state, *child;
    struct Rows r;

    if (lm->lm_Type == MUILM_MINMAX)
    {
        LONG w = 1, h = 1;
        state = (Object *)lm->lm_Children->mlh_Head;
        while ((child = next_child(&state)))
        {
            w = MAX(w, _defwidth(child));
            h = MAX(h, _defheight(child));
            n++;
        }
        while (side * side < n) side++;     /* by default about a square */
        lm->lm_MinMax.MinWidth = MIN(w + left, MUI_MAXMAX);
        lm->lm_MinMax.MinHeight = MIN(h + top, MUI_MAXMAX);
        lm->lm_MinMax.DefWidth = MIN(left + side * (w + data->hspace), MUI_MAXMAX);
        lm->lm_MinMax.DefHeight = MIN(top + side * (h + data->vspace), MUI_MAXMAX);
        lm->lm_MinMax.MaxWidth = lm->lm_MinMax.MaxHeight = MUI_MAXMAX;
        return 0;
    }
    if (lm->lm_Type != MUILM_LAYOUT) return MUILM_UNKNOWN;

    if (data->left < 0 || data->top < 0)
    {
        do_rows(obj, data, lm->lm_Children, lm->lm_Layout.Width - left, FALSE, 0, 0, &r);
        if (data->left < 0) left = MAX((lm->lm_Layout.Width - r.width) / 2, 0);
        if (data->top < 0) top = MAX((lm->lm_Layout.Height - r.height) / 2, 0);
        do_rows(obj, data, lm->lm_Children, lm->lm_Layout.Width - MAX(data->left, 0), TRUE, left, top, &r);
    }
    else
        do_rows(obj, data, lm->lm_Children, lm->lm_Layout.Width - left, TRUE, left, top, &r);
    data->columns = r.columns;
    data->rows = r.rows;
    lm->lm_Layout.Width = MAX(lm->lm_Layout.Width, left + r.width);
    lm->lm_Layout.Height = MAX(lm->lm_Layout.Height, top + r.height);
    return !r.failed;
}

/*** The selection frame ****************************************************/

static void draw_frame(Object *obj, struct LayGroup_DATA *data)
{
    struct RastPort *rp = _rp(obj);
    WORD l = MIN(data->x0, data->x1), r = MAX(data->x0, data->x1);
    WORD t = MIN(data->y0, data->y1), b = MAX(data->y0, data->y1);
    UBYTE mode = rp->DrawMode;
    UWORD pattern = rp->LinePtrn;

    SetDrMd(rp, COMPLEMENT);
    SetDrPt(rp, 0xcccc);
    Move(rp, l, t);
    Draw(rp, r, t);
    Draw(rp, r, b);
    Draw(rp, l, b);
    Draw(rp, l, t);
    SetDrPt(rp, pattern);
    SetDrMd(rp, mode);
}

/* the objects the frame touches selected (changed, with Ctrl); at the start
 * with start TRUE their state is kept, or cleared without Ctrl */
static void select_children(Object *obj, struct LayGroup_DATA *data, BOOL start, BOOL toggle)
{
    WORD l = MIN(data->x0, data->x1), r = MAX(data->x0, data->x1);
    WORD t = MIN(data->y0, data->y1), b = MAX(data->y0, data->y1);
    struct List *list = NULL;
    Object *state, *child;
    ULONG i = 0;

    get(obj, MUIA_Group_ChildList, &list);
    if (!list) return;
    state = (Object *)list->lh_Head;
    while ((child = NextObject(&state)) && i < data->states)
    {
        BOOL is = XGET(child, MUIA_Selected) != 0, want;
        if (start) data->before[i] = toggle && is;
        want = data->before[i++];
        if (XGET(child, MUIA_ShowMe) && _left(child) <= r && _right(child) >= l
            && _top(child) <= b && _bottom(child) >= t && !start)
            want = !want;
        if (want != is) set(child, MUIA_Selected, want);
    }
}

static BOOL on_child(Object *obj, WORD x, WORD y)
{
    struct List *list = NULL;
    Object *state, *child;

    get(obj, MUIA_Group_ChildList, &list);
    state = (Object *)list->lh_Head;
    while ((child = next_child(&state)))
        if (x >= _left(child) && x <= _right(child) && y >= _top(child) && y <= _bottom(child)) return TRUE;
    return FALSE;
}

static void listen(Object *obj, struct LayGroup_DATA *data, ULONG events)
{
    if (data->listening) DoMethod(_win(obj), MUIM_Window_RemEventHandler, (IPTR)&data->ehn);
    data->ehn.ehn_Events = events;
    if ((data->listening = events != 0)) DoMethod(_win(obj), MUIM_Window_AddEventHandler, (IPTR)&data->ehn);
}

static void end_frame(Object *obj, struct LayGroup_DATA *data)
{
    if (!data->drawing) return;
    draw_frame(obj, data);
    data->drawing = FALSE;
    FreeVec(data->before);
    data->before = NULL;
}

IPTR LayGroup__MUIM_HandleEvent(Class *cl, Object *obj, struct MUIP_HandleEvent *msg)
{
    struct LayGroup_DATA *data = INST_DATA(cl, obj);
    struct IntuiMessage *im = msg->imsg;
    WORD x, y;

    if (!im) return 0;
    x = MAX(_mleft(obj), MIN(im->MouseX, _mright(obj)));
    y = MAX(_mtop(obj), MIN(im->MouseY, _mbottom(obj)));
    if (im->Class == IDCMP_MOUSEBUTTONS && im->Code == SELECTDOWN && !data->drawing)
    {
        if (x != im->MouseX || y != im->MouseY || on_child(obj, x, y)) return 0;
        data->states = count_children(obj);
        if (!(data->before = AllocVec(data->states + 1, MEMF_ANY))) return 0;
        data->x0 = data->x1 = x;
        data->y0 = data->y1 = y;
        select_children(obj, data, TRUE, (im->Qualifier & IEQUALIFIER_CONTROL) != 0);
        data->drawing = TRUE;
        draw_frame(obj, data);
        listen(obj, data, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE);
        return MUI_EventHandlerRC_Eat;
    }
    if (!data->drawing) return 0;
    if (im->Class == IDCMP_MOUSEMOVE && (x != data->x1 || y != data->y1))
    {
        draw_frame(obj, data);
        data->x1 = x;
        data->y1 = y;
        select_children(obj, data, FALSE, FALSE);
        draw_frame(obj, data);
    }
    else if (im->Class == IDCMP_MOUSEBUTTONS && im->Code == SELECTUP)
    {
        end_frame(obj, data);
        listen(obj, data, IDCMP_MOUSEBUTTONS);
    }
    return MUI_EventHandlerRC_Eat;
}

/*** Methods ****************************************************************/

/* the attributes of a new object or a set; TRUE when the places change */
static BOOL set_attrs(struct LayGroup_DATA *data, struct TagItem *tags)
{
    struct TagItem *tag;
    BOOL changed = FALSE;

    while ((tag = NextTagItem(&tags)))
    {
        LONG v = tag->ti_Data, *field = NULL, least = 0;
        switch (tag->ti_Tag)
        {
        case MUIA_LayGroup_Spacing:
            v = MAX(v, 0);
            changed |= data->hspace != v || data->vspace != v;
            data->hspace = data->vspace = v;
            break;
        case MUIA_LayGroup_HorizSpacing: field = &data->hspace; break;
        case MUIA_LayGroup_VertSpacing: field = &data->vspace; break;
        case MUIA_LayGroup_LeftOffset: field = &data->left; least = -1; break;
        case MUIA_LayGroup_TopOffset: field = &data->top; least = -1; break;
        }
        v = MAX(v, least);
        if (field && *field != v)
        {
            *field = v;
            changed = TRUE;
        }
    }
    return changed;
}

IPTR LayGroup__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct LayGroup_DATA *data;

    if (!(obj = (Object *)DoSuperMethodA(cl, obj, (Msg)msg))) return 0;
    data = INST_DATA(cl, obj);
    data->hook.h_Entry = (HOOKFUNC)HookEntry;
    data->hook.h_SubEntry = (HOOKFUNC)layout;
    data->hspace = data->vspace = MUIV_LayGroup_Spacing_Default;
    data->same = GetTagData(MUIA_Group_SameSize, FALSE, msg->ops_AttrList) != 0;
    data->ask = GetTagData(MUIA_LayGroup_AskLayout, FALSE, msg->ops_AttrList) != 0;
    data->select = GetTagData(MUIA_LayGroup_Selection, 0, msg->ops_AttrList) != 0;
    data->ehn.ehn_Object = obj;
    data->ehn.ehn_Class = cl;
    set_attrs(data, msg->ops_AttrList);
    SetSuperAttrs(cl, obj, MUIA_Group_Forward, FALSE, MUIA_Group_LayoutHook, (IPTR)&data->hook, TAG_DONE);
    return (IPTR)obj;
}

IPTR LayGroup__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    BOOL changed = set_attrs(INST_DATA(cl, obj), msg->ops_AttrList);
    IPTR rc = DoSuperMethodA(cl, obj, (Msg)msg);

    if (changed && muiRenderInfo(obj) && DoMethod(obj, MUIM_Group_InitChange))
        DoMethod(obj, MUIM_Group_ExitChange);
    return rc;
}

IPTR LayGroup__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct LayGroup_DATA *data = INST_DATA(cl, obj);
    ULONG v;

    switch (msg->opg_AttrID)
    {
    case MUIA_LayGroup_ChildNumber: v = count_children(obj); break;
    case MUIA_LayGroup_NumberOfColumns: v = data->columns; break;
    case MUIA_LayGroup_NumberOfRows: v = data->rows; break;
    case MUIA_LayGroup_HorizSpacing: v = data->hspace; break;
    case MUIA_LayGroup_VertSpacing: v = data->vspace; break;
    case MUIA_LayGroup_LeftOffset: v = data->left; break;
    case MUIA_LayGroup_TopOffset: v = data->top; break;
    default: return DoSuperMethodA(cl, obj, (Msg)msg);
    }
    *msg->opg_Storage = v;
    return TRUE;
}

/* the numbers are told after the layout that found them */
IPTR LayGroup__MUIM_Layout(Class *cl, Object *obj, Msg msg)
{
    struct LayGroup_DATA *data = INST_DATA(cl, obj);
    ULONG columns = data->columns, rows = data->rows, number = count_children(obj);
    IPTR rc = DoSuperMethodA(cl, obj, msg);
    struct TagItem tags[5], *t = tags;

    t->ti_Tag = MUIA_Group_Forward;
    t++->ti_Data = FALSE;
    if (number != data->number) { t->ti_Tag = MUIA_LayGroup_ChildNumber; t++->ti_Data = data->number = number; }
    if (rows != data->rows) { t->ti_Tag = MUIA_LayGroup_NumberOfRows; t++->ti_Data = data->rows; }
    if (columns != data->columns) { t->ti_Tag = MUIA_LayGroup_NumberOfColumns; t++->ti_Data = data->columns; }
    t->ti_Tag = TAG_DONE;
    if (t > tags + 1) DoSuperMethod(cl, obj, OM_SET, (IPTR)tags, (IPTR)NULL);
    return rc;
}

IPTR LayGroup__MUIM_Show(Class *cl, Object *obj, Msg msg)
{
    struct LayGroup_DATA *data = INST_DATA(cl, obj);
    IPTR rc = DoSuperMethodA(cl, obj, msg);

    if (rc && msg && data->select) listen(obj, data, IDCMP_MOUSEBUTTONS);
    return rc;
}

IPTR LayGroup__MUIM_Hide(Class *cl, Object *obj, Msg msg)
{
    struct LayGroup_DATA *data = INST_DATA(cl, obj);

    if (msg)
    {
        end_frame(obj, data);
        listen(obj, data, 0);
    }
    return DoSuperMethodA(cl, obj, msg);
}

IPTR LayGroup__MUIM_LayGroup_AskLayout(Class *cl, Object *obj, struct MUIP_LayGroup_AskLayout *msg)
{
    msg->lgl->lgl_Width = _defwidth(msg->lgl->lgl_Object);
    msg->lgl->lgl_Height = _defheight(msg->lgl->lgl_Object);
    return 0;
}
