/*
    Urltext.mcc for OpenMUI: the older name for a clickable link (YAM, iGame,
    CManager), as a small layer over Hyperlink.mcc.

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

#include "../hyperlink/Hyperlink_mcc.h"
#include "Urltext_mcc.h"

#ifndef MUIA_ContextMenu
#define MUIA_ContextMenu 0x8042b704
#endif

struct Urltext_DATA
{
    BOOL owntext;       /* a text of its own, not the URL */
    BOOL doopen;        /* a click opens the URL */
    BOOL visited;       /* clicked once */
    BOOL telling;       /* the hover notification: not a new URL */
};

IPTR Urltext__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct TagItem *tags = msg->ops_AttrList;
    IPTR url = GetTagData(MUIA_Urltext_Url, 0, tags);
    IPTR text = GetTagData(MUIA_Urltext_Text, 0, tags);
    struct TagItem *max = FindTagItem(MUIA_Urltext_SetMax, tags);
    struct Urltext_DATA *data;

    obj = (Object *)DoSuperNewTags(cl, obj, NULL,
        MUIA_Hyperlink_URI, url,
        MUIA_Text_Contents, text ? text : url,
        max ? MUIA_Text_SetMax : TAG_IGNORE, max ? max->ti_Data : 0,
        GetTagData(MUIA_Urltext_NoMenu, FALSE, tags) ? MUIA_ContextMenu : TAG_IGNORE, 0,
        TAG_MORE, (IPTR)tags);
    if (!obj) return 0;
    data = INST_DATA(cl, obj);
    data->owntext = text != 0;
    data->doopen = GetTagData(MUIA_Urltext_DoOpenURL, TRUE, tags) != 0;
    return (IPTR)obj;
}

IPTR Urltext__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct Urltext_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tags = msg->ops_AttrList, *tag;
    IPTR rc;

    if (!data->telling)
        while ((tag = NextTagItem(&tags)))
        {
            switch (tag->ti_Tag)
            {
            case MUIA_Urltext_Url:
                SetSuperAttrs(cl, obj, MUIA_Hyperlink_URI, tag->ti_Data,
                    data->owntext ? TAG_IGNORE : MUIA_Text_Contents, tag->ti_Data,
                    TAG_DONE);
                break;
            case MUIA_Urltext_Text:
            {
                IPTR text = tag->ti_Data;
                data->owntext = text != 0;
                if (!text) get(obj, MUIA_Hyperlink_URI, &text);
                SetSuperAttrs(cl, obj, MUIA_Text_Contents, text, TAG_DONE);
                break;
            }
            case MUIA_Hyperlink_HoverTip:
                /* the pointer came or left: Urltext tells it as a change of
                 * its URL, to the URL or to NULL */
                data->telling = TRUE;
                SetAttrs(obj, MUIA_Urltext_Url, tag->ti_Data, TAG_DONE);
                data->telling = FALSE;
                break;
            }
        }
    rc = DoSuperMethodA(cl, obj, (Msg)msg);
    return rc;
}

IPTR Urltext__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct Urltext_DATA *data = INST_DATA(cl, obj);
    switch (msg->opg_AttrID)
    {
    case MUIA_Urltext_Url:
        return get(obj, MUIA_Hyperlink_URI, msg->opg_Storage);
    case MUIA_Urltext_Text:
        return get(obj, MUIA_Text_Contents, msg->opg_Storage);
    case MUIA_Urltext_Visited:
        *msg->opg_Storage = data->visited;
        return TRUE;
    case MUIA_Urltext_Active:
    {
        struct Library *lib = OpenLibrary("openurl.library", 1);
        *msg->opg_Storage = lib != NULL;
        if (lib) CloseLibrary(lib);
        return TRUE;
    }
    }
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

/* Hyperlink's answer to a click (and its menu): a program's subclass sees it
 * as Urltext's own method */
IPTR Urltext__MUIM_Hyperlink_Follow(Class *cl, Object *obj, Msg msg)
{
    struct Urltext_DATA *data = INST_DATA(cl, obj);
    IPTR rc = FALSE;
    if (data->doopen)
        rc = DoMethod(obj, MUIM_Urltext_OpenURL, 0);
    if (!data->visited)
    {
        data->visited = TRUE;
        SetAttrs(obj, MUIA_Urltext_Visited, TRUE, TAG_DONE);
    }
    return rc;
}

IPTR Urltext__MUIM_Urltext_OpenURL(Class *cl, Object *obj, struct MUIP_Urltext_OpenURL *msg)
{
    ULONG follow = MUIM_Hyperlink_Follow;
    return DoSuperMethodA(cl, obj, (Msg)&follow);
}

IPTR Urltext__MUIM_Urltext_Copy(Class *cl, Object *obj, struct MUIP_Urltext_Copy *msg)
{
    return DoMethod(obj, MUIM_Hyperlink_Copy, msg->unit);
}
