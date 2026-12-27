/*
    NumericList.mcc for OpenMUI: a list of numbers.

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

#include "NumericList_mcc.h"

/* private: another entry is active */
#define MUIM_NumericList_Active 0xAA123221UL

struct NumericList_DATA
{
    struct Hook display;
    LONG current;
    char text[12];
};

/* an entry is a pointer to its number, as in MUI 5's class */
HOOKPROTO(NumericListConstruct, APTR, APTR pool, LONG number)
{
    LONG *entry = AllocPooled(pool, sizeof(*entry));
    if (entry) *entry = number;
    return entry;
}
MakeStaticHook(NumericListConstructHook, NumericListConstruct);

HOOKPROTO(NumericListDestruct, LONG, APTR pool, LONG *entry)
{
    FreePooled(pool, entry, sizeof(*entry));
    return 0;
}
MakeStaticHook(NumericListDestructHook, NumericListDestruct);

HOOKPROTO(NumericListDisplay, LONG, char **array, LONG *entry)
{
    struct NumericList_DATA *data = hook->h_Data;
    data->text[0] = 0;
    if (entry) sprintf(data->text, "%ld", *entry);
    array[0] = data->text;
    return 0;
}
MakeStaticHook(NumericListDisplayHook, NumericListDisplay);

HOOKPROTO(NumericListCompare, LONG, LONG *b, LONG *a)
{
    return *a < *b ? -1 : *a > *b;
}
MakeStaticHook(NumericListCompareHook, NumericListCompare);

/* the first entry with the number becomes the active one */
static void activate(Object *obj, LONG number)
{
    LONG i, *entry;
    for (i = 0; ; i++)
    {
        entry = NULL;
        DoMethod(obj, MUIM_List_GetEntry, i, (IPTR)&entry);
        if (!entry) return;
        if (*entry == number) break;
    }
    SetAttrs(obj, MUIA_List_Active, i, TAG_DONE);
}

IPTR NumericList__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct TagItem *tag;
    struct NumericList_DATA *data;

    obj = (Object *)DoSuperNewTags(cl, obj, NULL,
        MUIA_List_Format, (IPTR)"MIW=-1 MAW=-1 P=\33r",
        MUIA_List_ConstructHook, (IPTR)&NumericListConstructHook,
        MUIA_List_DestructHook, (IPTR)&NumericListDestructHook,
        MUIA_List_CompareHook, (IPTR)&NumericListCompareHook,
        TAG_MORE, (IPTR)msg->ops_AttrList);
    if (!obj) return 0;
    data = INST_DATA(cl, obj);
    InitHook(&data->display, NumericListDisplayHook, data);
    if (!FindTagItem(MUIA_List_DisplayHook, msg->ops_AttrList))
        SetSuperAttrs(cl, obj, MUIA_List_DisplayHook, (IPTR)&data->display, TAG_DONE);
    DoMethod(obj, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime,
        (IPTR)obj, 1, MUIM_NumericList_Active);
    if ((tag = FindTagItem(MUIA_NumericList_Current, msg->ops_AttrList)))
        SetAttrs(obj, MUIA_NumericList_Current, tag->ti_Data, TAG_DONE);
    return (IPTR)obj;
}

IPTR NumericList__MUIM_NumericList_Active(Class *cl, Object *obj, Msg msg)
{
    struct NumericList_DATA *data = INST_DATA(cl, obj);
    LONG *entry = NULL;
    DoMethod(obj, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (IPTR)&entry);
    if (entry && *entry != data->current)
    {
        data->current = *entry;     /* first: the set below then only tells */
        SetSuperAttrs(cl, obj, MUIA_NumericList_Current, data->current, TAG_DONE);
    }
    return 0;
}

IPTR NumericList__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct NumericList_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tag = FindTagItem(MUIA_NumericList_Current, msg->ops_AttrList);

    if (tag)
    {
        data->current = tag->ti_Data;
        activate(obj, data->current);
    }
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR NumericList__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct NumericList_DATA *data = INST_DATA(cl, obj);
    if (msg->opg_AttrID != MUIA_NumericList_Current)
        return DoSuperMethodA(cl, obj, (Msg)msg);
    *msg->opg_Storage = data->current;
    return TRUE;
}
