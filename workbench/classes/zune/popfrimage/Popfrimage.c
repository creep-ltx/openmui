/*
    Popfrimage.mui for OpenMUI: a button that shows a background inside a
    frame and opens a window to choose both (the settings of TheBar.mcc).

    Only a program that asks for it opens this file. The window is Popframe's
    and Popimage's in one: Frameadjust.mui and Imageadjust.mui as two pages.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include "Popfrimage_mui.h"

struct Popfrimage_DATA
{
    Object *show;                   /* our Frimagedisplay */
    Object *win, *frame, *image;    /* the window while it is open */
    CONST_STRPTR title;             /* the program's */
};

IPTR Popfrimage__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct Popfrimage_DATA *data;
    Object *show = MUI_NewObject("Frimagedisplay.mui",
        MUIA_Framedisplay_Spec, GetTagData(MUIA_Framedisplay_Spec, 0, msg->ops_AttrList),
        MUIA_Imagedisplay_Spec, GetTagData(MUIA_Imagedisplay_Spec, 0, msg->ops_AttrList),
        TAG_DONE);

    if (!show) return 0;
    obj = (Object *)DoSuperNewTags(cl, obj, NULL,
        ButtonFrame,
        MUIA_Background, MUII_ButtonBack,
        MUIA_InputMode, MUIV_InputMode_RelVerify,
        InnerSpacing(4, 3),
        Child, (IPTR)show,
        TAG_MORE, (IPTR)msg->ops_AttrList);
    if (!obj) return 0;     /* the group has disposed its child */
    data = INST_DATA(cl, obj);
    data->show = show;
    data->title = (CONST_STRPTR)GetTagData(MUIA_Window_Title, 0, msg->ops_AttrList);
    DoMethod(obj, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)obj, 1, MUIM_Popfrimage_Open);
    return (IPTR)obj;
}

IPTR Popfrimage__OM_DISPOSE(Class *cl, Object *obj, Msg msg)
{
    struct Popfrimage_DATA *data = INST_DATA(cl, obj);

    if (data->win) MUI_DisposeObject(data->win);
    data->win = NULL;
    return DoSuperMethodA(cl, obj, msg);
}

IPTR Popfrimage__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct Popfrimage_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tags = msg->ops_AttrList, *tag;

    /* ours first: who is notified may ask */
    while ((tag = NextTagItem(&tags)))
        if (tag->ti_Tag == MUIA_Framedisplay_Spec || tag->ti_Tag == MUIA_Imagedisplay_Spec)
            SetAttrs(data->show, tag->ti_Tag, tag->ti_Data, TAG_DONE);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Popfrimage__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct Popfrimage_DATA *data = INST_DATA(cl, obj);

    if (msg->opg_AttrID == MUIA_Framedisplay_Spec || msg->opg_AttrID == MUIA_Imagedisplay_Spec)
        return DoMethodA(data->show, (Msg)msg);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Popfrimage__MUIM_Popfrimage_Open(Class *cl, Object *obj, Msg msg)
{
    static const char *const pages[] = {"Frame", "Background", NULL};
    struct Popfrimage_DATA *data = INST_DATA(cl, obj);
    Object *app = _app(obj), *ok, *cancel;
    ULONG x = 0, y = 0, open = FALSE;
    IPTR frame = 0, image = 0;

    if (!data->win)
    {
        get(_win(obj), MUIA_Window_LeftEdge, &x);
        get(_win(obj), MUIA_Window_TopEdge, &y);
        get(data->show, MUIA_Framedisplay_Spec, &frame);
        get(data->show, MUIA_Imagedisplay_Spec, &image);
        data->win = WindowObject,
            MUIA_Window_Title, (IPTR)data->title,
            MUIA_Window_Activate, TRUE,
            MUIA_Window_IsSubWindow, TRUE,
            MUIA_Window_AppWindow, TRUE,
            MUIA_Window_LeftEdge, _left(obj) + x,
            MUIA_Window_TopEdge, _bottom(obj) + y + 1,
            WindowContents, (IPTR)(VGroup,
                Child, (IPTR)(RegisterGroup(pages),
                    MUIA_CycleChain, 1,
                    Child, (IPTR)(data->frame = MUI_NewObject("Frameadjust.mui",
                        MUIA_CycleChain, 1,
                        MUIA_Frameadjust_Spec, frame,
                        TAG_DONE)),
                    Child, (IPTR)(data->image = MUI_NewObject("Imageadjust.mui",
                        MUIA_CycleChain, 1,
                        MUIA_Imageadjust_Spec, image,
                        MUIA_Imageadjust_Type, MUIV_Imageadjust_Type_Background,
                        MUIA_Imageadjust_Originator, (IPTR)obj,
                        TAG_DONE)),
                    End),
                Child, (IPTR)(HGroup,
                    MUIA_Group_SameWidth, TRUE,
                    Child, (IPTR)(ok = MUI_MakeObject(MUIO_Button, (IPTR)"_Ok")),
                    Child, (IPTR)HVSpace,
                    Child, (IPTR)HVSpace,
                    Child, (IPTR)(cancel = MUI_MakeObject(MUIO_Button, (IPTR)"_Cancel")),
                    End),
                End),
            End;
        if (!data->win) return 0;
        set(ok, MUIA_CycleChain, 1);
        set(cancel, MUIA_CycleChain, 1);
        DoMethod(app, OM_ADDMEMBER, (IPTR)data->win);
        DoMethod(ok, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 5,
            MUIM_Application_PushMethod, (IPTR)obj, 2, MUIM_Popfrimage_Close, TRUE);
        DoMethod(cancel, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 5,
            MUIM_Application_PushMethod, (IPTR)obj, 2, MUIM_Popfrimage_Close, FALSE);
        DoMethod(data->win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 5,
            MUIM_Application_PushMethod, (IPTR)obj, 2, MUIM_Popfrimage_Close, FALSE);
    }
    set(data->win, MUIA_Window_Open, TRUE);
    get(data->win, MUIA_Window_Open, &open);
    if (!open) DoMethod(obj, MUIM_Popfrimage_Close, FALSE);
    return 0;
}

IPTR Popfrimage__MUIM_Popfrimage_Close(Class *cl, Object *obj, struct MUIP_Popfrimage_Close *msg)
{
    struct Popfrimage_DATA *data = INST_DATA(cl, obj);
    Object *win = data->win;
    IPTR frame = 0, image = 0;

    if (!win) return 0;     /* closed twice in one round of input */
    set(win, MUIA_Window_Open, FALSE);
    if (msg->ok)
    {
        get(data->frame, MUIA_Frameadjust_Spec, &frame);
        if (frame) set(obj, MUIA_Framedisplay_Spec, frame);
        get(data->image, MUIA_Imageadjust_Spec, &image);
        if (image) set(obj, MUIA_Imagedisplay_Spec, image);
    }
    data->win = NULL;
    /* its previews are pushed methods: none for a disposed object */
    DoMethod(_app(obj), MUIM_Application_UnpushMethod, (IPTR)data->image, 0, 0);
    DoMethod(_app(obj), OM_REMMEMBER, (IPTR)win);
    MUI_DisposeObject(win);
    return 0;
}

IPTR Popfrimage__MUIM_DisconnectParent(Class *cl, Object *obj, Msg msg)
{
    struct Popfrimage_DATA *data = INST_DATA(cl, obj);

    if (data->win) DoMethod(obj, MUIM_Popfrimage_Close, FALSE);
    return DoSuperMethodA(cl, obj, msg);
}
