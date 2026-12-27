/*
    Frimagedisplay.mui for OpenMUI: shows a background inside a frame (both as
    the settings write them). Popfrimage.mui's button has one.

    Only a program that asks for it opens this file.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include <string.h>

#include "Frimagedisplay_mui.h"

struct Frimagedisplay_DATA
{
    char *frame, *image;    /* our copies (Area only borrows them) or NULL */
};

/* the specs among the tags copied and handed to Area; the old copies are
 * freed after Area has the new ones */
static void take_specs(Object *obj, struct Frimagedisplay_DATA *data, struct TagItem *tags)
{
    struct TagItem *tag;
    BOOL changed = FALSE;

    while ((tag = NextTagItem(&tags)))
    {
        const char *spec = (const char *)tag->ti_Data;
        char **field, *old, *copy = NULL;

        if (tag->ti_Tag == MUIA_Framedisplay_Spec) field = &data->frame;
        else if (tag->ti_Tag == MUIA_Imagedisplay_Spec) field = &data->image;
        else continue;
        if (!spec) spec = field == &data->frame ? "000000" : "";
        if (*field && !strcmp(*field, spec)) continue;
        if (!(copy = AllocVec(strlen(spec) + 1, MEMF_ANY))) continue;
        strcpy(copy, spec);
        old = *field;
        *field = copy;
        if (field == &data->frame) SetAttrs(obj, MUIA_Frame, (IPTR)copy, TAG_DONE);
        else SetAttrs(obj, MUIA_Background, *copy ? (IPTR)copy : (IPTR)MUII_GroupBack, TAG_DONE);
        FreeVec(old);
        changed = TRUE;
    }
    if (changed) MUI_Redraw(obj, MADF_DRAWOBJECT);
}

IPTR Frimagedisplay__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    if ((obj = (Object *)DoSuperMethodA(cl, obj, (Msg)msg)))
        take_specs(obj, INST_DATA(cl, obj), msg->ops_AttrList);
    return (IPTR)obj;
}

IPTR Frimagedisplay__OM_DISPOSE(Class *cl, Object *obj, Msg msg)
{
    struct Frimagedisplay_DATA *data = INST_DATA(cl, obj);
    char *frame = data->frame, *image = data->image;
    IPTR rc = DoSuperMethodA(cl, obj, msg);

    FreeVec(frame);
    FreeVec(image);
    return rc;
}

IPTR Frimagedisplay__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    take_specs(obj, INST_DATA(cl, obj), msg->ops_AttrList);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Frimagedisplay__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct Frimagedisplay_DATA *data = INST_DATA(cl, obj);

    if (msg->opg_AttrID == MUIA_Framedisplay_Spec) *msg->opg_Storage = (IPTR)data->frame;
    else if (msg->opg_AttrID == MUIA_Imagedisplay_Spec) *msg->opg_Storage = (IPTR)data->image;
    else return DoSuperMethodA(cl, obj, (Msg)msg);
    return TRUE;
}

IPTR Frimagedisplay__MUIM_AskMinMax(Class *cl, Object *obj, struct MUIP_AskMinMax *msg)
{
    struct MUI_MinMax *mm;

    DoSuperMethodA(cl, obj, (Msg)msg);
    mm = msg->MinMaxInfo;
    mm->MinWidth += 8;
    mm->MinHeight += 4;
    mm->DefWidth += 16;
    mm->DefHeight += 10;
    mm->MaxWidth = mm->MaxHeight = MUI_MAXMAX;
    return 0;
}
