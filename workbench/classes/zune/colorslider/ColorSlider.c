/*
    ColorSlider.mcc for OpenMUI: a slider for a screen's depth that shows the
    number of colours.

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

#include <stdio.h>

#include "ColorSlider_mcc.h"

struct ColorSlider_DATA
{
    char text[12];
};

IPTR ColorSlider__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    return (IPTR)DoSuperNewTags(cl, obj, NULL,
        MUIA_Numeric_Min, 1, MUIA_Numeric_Max, 24,
        TAG_MORE, (IPTR)msg->ops_AttrList);
}

IPTR ColorSlider__MUIM_Numeric_Stringify(Class *cl, Object *obj, struct MUIP_Numeric_Stringify *msg)
{
    struct ColorSlider_DATA *data = INST_DATA(cl, obj);
    LONG depth = msg->value;

    if (depth < 0) depth = 0;
    if (depth > 32) depth = 32;
    if (depth >= 20) sprintf(data->text, "%ldM", 1L << (depth - 20));
    else if (depth >= 15) sprintf(data->text, "%ldK", 1L << (depth - 10));
    else sprintf(data->text, "%ld", 1L << depth);
    return (IPTR)data->text;
}
