/*
    NumericString.mcc for OpenMUI: a string for a number, with two arrows.

    Written from the class's public documentation. Only a program that asks for
    it opens this file.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include <stdio.h>

#include "NumericString_mcc.h"

/* private: the string's contents changed; Return was pressed (param) */
#define MUIM_NumericString_Typed 0xAA123231UL
struct MUIP_NumericString_Typed { ULONG MethodID; ULONG entered; };

struct NumericString_DATA
{
    Object *string;
    LONG min, max, value;
    BOOL typing;            /* the string has it already */
    BOOL writing;           /* our own change of the string */
};

static LONG clip(struct NumericString_DATA *data, LONG v)
{
    if (v > data->max) v = data->max;
    if (v < data->min) v = data->min;
    return v;
}

static void show_value(struct NumericString_DATA *data)
{
    char text[12];
    sprintf(text, "%ld", data->value);
    data->writing = TRUE;
    SetAttrs(data->string, MUIA_String_Contents, (IPTR)text, TAG_DONE);
    data->writing = FALSE;
}

static IPTR accept(struct NumericString_DATA *data)
{
    return data->min < 0 ? (IPTR)"-0123456789" : (IPTR)"0123456789";
}

/* the number typed; too large ones stop at the limits of a LONG */
static LONG typed_value(CONST_STRPTR s)
{
    BOOL minus = *s == '-';
    ULONG v = 0;
    if (minus) s++;
    for (; *s >= '0' && *s <= '9'; s++)
        v = v > 214748363UL ? 2147483647UL : v * 10 + (*s - '0');
    return minus ? -(LONG)v : (LONG)v;
}

/* the group's own tags stay with it: those of the string */
static struct TagItem *string_tags(struct TagItem *tags)
{
    static const ULONG own[] = {MUIA_CycleChain, MUIA_ControlChar, MUIA_ObjectID, TAG_DONE};
    struct TagItem *copy = CloneTagItems(tags), *state = copy, *tag;
    while ((tag = NextTagItem(&state)))
        switch (tag->ti_Tag)
        {
        case MUIA_String_Accept: case MUIA_String_Reject: case MUIA_String_Format:
        case MUIA_String_MaxLen: case MUIA_String_AdvanceOnCR: case MUIA_String_AttachedList:
        case MUIA_String_EditHook: case MUIA_String_LonelyEditHook: case MUIA_String_Secret:
            break;
        default:
            if (!TagInArray(tag->ti_Tag, (Tag *)own)) tag->ti_Tag = TAG_IGNORE;
        }
    return copy;
}

IPTR NumericString__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct TagItem *tags = msg->ops_AttrList, *part;
    struct NumericString_DATA *data;
    Object *arrow[2];
    WORD i;

    obj = (Object *)DoSuperNewTags(cl, obj, NULL, MUIA_Group_Horiz, TRUE,
        MUIA_Group_Spacing, 1, TAG_MORE, (IPTR)tags);
    if (!obj) return 0;
    data = INST_DATA(cl, obj);
    data->min = GetTagData(MUIA_Numeric_Min, 0, tags);
    data->max = GetTagData(MUIA_Numeric_Max, 100, tags);
    data->value = clip(data, GetTagData(MUIA_Numeric_Value,
        GetTagData(MUIA_Numeric_Default, 0, tags), tags));
    part = string_tags(tags);
    data->string = part ? MUI_NewObject(MUIC_String, MUIA_Frame, MUIV_Frame_String,
        MUIA_CycleChain, TRUE, MUIA_String_Accept, accept(data),
        MUIA_String_Format, MUIV_String_Format_Right, MUIA_String_MaxLen, 12,
        TAG_MORE, (IPTR)part) : NULL;
    FreeTagItems(part);
    for (i = 0; i < 2; i++)
    {
        arrow[i] = MUI_NewObject(MUIC_Image, MUIA_Frame, MUIV_Frame_ImageButton,
            MUIA_Background, MUII_ButtonBack, MUIA_InputMode, MUIV_InputMode_RelVerify,
            MUIA_Image_Spec, i ? MUII_ArrowRight : MUII_ArrowLeft,
            MUIA_Image_FreeVert, TRUE, TAG_DONE);
        if (arrow[i])
            DoMethod(arrow[i], MUIM_Notify, MUIA_Timer, MUIV_EveryTime,
                (IPTR)obj, 2, i ? MUIM_Numeric_Increase : MUIM_Numeric_Decrease, 1);
    }
    if (data->string) DoMethod(obj, OM_ADDMEMBER, (IPTR)data->string);
    for (i = 0; i < 2; i++)
        if (arrow[i]) DoMethod(obj, OM_ADDMEMBER, (IPTR)arrow[i]);
    if (!data->string || !arrow[0] || !arrow[1])
    {
        CoerceMethod(cl, obj, OM_DISPOSE);
        return 0;
    }
    show_value(data);
    DoMethod(data->string, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
        (IPTR)obj, 2, MUIM_NumericString_Typed, FALSE);
    DoMethod(data->string, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime,
        (IPTR)obj, 2, MUIM_NumericString_Typed, TRUE);
    return (IPTR)obj;
}

IPTR NumericString__MUIM_NumericString_Typed(Class *cl, Object *obj, struct MUIP_NumericString_Typed *msg)
{
    struct NumericString_DATA *data = INST_DATA(cl, obj);
    IPTR text = 0;

    if (data->writing) return 0;
    if (msg->entered)
        show_value(data);       /* what was typed may be outside the limits */
    else if (get(data->string, MUIA_String_Contents, &text) && text)
    {
        data->typing = TRUE;
        SetAttrs(obj, MUIA_Numeric_Value, typed_value((CONST_STRPTR)text), TAG_DONE);
        data->typing = FALSE;
    }
    return 0;
}

IPTR NumericString__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct NumericString_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tags = msg->ops_AttrList, *tag, *value = NULL;
    LONG min = data->min, old = data->value, wanted = old;
    BOOL limits = FALSE, tell = FALSE;
    IPTR rc;

    while ((tag = NextTagItem(&tags)))
        switch (tag->ti_Tag)
        {
        case MUIA_Numeric_Min: data->min = tag->ti_Data; limits = TRUE; break;
        case MUIA_Numeric_Max: data->max = tag->ti_Data; limits = TRUE; break;
        case MUIA_Numeric_Value: value = tag; wanted = tag->ti_Data; break;
        }
    data->value = clip(data, wanted);
    if (limits && (min < 0) != (data->min < 0))
        SetAttrs(data->string, MUIA_String_Accept, accept(data), TAG_DONE);
    if (data->value != old || (value && !data->typing && data->value != wanted))
        if (!data->typing) show_value(data);

    /* the notification: the number it got, none for the same one */
    if (value)
    {
        IPTR given = value->ti_Data;
        if (data->value == old) value->ti_Tag = TAG_IGNORE;
        else value->ti_Data = data->value;
        rc = DoSuperMethodA(cl, obj, (Msg)msg);
        value->ti_Tag = MUIA_Numeric_Value;
        value->ti_Data = given;
        return rc;
    }
    tell = data->value != old;
    rc = DoSuperMethodA(cl, obj, (Msg)msg);
    if (tell)       /* the new limits moved it */
        SetSuperAttrs(cl, obj, MUIA_Numeric_Value, data->value, TAG_DONE);
    return rc;
}

IPTR NumericString__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct NumericString_DATA *data = INST_DATA(cl, obj);
    LONG v;
    switch (msg->opg_AttrID)
    {
    case MUIA_Numeric_Value: v = data->value; break;
    case MUIA_Numeric_Min: v = data->min; break;
    case MUIA_Numeric_Max: v = data->max; break;
    default: return DoSuperMethodA(cl, obj, (Msg)msg);
    }
    *msg->opg_Storage = v;
    return TRUE;
}

/* a step that stops at the limits, also at those of a LONG */
static void step(Object *obj, struct NumericString_DATA *data, LONG by)
{
    LONG v = data->value;
    if (by > 0 ? v > data->max - by : v < data->min - by) v = by > 0 ? data->max : data->min;
    else v += by;
    SetAttrs(obj, MUIA_Numeric_Value, v, TAG_DONE);
}

IPTR NumericString__MUIM_Numeric_Decrease(Class *cl, Object *obj, struct MUIP_Numeric_Decrease *msg)
{
    step(obj, INST_DATA(cl, obj), -msg->amount);
    return 0;
}

IPTR NumericString__MUIM_Numeric_Increase(Class *cl, Object *obj, struct MUIP_Numeric_Increase *msg)
{
    step(obj, INST_DATA(cl, obj), msg->amount);
    return 0;
}
