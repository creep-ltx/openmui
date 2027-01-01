/* Screenmodepanel: a screen mode selector to put into a window, as MUI 5's. Its attributes are
 * asl.library's screen mode requester tags; only the Initial ones can be read and set, and depth,
 * overscan and autoscroll only with their Do tag, as in MUI 5 (measured: tests/lean/hunt/smp.c).
 * No buttons: a double-click accepts (MUIM_Panel_Run), the window is the program's. */
#define MUIMASTER_YES_INLINE_STDARG
#include <stdio.h>
#include <string.h>
#include <graphics/displayinfo.h>
#include <graphics/modeid.h>
#include <intuition/screens.h>
#include <libraries/asl.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "selectorpanel.h"
extern struct Library *MUIMasterBase;

enum { SM_PICK, SM_ACCEPT, SM_SIZE, SM_DEFAULT, SM_DEPTH, SM_OVERSCAN };

struct Mode
{
    char name[DISPLAYNAMELEN + 2];  /* first: the list sorts by it */
    char colors[16], frequency[16];
    ULONG id;
    struct DimensionInfo dim;
};
struct ScreenmodepanelData
{
    Object *list, *width, *height, *depth, *colors, *overscan, *autoscroll;
    struct Hook display;
    ULONG id, w, h;
    ULONG minw, maxw, minh, maxh, mind, maxd;
    WORD dep, os;
    BOOL own_size;      /* the program or the user chose the size */
};

AROS_UFH3S(IPTR, mode_display,
    AROS_UFHA(struct Hook *, hook, A0),
    AROS_UFHA(CONST_STRPTR *, columns, A2),
    AROS_UFHA(struct Mode *, mode, A1))
{
    AROS_USERFUNC_INIT
    columns[0] = mode ? mode->name : "Mode";
    columns[1] = mode ? mode->colors : "Colors";
    columns[2] = mode ? mode->frequency : "Frequency";
    return 0;
    AROS_USERFUNC_EXIT
}
static BOOL add(Object *parent, Object *child)
{
    if (!child) return FALSE;
    DoMethod(parent, OM_ADDMEMBER, child);
    return TRUE;
}
static void action(Object *source, ULONG attr, IPTR value, Object *panel, LONG act)
{
    DoMethod(source, MUIM_Notify, attr, value, panel, 2, MUIM_Zune_PanelAction, act);
}
static Object *label(CONST_STRPTR text)
{
    return MUI_NewObject(MUIC_Text, MUIA_Text_Contents, text,
        MUIA_Text_PreParse, "\33r", MUIA_Weight, 0, TAG_DONE);
}
static Object *pixels(Object *panel)
{
    Object *o = MUI_NewObject(MUIC_String, MUIA_Frame, MUIV_Frame_String,
        MUIA_CycleChain, TRUE, MUIA_String_MaxLen, 6, MUIA_FixWidthTxt, "000000",
        MUIA_String_Format, MUIV_String_Format_Right,
        MUIA_String_Accept, "0123456789", TAG_DONE);
    if (o) action(o, MUIA_String_Acknowledge, MUIV_EveryTime, panel, SM_SIZE);
    return o;
}
static ULONG clamp(ULONG v, ULONG lo, ULONG hi)
{
    return v > hi ? hi : v < lo ? lo : v;
}
static struct Mode *mode_at(struct ScreenmodepanelData *d, LONG pos)
{
    struct Mode *m = NULL;
    DoMethod(d->list, MUIM_List_GetEntry, pos, &m);
    return m;
}

static void show_values(struct ScreenmodepanelData *d)
{
    if (d->width) nnset(d->width, MUIA_String_Integer, d->w);
    if (d->height) nnset(d->height, MUIA_String_Integer, d->h);
    if (d->depth)
    {
        char text[24];
        nnset(d->depth, MUIA_Numeric_Value, d->dep);
        snprintf(text, sizeof(text), d->dep > 16 ? "%ld million colors" : "%ld colors",
            d->dep > 16 ? 16L : 1L << d->dep);
        set(d->colors, MUIA_Text_Contents, text);
    }
}
/* the values within what the mode and the program allow */
static void fit_values(struct ScreenmodepanelData *d, struct Mode *m)
{
    if (!d->own_size)
    {
        struct Rectangle *r = d->os == OSCAN_STANDARD ? &m->dim.StdOScan :
            d->os == OSCAN_MAX ? &m->dim.MaxOScan :
            d->os == OSCAN_VIDEO ? &m->dim.VideoOScan : &m->dim.TxtOScan;
        d->w = r->MaxX - r->MinX + 1;
        d->h = r->MaxY - r->MinY + 1;
    }
    d->w = clamp(d->w, MAX(d->minw, m->dim.MinRasterWidth), MIN(d->maxw, m->dim.MaxRasterWidth));
    d->h = clamp(d->h, MAX(d->minh, m->dim.MinRasterHeight), MIN(d->maxh, m->dim.MaxRasterHeight));
    LONG most = MIN(d->maxd, m->dim.MaxDepth);
    d->dep = clamp(d->dep, d->mind, most);
    if (d->depth) nnset(d->depth, MUIA_Numeric_Max, most);
    show_values(d);
}
/* An id without a monitor (HIRES_KEY) is the default monitor's mode. */
static LONG find_mode(struct ScreenmodepanelData *d, ULONG id)
{
    struct Mode *m;
    ULONG monitor = id & MONITOR_ID_MASK;
    for (LONG i = 0; (m = mode_at(d, i)); i++)
        if (m->id == id || (!monitor && id && (m->id & ~MONITOR_ID_MASK) == id)) return i;
    return -1;
}

/* One mode into the list, unless the program's limits exclude it. */
static void add_mode(struct ScreenmodepanelData *d, ULONG id, struct DimensionInfo *dim,
    CONST_STRPTR name)
{
    struct DisplayInfo info;
    struct MonitorInfo mon;
    struct Mode *m;

    if (dim->MaxDepth < d->mind || dim->MaxRasterWidth < d->minw ||
        dim->MinRasterWidth > d->maxw || dim->MaxRasterHeight < d->minh ||
        dim->MinRasterHeight > d->maxh) return;
    if (!(m = AllocVec(sizeof(*m), MEMF_ANY | MEMF_CLEAR))) return;
    m->id = id;
    m->dim = *dim;
    strncpy(m->name, name, sizeof(m->name) - 1);
    if (GetDisplayInfoData(NULL, (APTR)&info, sizeof(info), DTAG_DISP, id) > 0)
        snprintf(m->colors, sizeof(m->colors), "%ldx%ldx%ld",
            (LONG)info.RedBits, (LONG)info.GreenBits, (LONG)info.BlueBits);
    if (GetDisplayInfoData(NULL, (APTR)&mon, sizeof(mon), DTAG_MNTR, id) > 0)
    {
        /* a colour clock is 280 ns */
        ULONG frame = 280UL * mon.TotalColorClocks * mon.TotalRows / 100;
        if (frame)
        {
            ULONG hz = 1000000000UL / frame;
            snprintf(m->frequency, sizeof(m->frequency), "%ld.%02ld Hz", hz / 100, hz % 100);
        }
    }
    LONG before = XGET(d->list, MUIA_List_Entries);
    DoMethod(d->list, MUIM_List_InsertSingle, m, MUIV_List_Insert_Sorted);
    if (XGET(d->list, MUIA_List_Entries) == before) FreeVec(m);
}
static void fill_list(struct ScreenmodepanelData *d, struct TagItem *tags)
{
    const ULONG special = DIPF_IS_WB;
    ULONG flags = GetTagData(ASLSM_PropertyFlags, special, tags);
    ULONG mask = GetTagData(ASLSM_PropertyMask, special, tags);
    struct Hook *filter = (APTR)GetTagData(ASLSM_FilterFunc, 0, tags);
    struct List *custom = (APTR)GetTagData(ASLSM_CustomSMList, 0, tags);
    struct ScreenModeRequester request;
    struct DimensionInfo dim;
    struct DisplayInfo info;
    struct NameInfo name;
    ULONG id = INVALID_ID;

    memset(&request, 0, sizeof(request));
    request.sm_UserData = (APTR)GetTagData(ASLSM_UserData, 0, tags);
    request.sm_DisplayID = d->id;
    request.sm_DisplayWidth = d->w;
    request.sm_DisplayHeight = d->h;
    request.sm_DisplayDepth = d->dep;
    if (custom)
    {
        struct DisplayMode *dm;
        for (dm = (APTR)custom->lh_Head; dm->dm_Node.ln_Succ; dm = (APTR)dm->dm_Node.ln_Succ)
            if (!((dm->dm_PropertyFlags ^ flags) & mask))
                add_mode(d, dm->dm_DimensionInfo.Header.DisplayID, &dm->dm_DimensionInfo,
                    dm->dm_Node.ln_Name ? dm->dm_Node.ln_Name : "");
        return;
    }
    while ((id = NextDisplayInfo(id)) != INVALID_ID)
    {
        /* the default monitor's ids repeat another monitor's modes */
        if (!(id & MONITOR_ID_MASK) || ModeNotAvailable(id)) continue;
        if (GetDisplayInfoData(NULL, (APTR)&info, sizeof(info), DTAG_DISP, id) <= 0 ||
            ((info.PropertyFlags ^ flags) & mask)) continue;
        if (GetDisplayInfoData(NULL, (APTR)&dim, sizeof(dim), DTAG_DIMS, id) <= 0 ||
            GetDisplayInfoData(NULL, (APTR)&name, sizeof(name), DTAG_NAME, id) <= 0) continue;
        if (filter && !CallHookPkt(filter, &request, (APTR)id)) continue;
        add_mode(d, id, &dim, (CONST_STRPTR)name.Name);
    }
}

static BOOL build(struct ScreenmodepanelData *d, Object *obj, struct TagItem *tags)
{
    static CONST_STRPTR const overscans[] = { "Text", "Standard", "Maximum", "Video", NULL };
    BOOL dow = GetTagData(ASLSM_DoWidth, FALSE, tags), doh = GetTagData(ASLSM_DoHeight, FALSE, tags);
    Object *view, *rows, *row, *o;

    d->display.h_Entry = (HOOKFUNC)mode_display;
    d->list = MUI_NewObject(MUIC_List, MUIA_Frame, MUIV_Frame_InputList,
        MUIA_List_Format, "BAR,BAR,", MUIA_List_Title, TRUE,
        MUIA_List_DisplayHook, &d->display, TAG_DONE);
    if (!d->list) return FALSE;
    view = MUI_NewObject(MUIC_Listview, MUIA_Listview_List, d->list,
        MUIA_CycleChain, TRUE, TAG_DONE);
    if (!view) { d->list = NULL; return FALSE; }    /* the list went with it */
    add(obj, view);
    if (!add(obj, rows = MUI_NewObject(MUIC_Group, MUIA_Group_Columns, 2, TAG_DONE)))
        return FALSE;
    if (dow || doh)
    {
        if (!add(rows, label(dow && doh ? "Size:" : dow ? "Width:" : "Height:")) ||
            !add(rows, row = MUI_NewObject(MUIC_Group, MUIA_Group_Horiz, TRUE, TAG_DONE)))
            return FALSE;
        if (dow && !add(row, d->width = pixels(obj))) return FALSE;
        if (dow && doh && !add(row, label("x"))) return FALSE;
        if (doh && !add(row, d->height = pixels(obj))) return FALSE;
        o = MUI_MakeObject(MUIO_Button, "Default");
        if (!add(row, o)) return FALSE;
        set(o, MUIA_CycleChain, TRUE);
        action(o, MUIA_Pressed, FALSE, obj, SM_DEFAULT);
    }
    if (GetTagData(ASLSM_DoDepth, FALSE, tags))
    {
        if (!add(rows, label("Depth:")) ||
            !add(rows, row = MUI_NewObject(MUIC_Group, MUIA_Group_Horiz, TRUE, TAG_DONE)) ||
            !add(row, d->depth = MUI_NewObject(MUIC_Slider, MUIA_CycleChain, TRUE,
                MUIA_Numeric_Min, d->mind, MUIA_Numeric_Max, d->maxd,
                MUIA_Numeric_Format, "%ld bit", TAG_DONE)) ||
            !add(row, d->colors = MUI_NewObject(MUIC_Text, MUIA_FixWidthTxt, "16 million colors",
                TAG_DONE))) return FALSE;
        action(d->depth, MUIA_Numeric_Value, MUIV_EveryTime, obj, SM_DEPTH);
    }
    if (GetTagData(ASLSM_DoOverscanType, FALSE, tags))
    {
        if (!add(rows, label("Overscan:")) ||
            !add(rows, d->overscan = MUI_NewObject(MUIC_Cycle, MUIA_CycleChain, TRUE,
                MUIA_Cycle_Entries, overscans, MUIA_Cycle_Active, d->os - OSCAN_TEXT, TAG_DONE)))
            return FALSE;
        action(d->overscan, MUIA_Cycle_Active, MUIV_EveryTime, obj, SM_OVERSCAN);
    }
    if (GetTagData(ASLSM_DoAutoScroll, FALSE, tags))
    {
        if (!add(rows, label("Autoscroll:")) ||
            !add(rows, row = MUI_NewObject(MUIC_Group, MUIA_Group_Horiz, TRUE, TAG_DONE)) ||
            !add(row, d->autoscroll = MUI_MakeObject(MUIO_Checkmark, NULL)) ||
            !add(row, MUI_NewObject(MUIC_Rectangle, TAG_DONE))) return FALSE;
        set(d->autoscroll, MUIA_CycleChain, TRUE);
        set(d->autoscroll, MUIA_Selected, !!GetTagData(ASLSM_InitialAutoScroll, TRUE, tags));
    }
    set(rows, MUIA_ShowMe, dow || doh || d->depth || d->overscan || d->autoscroll);
    action(d->list, MUIA_List_Active, MUIV_EveryTime, obj, SM_PICK);
    action(view, MUIA_Listview_DoubleClick, TRUE, obj, SM_ACCEPT);
    return TRUE;
}

static void set_mode(struct ScreenmodepanelData *d, ULONG id)
{
    LONG pos = find_mode(d, id);
    struct Mode *m = mode_at(d, pos < 0 ? pos = 0 : pos);   /* unknown: the first, as MUI 5 */
    if (!m) return;
    d->id = m->id;
    nnset(d->list, MUIA_List_Active, pos);
    fit_values(d, m);
}

BOOPSI_DISPATCHER(IPTR, Screenmodepanel_Dispatcher, cl, obj, msg)
{
    struct ScreenmodepanelData *d;
    struct Mode *m;

    if (msg->MethodID == OM_NEW)
    {
        struct TagItem *tags = ((struct opSet *)msg)->ops_AttrList;
        LONG pos;
        if (!(obj = (Object *)DoSuperMethodA(cl, obj, msg))) return 0;
        d = INST_DATA(cl, obj);
        d->minw = GetTagData(ASLSM_MinWidth, 16, tags);
        d->maxw = GetTagData(ASLSM_MaxWidth, 16368, tags);
        d->minh = GetTagData(ASLSM_MinHeight, 1, tags);
        d->maxh = GetTagData(ASLSM_MaxHeight, 16384, tags);
        d->mind = GetTagData(ASLSM_MinDepth, 1, tags);
        d->maxd = MAX(d->mind, GetTagData(ASLSM_MaxDepth, 24, tags));
        d->own_size = FindTagItem(ASLSM_InitialDisplayWidth, tags) ||
            FindTagItem(ASLSM_InitialDisplayHeight, tags);
        d->id = GetTagData(ASLSM_InitialDisplayID, 0, tags);
        d->w = clamp(GetTagData(ASLSM_InitialDisplayWidth, 16, tags), 16, 16368);
        d->h = clamp(GetTagData(ASLSM_InitialDisplayHeight, 1, tags), 1, 16384);
        d->dep = clamp(GetTagData(ASLSM_InitialDisplayDepth, 2, tags), d->mind, d->maxd);
        d->os = clamp(GetTagData(ASLSM_InitialOverscanType, OSCAN_TEXT, tags), OSCAN_TEXT, OSCAN_VIDEO);
        if (!build(d, obj, tags)) { CoerceMethod(cl, obj, OM_DISPOSE); return 0; }
        fill_list(d, tags);
        show_values(d);
        /* The mode the program named is marked; it reads as the program gave it. */
        if (FindTagItem(ASLSM_InitialDisplayID, tags) && (pos = find_mode(d, d->id)) >= 0)
        {
            nnset(d->list, MUIA_List_Active, pos);
            fit_values(d, mode_at(d, pos));
        }
        return (IPTR)obj;
    }
    d = INST_DATA(cl, obj);
    switch (msg->MethodID)
    {
    case OM_DISPOSE:
        if (d->list)
            for (LONG i = 0; (m = mode_at(d, i)); i++) FreeVec(m);
        break;
    case OM_SET:
    {
        struct TagItem *state = ((struct opSet *)msg)->ops_AttrList, *tag;
        BOOL changed = FALSE;
        if (!d->list) break;
        while ((tag = NextTagItem(&state)))
        {
            switch (tag->ti_Tag)
            {
            case ASLSM_InitialDisplayID: set_mode(d, tag->ti_Data); continue;
            case ASLSM_InitialDisplayWidth: d->w = tag->ti_Data; d->own_size = TRUE; break;
            case ASLSM_InitialDisplayHeight: d->h = tag->ti_Data; d->own_size = TRUE; break;
            case ASLSM_InitialDisplayDepth: d->dep = MIN(tag->ti_Data, 24); break;
            case ASLSM_InitialOverscanType:
                d->os = clamp(tag->ti_Data, OSCAN_TEXT, OSCAN_VIDEO);
                if (d->overscan) nnset(d->overscan, MUIA_Cycle_Active, d->os - OSCAN_TEXT);
                break;
            case ASLSM_InitialAutoScroll:
                if (d->autoscroll) nnset(d->autoscroll, MUIA_Selected, !!tag->ti_Data);
                continue;
            default: continue;
            }
            changed = TRUE;
        }
        if (changed)
        {
            if ((m = mode_at(d, MUIV_List_GetEntry_Active))) fit_values(d, m);
            else
            {
                d->dep = clamp(d->dep, d->mind, d->maxd);
                show_values(d);
            }
        }
        break;
    }
    case OM_GET:
    {
        struct opGet *get = (APTR)msg;
        IPTR value;
        switch (get->opg_AttrID)
        {
        case ASLSM_InitialDisplayID: value = d->id; break;
        case ASLSM_InitialDisplayWidth: value = d->w; break;
        case ASLSM_InitialDisplayHeight: value = d->h; break;
        case ASLSM_InitialDisplayDepth: if (!d->depth) return FALSE; value = d->dep; break;
        case ASLSM_InitialOverscanType: if (!d->overscan) return FALSE; value = d->os; break;
        case ASLSM_InitialAutoScroll:
            if (!d->autoscroll) return FALSE;
            value = XGET(d->autoscroll, MUIA_Selected); break;
        default: return DoSuperMethodA(cl, obj, msg);
        }
        *get->opg_Storage = value;
        return TRUE;
    }
    case MUIM_Zune_PanelAction:
        switch (((IPTR *)msg)[1])
        {
        case SM_PICK:
            if ((m = mode_at(d, MUIV_List_GetEntry_Active)))
            { d->id = m->id; fit_values(d, m); }
            break;
        case SM_ACCEPT:
            return DoMethod(obj, MUIM_Zune_PanelFinish, TRUE);
        case SM_SIZE:
            if (d->width) d->w = XGET(d->width, MUIA_String_Integer);
            if (d->height) d->h = XGET(d->height, MUIA_String_Integer);
            d->own_size = TRUE;
            if ((m = mode_at(d, MUIV_List_GetEntry_Active))) fit_values(d, m);
            break;
        case SM_OVERSCAN:
            d->os = XGET(d->overscan, MUIA_Cycle_Active) + OSCAN_TEXT;
            if ((m = mode_at(d, MUIV_List_GetEntry_Active))) fit_values(d, m);
            break;
        case SM_DEFAULT:
            d->own_size = FALSE;
            if ((m = mode_at(d, MUIV_List_GetEntry_Active))) fit_values(d, m);
            break;
        case SM_DEPTH:
            d->dep = XGET(d->depth, MUIA_Numeric_Value);
            show_values(d);
            break;
        }
        return TRUE;
    }
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END
const struct __MUIBuiltinClass _MUI_Screenmodepanel_desc = {
    MUIC_Screenmodepanel, MUIC_Panel, sizeof(struct ScreenmodepanelData),
    (void *)Screenmodepanel_Dispatcher
};
