/* The title gadget module (modules.h): the extra title bar gadgets
 * (Popup, Prefs, Snapshot, Iconify) and the Popup gadget's window menu
 * (wintitle.c). Off by default; the library calls it through modules.c
 * under the names modules.h gives them. */

#define zune_wintitle_create zmod_wintitle_create
#define zune_wintitle_menu zmod_wintitle_menu
#include "../wintitle.c"
#include <stdio.h>
#include <proto/dos.h>
#include <proto/layers.h>
#include "classes/application.h"
#include "classes/configdata.h"
#include "classes/dataspace.h"
#include "imspec.h"

/* MUIM_Window_Snapshot's change of the saved files (modules.h,
 * zune_window_save_snapshot): only explicit snapshots save, so the code
 * is loaded when a program or the user takes one (2026-11-13: it was in
 * the library) */
/* Edit only this ID in each saved position table. In particular, Save must
 * not copy session-only appearance preferences from ENV into ENVARC. */
static void zmod_window_save_snapshot(Object *obj, ULONG id, BOOL remember)
{
    Object *app = _app(obj), *config;
    CONST_STRPTR base = NULL;
    struct windowpos *current = NULL;
    struct {
        ULONG size;
        struct windowpos entries[MAXWINS];
    } *positions;
    int file;
    get(app, MUIA_Application_Base, &base);
    if (!base || !*base) return;
    set(app, MUIA_Application_SearchWinId, id);
    get(app, MUIA_Application_GetWinPos, &current);
    if (remember && !current) return;
    positions = AllocVec(sizeof(*positions), MEMF_PUBLIC | MEMF_CLEAR);
    config = MUI_NewObject(MUIC_Configdata, TAG_DONE);
    if (!positions || !config) goto done;
    for (file = 0; file < 2; file++)
    {
        char path[256];
        ULONG *saved, bytes = 0, count = 0, i;
        if (snprintf(path, sizeof(path), "%s:OpenMUI/%s.prefs",
                file ? "ENVARC" : "ENV", base) >= sizeof(path)) continue;
        BPTR existing = Lock(path, SHARED_LOCK);
        if (existing) UnLock(existing);
        DoMethod(config, MUIM_Dataspace_Clear);
        if (!DoMethod(config, MUIM_Configdata_Load, path) && existing)
            continue; /* Never replace an existing file that could not be read. */
        saved = (ULONG *)DoMethod(config, MUIM_Dataspace_Get,
            MUICFG_WindowPos, &bytes);
        if (saved)
        {
            if (bytes < sizeof(ULONG) || bytes > sizeof(*positions) ||
                *saved != bytes ||
                (bytes - sizeof(ULONG)) % sizeof(struct windowpos))
                continue; /* Preserve malformed data rather than reading past it. */
            count = (bytes - sizeof(ULONG)) / sizeof(struct windowpos);
            CopyMem(saved + 1, positions->entries,
                count * sizeof(struct windowpos));
        }
        for (i = 0; i < count; i++)
            if (positions->entries[i].id == id) break;
        if (remember)
        {
            if (i == count && count >= MAXWINS - 1) continue;
            positions->entries[i] = *current;
            if (i == count) count++;
        }
        else if (i < count)
        {
            memmove(&positions->entries[i], &positions->entries[i + 1],
                (count - i - 1) * sizeof(struct windowpos));
            count--;
        }
        positions->size = sizeof(ULONG) + count * sizeof(struct windowpos);
        if (count)
            DoMethod(config, MUIM_Dataspace_Add, positions, positions->size,
                MUICFG_WindowPos);
        else
            DoMethod(config, MUIM_Dataspace_Remove, MUICFG_WindowPos);
        DoMethod(config, MUIM_Configdata_Save, path);
    }
done:
    if (config) MUI_DisposeObject(config);
    FreeVec(positions);
}

/* The five system images of a render info's border scrollers that are
 * not made yet (ZUNE_SW_IMAGES) */
static __attribute__((noinline)) void wrap_images(struct MUI_RenderInfo *mri)
{
    static const UBYTE which[5] = {
        LEFTIMAGE, RIGHTIMAGE, UPIMAGE, DOWNIMAGE, SIZEIMAGE };
    Object **img = &mri->mri_LeftImage;
    int i;

    for (i = 0; i < 5; i++)
        if (!img[i])
            img[i] = NewObject(NULL, "sysiclass", SYSIA_DrawInfo,
                (IPTR)mri->mri_DrawInfo, SYSIA_Which, which[i], TAG_DONE);
}

/* MUI 5's scrollable contents for a window larger than the screen
 * (modules.h, zune_window_scrollwrap) */
static Object *zmod_window_scrollwrap(Object *obj, ULONG op)
{
    Object *virt = NULL, *root = NULL, *sg;
    struct List *children = NULL;
    APTR cstate;

    if (op == ZUNE_SW_IMAGES)
    {
        wrap_images((struct MUI_RenderInfo *)obj);
        return NULL;
    }
    if (op == ZUNE_SW_WRAP || op == ZUNE_SW_WRAPBORDER)
    {
        /* obj is the window, its root set up no more: both groups made
         * empty first, so a failure leaves the root as it was */
        get(obj, MUIA_Window_RootObject, &root);
        virt = MUI_NewObject(MUIC_Virtgroup, TAG_DONE);
        sg = virt ? MUI_NewObject(MUIC_Scrollgroup,
            MUIA_Scrollgroup_UseWinBorder, op == ZUNE_SW_WRAPBORDER,
            MUIA_Scrollgroup_Contents, (IPTR)virt, TAG_DONE) : NULL;
        if (!sg)
        {
            if (virt)
                MUI_DisposeObject(virt);
            return NULL;
        }
        DoMethod(root, MUIM_DisconnectParent);
        DoMethod(virt, OM_ADDMEMBER, (IPTR)root);
        DoMethod(sg, MUIM_ConnectParent, (IPTR)obj);
        return sg;
    }
    get(obj, MUIA_Scrollgroup_Contents, &virt);
    if (virt)
        get(virt, MUIA_Group_ChildList, &children);
    if (children)
    {
        cstate = children->lh_Head;
        root = NextObject(&cstate);
    }
    if (op == ZUNE_SW_UNWRAP && root)
    {
        DoMethod(virt, OM_REMMEMBER, (IPTR)root);
        MUI_DisposeObject(obj);
    }
    return root;
}

/* The window back buffer (modules.h): the screen's size, so no resize
 * outgrows it; a layer over all of it, as drawing through a RastPort
 * without one is not clipped (MUI's clip regions are installed there too,
 * mui_addclipregion.c), and a buffer that cannot have one is not used */
static void zmod_window_buffer(struct MUI_RenderInfo *mri)
{
    struct Window *win = mri->mri_Window;
    struct RastPort *rp = &mri->mri_Tail->BufferRP;
    struct Layer_Info *li;
    struct BitMap *bm;
    struct Layer *l;

    if (!(bm = AllocBitMap(win->WScreen->Width, win->WScreen->Height,
        GetBitMapAttr(win->RPort->BitMap, BMA_DEPTH), 0, win->RPort->BitMap)))
        return;
    if ((li = NewLayerInfo()))
    {
        if ((l = CreateUpfrontLayer(li, bm, 0, 0, win->WScreen->Width - 1,
            win->WScreen->Height - 1, LAYERSIMPLE, NULL)))
        {
            InitRastPort(rp);
            rp->BitMap = bm;
            rp->Layer = l;
            mri->mri_BufferBM = bm;
            return;
        }
        DisposeLayerInfo(li);
    }
    FreeBitMap(bm);
}

static void zmod_window_unbuffer(struct MUI_RenderInfo *mri)
{
    struct Layer *l = mri->mri_Tail->BufferRP.Layer;
    struct Layer_Info *li = l->LayerInfo;

    DeleteLayer(0, l);
    DisposeLayerInfo(li);
    /* DeleteLayer clears the layer's area with a blit that may still run:
     * freeing the bitmap under it corrupted the free memory list (the
     * next allocation crashed) */
    WaitBlit();
    FreeBitMap(mri->mri_BufferBM);
    mri->mri_BufferBM = NULL;
}

/* The hover background (spotUP's PR #6, for buttons): a button under the
 * pointer (RelVerify or Toggle, with a background of its own, shown and
 * not disabled) draws MUICFG_Background_Hover instead of its own. Its
 * background pointer is swapped while it is under the pointer
 * (MADF2_HOVERED), so no drawing code looks at hover at all; Area gives
 * the own one back before the object is hidden or given another
 * (zune_hover_gone). One record per window with a hovered button, each
 * used only by its window's task; the list linked under Forbid. */
struct hover
{
    struct hover *next;
    Object *win, *obj;
    struct MUI_ImageSpec_intern *own, *spec;
};
static struct hover *hovers;

static BOOL hover_button(Object *obj)
{
    struct MUI_AreaData *d = muiAreaData(obj);

    return (d->mad_InputMode == MUIV_InputMode_RelVerify
            || d->mad_InputMode == MUIV_InputMode_Toggle)
        && d->mad_Background
        && (d->mad_Flags & (MADF_CANDRAW | MADF_DISABLED)) == MADF_CANDRAW;
}

static BOOL hover_inside(Object *obj, LONG x, LONG y)
{
    return (_flags(obj) & MADF_CANDRAW) && x >= _left(obj)
        && x <= _right(obj) && y >= _top(obj) && y <= _bottom(obj);
}

/* The innermost hover button at x,y in obj's tree, or NULL */
static Object *hover_find(Object *obj, LONG x, LONG y)
{
    struct List *children = NULL;
    Object *child, *found;
    APTR state;

    if (!hover_inside(obj, x, y))
        return NULL;
    get(obj, MUIA_Group_ChildList, &children);
    if (children)
        for (state = children->lh_Head; (child = NextObject(&state)); )
            if ((found = hover_find(child, x, y)))
                return found;
    return hover_button(obj) ? obj : NULL;
}

/* The hovered button's own background back (redrawn when draw) */
static void hover_end(struct hover *h, BOOL draw)
{
    struct MUI_AreaData *d = muiAreaData(h->obj);

    d->mad_Background = h->own;
    d->mad_Flags2 &= ~MADF2_HOVERED;
    if (draw)
        MUI_Redraw(h->obj, MADF_DRAWOBJECT);
    zune_imspec_hide(h->spec);
    zune_imspec_cleanup(h->spec);
    h->obj = NULL;
}

/* The record of win (or holding obj), taken out of the list; NULL if none */
static struct hover *hover_take(Object *win, Object *obj)
{
    struct hover *h, **link;

    Forbid();
    for (link = &hovers; (h = *link) && h->win != win && h->obj != obj;
        link = &h->next)
        ;
    if (h)
        *link = h->next;
    Permit();
    return h;
}

static void zmod_window_hover(Object *win, LONG x, LONG y)
{
    struct hover *h = hover_take(win, NULL);
    Object *obj = NULL;

    if (x >= 0)
        obj = h && hover_inside(h->obj, x, y) ? h->obj
            : hover_find((Object *)XGET(win, MUIA_Window_RootObject), x, y);
    if (h && h->obj != obj)
        hover_end(h, TRUE);
    if (obj && (!h || !h->obj))
    {
        if (!h && !(h = AllocVec(sizeof(*h), MEMF_ANY)))
            return;
        h->win = win;
        if ((h->spec = zune_imspec_setup(
            (IPTR)muiGlobalInfo(obj)->mgi_Prefs->hover_background,
            muiRenderInfo(obj))))
        {
            zune_imspec_show(h->spec, obj);
            h->obj = obj;
            h->own = muiAreaData(obj)->mad_Background;
            muiAreaData(obj)->mad_Background = h->spec;
            muiAreaData(obj)->mad_Flags2 |= MADF2_HOVERED;
            MUI_Redraw(obj, MADF_DRAWOBJECT);
        }
    }
    /* a record only while a button of the window is hovered */
    if (h && h->obj)
    {
        Forbid();
        h->next = hovers;
        hovers = h;
        Permit();
    }
    else
        FreeVec(h);
}

/* obj is being hidden or given another background: its own back, and the
 * window's record gone */
static void zmod_hover_gone(Object *obj)
{
    struct hover *h = hover_take((Object *)-1, obj);

    if (h)
    {
        hover_end(h, FALSE);
        FreeVec(h);
    }
}

static const struct ZuneWintitleModule wintitle_module = {
    zmod_wintitle_create, zmod_wintitle_menu, zmod_window_scrollwrap,
    zmod_window_save_snapshot, zmod_window_buffer, zmod_window_unbuffer,
    zmod_window_hover, zmod_hover_gone
};

BOOPSI_DISPATCHER(IPTR, Zwintitle_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
        return (IPTR)&wintitle_module;
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zwintitle_desc =
{
    MUIC_Zwintitle,
    ROOTCLASS,
    0,
    (void *) Zwintitle_Dispatcher
};
