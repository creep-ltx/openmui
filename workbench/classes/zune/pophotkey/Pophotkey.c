/*
    Pophotkey.mcc for OpenMUI: a string for a hotkey (Voyager, Assampler,
    ScreenTab), as a small layer over the library's Keyadjust.mui.

    Written from what those programs ask of the class: they set and read
    MUIA_String_Contents, nothing else. Only a program that asks for it opens
    this file.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include "Pophotkey_mcc.h"

#ifndef MUIA_Keyadjust_Key
#define MUIA_Keyadjust_Key               0x8042e161
#endif
#ifndef MUIA_Keyadjust_AllowMultipleKeys
#define MUIA_Keyadjust_AllowMultipleKeys 0x8042890b
#endif

struct Pophotkey_DATA
{
    BOOL telling;       /* a set of the hotkey by the program */
};

IPTR Pophotkey__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct TagItem *tags = msg->ops_AttrList;

    obj = (Object *)DoSuperNewTags(cl, obj, NULL,
        MUIA_Keyadjust_AllowMultipleKeys, FALSE,
        MUIA_Keyadjust_Key, GetTagData(MUIA_String_Contents, (IPTR)"", tags),
        TAG_MORE, (IPTR)tags);
    if (obj)
        DoMethod(obj, MUIM_Notify, MUIA_Keyadjust_Key, MUIV_EveryTime,
            (IPTR)obj, 3, MUIM_Set, MUIA_String_Contents, MUIV_TriggerValue);
    return (IPTR)obj;
}

IPTR Pophotkey__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct Pophotkey_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tag = FindTagItem(MUIA_String_Contents, msg->ops_AttrList);

    if (tag && data->telling)
        return 0;       /* our own set below come back: told once, by it */
    if (tag)
    {
        data->telling = TRUE;
        SetSuperAttrs(cl, obj, MUIA_Keyadjust_Key, tag->ti_Data, TAG_DONE);
        data->telling = FALSE;
    }
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Pophotkey__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    if (msg->opg_AttrID == MUIA_String_Contents)
        return get(obj, MUIA_Keyadjust_Key, msg->opg_Storage);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}
