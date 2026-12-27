/*
    Copyright (C) 2002-2026, The AROS Development Team.
    All rights reserved.
*/

/* Area's context menu (MUIA_ContextMenu): the right button pressed over
 * the object builds and opens the menu, the pointer's moves follow it and
 * the release chooses. Only an object with a context menu gets here, and
 * the menu needs the menu module for its window anyway, so in the native
 * build this is part of it (modules.h, classes/omenu.c): Area's event
 * handling calls zune_area_menu(). Other builds include it in
 * classes/area.c. */

#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/gadtools.h>
#include <clib/alib_protos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "menu.h"
#include "modules.h"

extern struct Library *MUIMasterBase;

/* The object's window events: its handler node taken out (when it
 * listens to anything), given the new events and put back */
static void areamenu_events(Object *obj, struct MUI_AreaLive *live,
    ULONG events)
{
    if (live->ehn.ehn_Events)
        DoMethod(_win(obj), MUIM_Window_RemEventHandler, (IPTR)&live->ehn);
    live->ehn.ehn_Events = events;
    DoMethod(_win(obj), MUIM_Window_AddEventHandler, (IPTR)&live->ehn);
}

/* The strip of MUIA_ContextMenu TRUE (MUI 5): MUIA_ContextMenuHook's, or a
 * new one that the object, and those it is in, put their menus into
 * (MUIM_ContextMenuAdd; it can move the menu too). NULL: no menu. */
static Object *areamenu_strip(Object *obj, struct MUI_AreaLiveX *x,
    LONG *mx, LONG *my)
{
    struct Hook *hook = muiAreaData(obj)->mad_Rare->ContextMenuHook;
    struct List *menus = NULL;

    if (hook)
    {
        struct MUIP_ContextMenuBuild build =
            { MUIM_ContextMenuBuild, *mx, *my };

        return (Object *)CallHookPkt(hook, obj, &build);
    }
    if ((x->ContextStrip = MUI_NewObject(MUIC_Menustrip, TAG_DONE)))
    {
        DoMethod(obj, MUIM_ContextMenuAdd, (IPTR)x->ContextStrip, *mx, *my,
            (IPTR)mx, (IPTR)my);
        get(x->ContextStrip, MUIA_Family_List, &menus);
        if (menus && !IsListEmpty(menus))
            return x->ContextStrip;
    }
    return NULL;
}

/* The menu is closed: its own strip goes */
static void areamenu_free(struct MUI_AreaLiveX *x)
{
    if (x->ContextZMenu)
        zune_close_menu(x->ContextZMenu);
    x->ContextZMenu = NULL;
    if (x->ContextStrip)
        MUI_DisposeObject(x->ContextStrip);
    x->ContextStrip = NULL;
}

/* imsg: MENUDOWN over an object with a context menu, MENUUP or a move
 * with the right button held while its menu is open. Returns
 * MUI_EventHandlerRC_Eat. The open menu is kept in the live block's
 * extension (made here: only objects with a context menu need it). */
IPTR zune_area_menu(Object *obj, struct IntuiMessage *imsg)
{
    struct MUI_AreaLive *live = muiAreaData(obj)->mad_Live;
    struct MUI_AreaLiveX *x = zune_area_livex(obj, live);

    if (!x)
        ;
    else if (imsg->Class == IDCMP_MOUSEMOVE)
        zune_mouse_update(x->ContextZMenu, 0);
    else if (imsg->Code == MENUDOWN)
    {
        LONG mx = imsg->MouseX, my = imsg->MouseY;
        Object *menuobj;

        areamenu_free(x);
        menuobj = (Object *)DoMethod(obj, MUIM_ContextMenuBuild, mx, my);
        if (menuobj == (Object *)TRUE)
            menuobj = areamenu_strip(obj, x, &mx, &my);
        if (menuobj && menuobj != (Object *)MUIV_ContextMenuBuild_Default)
        {
            struct NewMenu *newmenu = NULL;

            /* The menu's items are not connected to their parents by
             * the family they are in */
            DoMethod(menuobj, MUIM_ConnectParent, (IPTR)obj);
            get(menuobj, MUIA_Menuitem_NewMenu, &newmenu);
            if (newmenu)
            {
                struct Window *w = _window(obj);

                x->ContextZMenu =
                    mx == imsg->MouseX && my == imsg->MouseY
                    ? zune_open_menu(w, newmenu)
                    : zune_open_menu_at(w, newmenu, w->LeftEdge + mx,
                        ZMENU_HELD | (UWORD)(w->TopEdge + my));
            }
            /* mouse moves only for a menu that opened: its MENUUP takes
             * them away again (area.c passes MENUUP on only while a menu
             * is open), and without one they would stay, every move eaten
             * here */
            if (x->ContextZMenu)
                areamenu_events(obj, live, live->ehn.ehn_Events
                    | IDCMP_MOUSEMOVE);
        }
        if (!x->ContextZMenu)
            areamenu_free(x);
    }
    else
    {
        struct MenuItem *item = zune_leave_menu(x->ContextZMenu);

        areamenu_events(obj, live, IDCMP_MOUSEBUTTONS);
        if (item)
        {
            Object *itemobj = (Object *)GTMENUITEM_USERDATA(item);

            if (item->Flags & CHECKIT)
                set(itemobj, MUIA_Menuitem_Checked,
                    !!(item->Flags & CHECKED));
            set(itemobj, MUIA_Menuitem_Trigger, item);
            DoMethod(obj, MUIM_ContextMenuChoice, (IPTR)itemobj);
        }
        areamenu_free(x);
    }
    return MUI_EventHandlerRC_Eat;
}
