/*
    BetterBalance.mcc for OpenMUI: a Balance that remembers its position
    (ATC's Trader).

    Written from the class's public documentation. Only a program that asks for
    it opens this file. A drag without Shift moves space between all the
    members of the group, so the weights of all of them are what is saved.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>

#include "BetterBalance_mcc.h"

struct BetterBalance_DATA
{
    ULONG unused;
};

/* the group's members: their number, and their weights to or from "weights" */
static ULONG members(Object *obj, UWORD *weights, BOOL set)
{
    struct List *list = NULL;
    Object *parent = NULL, *state, *child;
    ULONG horiz = FALSE, attr, count = 0;

    get(obj, MUIA_Parent, &parent);
    if (!parent || !get(parent, MUIA_Group_ChildList, &list) || !list) return 0;
    get(parent, MUIA_Group_Horiz, &horiz);
    attr = horiz ? MUIA_HorizWeight : MUIA_VertWeight;
    state = (Object *)list->lh_Head;
    while ((child = NextObject(&state)))
    {
        ULONG weight = 100;
        if (weights && set)
            SetAttrs(child, attr, weights[count], TAG_DONE);
        else if (weights)
        {
            get(child, attr, &weight);
            weights[count] = weight;
        }
        count++;
    }
    return count;
}

/* saved: the number of members, then their weights */
IPTR BetterBalance__MUIM_Export(Class *cl, Object *obj, struct MUIP_Export *msg)
{
    ULONG id = muiNotifyData(obj)->mnd_ObjectID, count = id ? members(obj, NULL, FALSE) : 0;
    ULONG size = (count + 1) * sizeof(UWORD);
    UWORD *record;

    if (count && (record = AllocVec(size, MEMF_ANY)))
    {
        record[0] = count;
        members(obj, record + 1, FALSE);
        DoMethod(msg->dataspace, MUIM_Dataspace_Add, (IPTR)record, size, id);
        FreeVec(record);
    }
    return 0;
}

IPTR BetterBalance__MUIM_Import(Class *cl, Object *obj, struct MUIP_Import *msg)
{
    ULONG id = muiNotifyData(obj)->mnd_ObjectID, count = id ? members(obj, NULL, FALSE) : 0, i, sum = 0;
    Object *parent = NULL;
    UWORD *record;

    /* another number of members: saved by another version of the window */
    if (!count || !(record = (UWORD *)DoMethod(msg->dataspace, MUIM_Dataspace_Find, id))
        || record[0] != count)
        return 0;
    for (i = 1; i <= count; i++) sum += record[i];
    get(obj, MUIA_Parent, &parent);
    if (sum && DoMethod(parent, MUIM_Group_InitChange))
    {
        members(obj, record + 1, TRUE);
        DoMethod(parent, MUIM_Group_ExitChange);
    }
    return 0;
}
