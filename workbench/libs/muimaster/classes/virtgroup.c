/*
    Copyright (C) 2002-2026, The AROS Development Team. All rights reserved.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <stddef.h>
#include <exec/memory.h>
#include <intuition/icclass.h>
#include <intuition/gadgetclass.h>
#include <intuition/imageclass.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/graphics.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "support_classes.h"

/****** Virtgroup.mui/MUIC_Virtgroup ************
*
*   NAME
*       MUIC_Virtgroup
*
*   SUPERCLASS
*       Group.mui
*
*   DESCRIPTION
*       Create a Group with virtual-content layout enabled. Construction
*       prepends Group_Virtual TRUE and then processes caller tags. A later
*       Group_Virtual FALSE can override that default. The only other local
*       behavior is the private ScrollParent attribute: its setter stores an
*       object that receives MUIM_Scrollgroup_Inform with the offsets,
*       viewport size and content extents after each layout. Virtgroup has no
*       local disposal or local scrolling implementation.
*       All child ownership, setup/cleanup, clipping, layout hooks, offset
*       storage and mouse-driven edge scrolling belong to Group. Scrollbars are
*       not created automatically. Group saves content minima while exposing a
*       small viewport minimum; width/height getters report computed virtual
*       content extents, not the viewport size.
*
*   METHODS
*       Construction returns the Group constructor result, including NULL on
*       failure. Set consumes ScrollParent before delegating to Group; Layout
*       informs the scroll parent after Group's layout. All other methods
*       delegate unchanged to Group. Change offsets only after layout: Group's
*       setter clamps them against the laid-out viewport and content extents
*       and moves children even when the object is not drawable.
*       In virtual mode Group tracks mouse buttons and ticks for edge
*       autoscroll, unless Virtgroup_Input is FALSE. The mouse wheel scrolls
*       the group under the pointer.
*
*   NOTES
*       Left/Top are implemented by Group's setter and getter but not its
*       initialization-tag parser, despite the header marking them
*       initialize/set/get. Initial offsets remain the zero-initialized values.
*       Width/Height become meaningful after layout. Private MinWidth/MinHeight
*       expose saved content minima; they are internal interfaces, not public
*       scrolling controls.
*
*/
/****** Virtgroup.mui/MUIA_Virtgroup_Left ************
*
*   NAME
*       MUIA_Virtgroup_Left
*
*   FUNCTION
*       Set or query the horizontal offset into virtual content. Zero selects
*       the leading edge.
*
*   INPUTS
*       LONG; implemented set/get, with int setter temporaries and WORD
*       layout-clamping temporaries. Initialization tags are not consumed by
*       Group.
*
*   NOTES
*       On a virtual group the setter clamps the value to zero through content
*       extent minus viewport extent (with zero as the minimum). A changed value
*       is stored and children are moved by the difference without relayout.
*       When drawable, it hides/shows children and requests a scroll redraw.
*       Layout applies the same clamp and uses Group_Forward FALSE for
*       corrections. This does not suppress notifications. The getter returns
*       the stored value. Set it only after layout; avoid setting virtual
*       offsets on nonvirtual groups.
*
*   BUGS
*       Layout copies the stored LONG offset into a WORD before clamping;
*       offsets beyond the WORD range can wrap instead of saturating. Layout
*       can reenter the setter while correcting offsets. Initialization support
*       advertised by the header is absent in this implementation.
*
*/
/****** Virtgroup.mui/MUIA_Virtgroup_Top ************
*
*   NAME
*       MUIA_Virtgroup_Top
*
*   FUNCTION
*       Set or query the vertical offset into virtual content. Zero selects the
*       leading edge.
*
*   INPUTS
*       LONG; implemented set/get, with int setter temporaries and WORD
*       layout-clamping temporaries. Initialization tags are not consumed by
*       Group.
*
*   NOTES
*       On a virtual group the setter clamps the value to zero through content
*       extent minus viewport extent (with zero as the minimum). A changed value
*       is stored and children are moved by the difference without relayout.
*       When drawable, it hides/shows children and requests a scroll redraw.
*       Layout applies the same clamp and uses Group_Forward FALSE for
*       corrections. This does not suppress notifications. The getter returns
*       the stored value. Set it only after layout; avoid setting virtual
*       offsets on nonvirtual groups.
*
*   BUGS
*       Layout copies the stored LONG offset into a WORD before clamping;
*       offsets beyond the WORD range can wrap instead of saturating. Layout
*       can reenter the setter while correcting offsets. Initialization support
*       advertised by the header is absent in this implementation.
*
*/
/****** Virtgroup.mui/MUIA_Virtgroup_Width ************
*
*   NAME
*       MUIA_Virtgroup_Width
*
*   FUNCTION
*       Return the computed virtual content width, excluding this Group's outer
*       Area contribution.
*
*   INPUTS
*       LONG; get only. Supply writable IPTR getter storage.
*
*   NOTES
*       Group stores this extent during layout. Read after valid setup, min/max
*       calculation and layout; the initial zero is not a measured content size.
*       The viewport is the inner visible box, not this value. Built-in virtual
*       layout and custom LayoutHook paths calculate extents differently; a
*       custom hook writes Width/Height back in its layout message. No local
*       setter is implemented.
*
*/
/****** Virtgroup.mui/MUIA_Virtgroup_Height ************
*
*   NAME
*       MUIA_Virtgroup_Height
*
*   FUNCTION
*       Return the computed virtual content height, excluding this Group's outer
*       Area contribution.
*
*   INPUTS
*       LONG; get only. Supply writable IPTR getter storage.
*
*   NOTES
*       Group stores this extent during layout. Read after valid setup, min/max
*       calculation and layout; the initial zero is not a measured content size.
*       The viewport is the inner visible box, not this value. Built-in virtual
*       layout and custom LayoutHook paths calculate extents differently; a
*       custom hook writes Width/Height back in its layout message. No local
*       setter is implemented.
*
*/
/****** Virtgroup.mui/MUIA_Virtgroup_Input ************
*
*   NAME
*       MUIA_Virtgroup_Input
*
*   FUNCTION
*       FALSE: pressing the mouse button in the group and moving outside does
*       not scroll it. The mouse wheel still does.
*
*   INPUTS
*       BOOL, default TRUE; initialize only.
*
*   NOTES
*       Handled by Group.
*
*/

/* Private MUIA_Virtgroup_MinWidth/MinHeight are handled by Group OM_GET.
 * They return saved content minima from AskMinMax, not Boolean flags
 * despite the header annotation. Read only after that calculation;
 * Virtgroup adds no storage or ownership for them.
 */
extern struct Library *MUIMasterBase;

/* Classic MUI's private protocol for custom scroll containers. */
#define MUIA_Virtgroup_ScrollParent 0x80420e88UL
#define MUIM_Scrollgroup_Inform    0x804218a6UL

/* Classes that draw a virtual group by themselves, without Group's
 * MUIM_Draw, move the pixels of a scroll themselves too, when Virtgroup's
 * instance data says that this draw is a scroll (struct VirtgroupScroll):
 * Voyager 3.5's page. The layout is the one in Voyager's published source
 * (github.com/amigazen/Voyager, Source/htmlview.c). */
#define Virtgroup_DATA VirtgroupScroll

static IPTR Virtgroup_Set(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct Virtgroup_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tags = msg->ops_AttrList, *tag;

    while ((tag = NextTagItem(&tags)))
    {
        switch (tag->ti_Tag)
        {
        case MUIA_Virtgroup_ScrollParent:
            data->scroll_parent = (Object *)tag->ti_Data;
            /* Registration belongs to this group, never its children. */
            tag->ti_Tag = TAG_IGNORE;
            break;
        }
    }

    return DoSuperMethodA(cl, obj, (Msg)msg);
}

_Static_assert(offsetof(struct Virtgroup_DATA, oldpos) == 0x18
    && offsetof(struct Virtgroup_DATA, clipdraw38) == 0x2a
    && offsetof(struct Virtgroup_DATA, clipdraw) == 0x2c,
    "the layout programs read");

/* Keep the notification message off the ordinary forwarding path's stack. */
#ifdef ZUNE68_GCC_NATIVE
static IPTR __attribute__((noinline))
#else
static IPTR
#endif
Virtgroup_Layout(struct IClass *cl, Object *obj, Msg msg)
{
    struct Virtgroup_DATA *data = INST_DATA(cl, obj);
    IPTR result = DoSuperMethodA(cl, obj, msg);

    if (data->scroll_parent)
    {
        struct
        {
            ULONG MethodID;
            IPTR left, top, visible_width, visible_height;
            IPTR virtual_width, virtual_height;
        } inform = { MUIM_Scrollgroup_Inform, 0, 0, 0, 0, 0, 0 };

        get(obj, MUIA_Virtgroup_Left, &inform.left);
        get(obj, MUIA_Virtgroup_Top, &inform.top);
        inform.visible_width = _mwidth(obj);
        inform.visible_height = _mheight(obj);
        get(obj, MUIA_Virtgroup_Width, &inform.virtual_width);
        get(obj, MUIA_Virtgroup_Height, &inform.virtual_height);
        DoMethodA(data->scroll_parent, (Msg)&inform);
    }

    return result;
}

/*
 * Construct Group with Group_Virtual TRUE before caller tags, which can
 * override it. Return superclass object or NULL. Child ownership and
 * partial-construction failure cleanup belong to Group; no local
 * allocation, and the scroll parent starts NULL.
 */
IPTR Virtgroup__OM_NEW(struct IClass *cl, Object *obj, struct opSet *msg)
{
    obj = (Object *)DoSuperNewTags
        (cl, obj, NULL,
        MUIA_Group_Virtual, TRUE, TAG_MORE, (IPTR) msg->ops_AttrList);
    if (obj)
        zune_group_virt_tell(obj, INST_DATA(cl, obj));
    return (IPTR)obj;
}

#if ZUNE_BUILTIN_VIRTGROUP
/*
 * When built in, route OM_NEW to the virtual-default constructor, OM_SET
 * and MUIM_Zune_Layout to the scroll-parent handlers and every other
 * message unchanged to Group. Return its result. Requires ABI-correct
 * message and live object except construction; no local resources.
 */
BOOPSI_DISPATCHER(IPTR, Virtgroup_Dispatcher, cl, obj, msg)
{
    switch (msg->MethodID)
    {
    case OM_NEW:
        return Virtgroup__OM_NEW(cl, obj, (struct opSet *)msg);
    case OM_SET:
        return Virtgroup_Set(cl, obj, (struct opSet *)msg);
    case MUIM_Zune_Layout:
        return Virtgroup_Layout(cl, obj, msg);
    default:
        return DoSuperMethodA(cl, obj, msg);
    }
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Virtgroup_desc =
{
    MUIC_Virtgroup,
    MUIC_Group,
    sizeof(struct Virtgroup_DATA),
    (void *) Virtgroup_Dispatcher
};
#endif /* ZUNE_BUILTIN_VIRTGROUP */
