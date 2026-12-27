#ifndef _SCROLLGROUP_PRIVATE_H_
#define _SCROLLGROUP_PRIVATE_H_

#include <exec/types.h>
#include <intuition/classusr.h>
#include <utility/hooks.h>

/*** Instance data **********************************************************/
struct Scrollgroup_DATA
{
    Object *contents;
    Object *vert, *horiz, *button;
    struct Hook hook;
    struct Hook *layout_hook;
    BOOL usewinborder;
    UBYTE autobars;             /* MUIA_Scrollgroup_AutoBars */
    UBYTE nohoriz, novert;      /* MUIA_Scrollgroup_NoHorizBar, _NoVertBar */
};

#endif /* _SCROLLGROUP_PRIVATE_H_ */
