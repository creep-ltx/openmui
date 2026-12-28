/*
 * muiscreen.library for AmigaOS 3 (m68k): MUI's public screen library,
 * written for OpenMUI after a study of MUI 3.8's muiscreen.library 19.12
 * (docs/developer-guide.md, "The clean-room rule"; no code copied). The same function table, file format and screen
 * process, without MUI's private muigfx/muilowlevel libraries.
 *
 *   -30 AllocPubScreenDesc(src a0)     -36 FreePubScreenDesc(desc a0)
 *   -42 OpenPubFile(name a0, mode d0)  -48 ClosePubFile(pf a0)
 *   -54 ReadPubFile(pf a0)             -60 WritePubFile(pf a0, desc a1)
 *   -66 OpenPubScreen(desc a0)         -72 ClosePubScreen(name a0)
 *   -78 AddInfoClient(sic a0)          -84 RemInfoClient(sic a0)
 *   -90 private: a desc from the Workbench screen (desc a0, flags d0)
 *   -96 private: (MUI draws a screen's background; here: nothing)
 *
 * Each screen it opens has a process of its own, "MUI-PubScreen-<name>":
 * it waits for the close gadget, CTRL-C (MUIS_ClosePubScreen) and, with
 * AutoClose, Intuition's signal that the last visitor left; then it makes
 * the screen private (which fails while visitors remain: the screen stays)
 * and closes it.
 */

#include <stddef.h>
#include <exec/types.h>
#include <exec/resident.h>
#include <exec/libraries.h>
#include <exec/semaphores.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <intuition/imageclass.h>
#include <intuition/gadgetclass.h>
#include <graphics/gfxbase.h>
#include <graphics/text.h>
#include <graphics/rastport.h>
#include <libraries/iffparse.h>
#include <datatypes/datatypes.h>
#include <datatypes/pictureclass.h>
#include <utility/hooks.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/iffparse.h>
#include <proto/diskfont.h>
#include <proto/datatypes.h>
#include <libraries/mui.h>
#include <libraries/muiscreen.h>

#define LIBNAME "muiscreen.library"
#define VERSION 19
/* below MUI 3.8's 19.12, so the installer keeps a real MUI's own one */
#define REVISION 2
#define VSTRING "muiscreen.library 19.2 (28.12.2026) OpenMUI"

#ifndef REG
#define REG(r, a) a __asm(#r)
#endif
#define DESC_SIZE 1084
#define DESC_VERSION 19
#define PROC_PREFIX "MUI-PubScreen-"

_Static_assert(sizeof(struct MUI_PubScreenDesc) == DESC_SIZE, "desc size");

struct MSBase
{
    struct Library lib;
    UWORD pad;
    BPTR seglist;
    struct SignalSemaphore screens;  /* OpenPubScreen / ClosePubScreen */
    struct SignalSemaphore clientsem;
    struct MinList clients;          /* struct MUIS_InfoClient */
};

struct ExecBase *SysBase;
struct DosLibrary *DOSBase;
struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Library *DataTypesBase;  /* at the first background picture, until expunge */
static struct MSBase *Base;

/* ---- small string helpers (no C library) ---- */

static ULONG slen(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return p - s;
}

static void scopy(char *d, const char *s, ULONG max)
{
    while (max > 1 && *s) { *d++ = *s++; max--; }
    *d = 0;
}

static char *sappend(char *d, const char *s)
{
    while (*s) *d++ = *s++;
    *d = 0;
    return d;
}

/* The screen process's name: PROC_PREFIX and at most PSD_MAXLEN_NAME - 1
 * characters of the screen's (public screen names may be 139: a longer
 * one overran the caller's stack) */
static void proc_name(char *d, const char *name)
{
    char *end;

    d = sappend(d, PROC_PREFIX);
    for (end = d + PSD_MAXLEN_NAME - 1; *name && d < end; )
        *d++ = *name++;
    *d = 0;
}

static int lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

static BOOL sameci(const char *a, const char *b)
{
    while (*a && lower((UBYTE)*a) == lower((UBYTE)*b)) a++, b++;
    return !*a && !*b;
}

static void mcopy(void *d, const void *s, ULONG n)
{
    UBYTE *dd = d;
    const UBYTE *ss = s;
    while (n--) *dd++ = *ss++;
}

/* gcc may emit calls to these for struct copies and clears */
void *memcpy(void *d, const void *s, unsigned long n) { mcopy(d, s, n); return d; }
void *memset(void *d, int c, unsigned long n)
{
    UBYTE *p = d;
    while (n--) *p++ = c;
    return d;
}

/* ---- descriptions ---- */

static const UBYTE def_palette[8][3] = {
    { 0xAA, 0xAA, 0xAA }, { 0x00, 0x00, 0x00 }, { 0xFF, 0xFF, 0xFF },
    { 0x66, 0x88, 0xBB }, { 0xFF, 0x00, 0x00 }, { 0x00, 0xFF, 0x00 },
    { 0x00, 0x00, 0xFF }, { 0xFF, 0xFF, 0x00 } };
static const BYTE pens4[12] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };

static ULONG rep8(UBYTE c)
{
    return c * 0x01010101UL;
}

static void set_rgb(struct MUI_RGBcolor *c, const UBYTE *rgb)
{
    c->red = rep8(rgb[0]);
    c->green = rep8(rgb[1]);
    c->blue = rep8(rgb[2]);
}

/* -90: pens (flags bit 2), palette (bit 0) and display (bit 1) from the
 * public screen named Workbench, if it is open */
static void L_FromWorkbench(REG(a0, struct MUI_PubScreenDesc *d), REG(d0, ULONG flags))
{
    struct Screen *wb;
    int i;

    if (flags & 4)
        mcopy(d->SystemPens, pens4, 12);
    if (!(flags & 3) || !(wb = LockPubScreen("Workbench")))
        return;
    {
        struct ViewPort *vp = &wb->ViewPort;
        LONG depth = GetBitMapAttr(wb->RastPort.BitMap, BMA_DEPTH);
        LONG ncol = depth >= 8 ? 256 : 1 << depth;

        if (flags & 1)
        {
            for (i = 0; i < 8; i++)
            {
                LONG pen = i < 4 ? i : ncol - 8 + i;
                ULONG rgb[3];

                if (pen < 0 || pen >= ncol || (i >= 4 && ncol < 8))
                    continue;
                GetRGB32(vp->ColorMap, pen, 1, rgb);
                d->Palette[i].red = rgb[0];
                d->Palette[i].green = rgb[1];
                d->Palette[i].blue = rgb[2];
            }
        }
        if (flags & 2)
        {
            d->DisplayID = GetVPModeID(vp);
            d->DisplayWidth = wb->Width;
            d->DisplayHeight = wb->Height;
            d->DisplayDepth = depth > 8 ? 8 : depth;
        }
    }
    UnlockPubScreen(NULL, wb);
}

static struct MUI_PubScreenDesc *L_AllocPubScreenDesc(REG(a0, struct MUI_PubScreenDesc *src))
{
    struct MUI_PubScreenDesc *d = AllocVec(DESC_SIZE, MEMF_PUBLIC | MEMF_CLEAR);
    int i;

    if (!d)
        return NULL;
    d->Version = DESC_VERSION;
    scopy(d->Name, "(unnamed)", sizeof(d->Name));
    scopy(d->Title, "MUI Public Screen", sizeof(d->Title));
    d->DisplayID = 0x8000;
    d->DisplayWidth = 640;
    d->DisplayHeight = 200;
    d->DisplayDepth = 2;
    d->AutoScroll = 1;
    d->Interleaved = 1;
    for (i = 0; i < 8; i++)
        set_rgb(&d->Palette[i], def_palette[i]);
    L_FromWorkbench(d, ~0UL);
    if (src)
        mcopy(d, src, DESC_SIZE);
    return d;
}

static void L_FreePubScreenDesc(REG(a0, struct MUI_PubScreenDesc *d))
{
    FreeVec(d);
}

/* ---- PublicScreens.iff: FORM PREF, PRHD (6 zero bytes), one MPUB of
 * 1084 bytes per screen ---- */

#define ID_PREF MAKE_ID('P','R','E','F')
#define ID_PRHD MAKE_ID('P','R','H','D')
#define ID_MPUB MAKE_ID('M','P','U','B')

struct PubFile
{
    struct IFFHandle *iff;
    struct Library *iffbase;
    LONG mode;
    struct MUI_PubScreenDesc desc;
    char name[1];
};

#define IFFParseBase pf->iffbase

static void pf_free(struct PubFile *pf, BOOL opened)
{
    if (pf->iff)
    {
        if (opened)
            CloseIFF(pf->iff);
        if (pf->iff->iff_Stream)
            Close(pf->iff->iff_Stream);
        FreeIFF(pf->iff);
    }
    if (opened && pf->mode == MODE_NEWFILE)
        SetProtection(pf->name, FIBF_EXECUTE);
    if (pf->iffbase)
        CloseLibrary(pf->iffbase);
    FreeVec(pf);
}

static APTR L_OpenPubFile(REG(a0, STRPTR name), REG(d0, ULONG mode))
{
    static const LONG stops[] = { ID_PREF, ID_MPUB };
    struct PubFile *pf = AllocVec(sizeof(*pf) + slen(name), MEMF_PUBLIC | MEMF_CLEAR);
    struct ContextNode *cn;
    BOOL write = mode == MODE_NEWFILE;

    if (!pf)
        return NULL;
    pf->mode = mode;
    scopy(pf->name, name, slen(name) + 1);
    if (!(pf->iffbase = OpenLibrary("iffparse.library", 37))
        || !(pf->iff = AllocIFF())
        || !(pf->iff->iff_Stream = Open(name, mode)))
        goto fail;
    InitIFFasDOS(pf->iff);
    if (OpenIFF(pf->iff, write ? IFFF_WRITE : IFFF_READ))
        goto fail;
    if (write)
    {
        static const UBYTE prhd[6];
        if (PushChunk(pf->iff, ID_PREF, ID_FORM, IFFSIZE_UNKNOWN)
            || PushChunk(pf->iff, 0, ID_PRHD, sizeof(prhd))
            || WriteChunkBytes(pf->iff, (APTR)prhd, sizeof(prhd)) != sizeof(prhd)
            || PopChunk(pf->iff))
            goto failopen;
        return pf;
    }
    if (ParseIFF(pf->iff, IFFPARSE_STEP)
        || !(cn = CurrentChunk(pf->iff))
        || cn->cn_ID != ID_FORM || cn->cn_Type != ID_PREF
        || StopChunks(pf->iff, (LONG *)stops, 1)
        || StopOnExit(pf->iff, ID_PREF, ID_FORM))
        goto failopen;
    return pf;
failopen:
    pf_free(pf, TRUE);
    return NULL;
fail:
    pf_free(pf, FALSE);
    return NULL;
}

static void L_ClosePubFile(REG(a0, struct PubFile *pf))
{
    if (pf)
        pf_free(pf, TRUE);
}

/* The next description; the handle's own buffer (valid until the next
 * read or the close). A record of version 12 is converted; a foreign
 * screen's record is skipped. */
static struct MUI_PubScreenDesc *L_ReadPubFile(REG(a0, struct PubFile *pf))
{
    struct MUI_PubScreenDesc *d = &pf->desc;

    while (!ParseIFF(pf->iff, IFFPARSE_SCAN))
    {
        struct ContextNode *cn = CurrentChunk(pf->iff);

        if (!cn || cn->cn_ID != ID_MPUB)
            continue;
        while (ReadChunkBytes(pf->iff, d, DESC_SIZE) == DESC_SIZE)
        {
            d->Changed = 0;
            d->UserData = NULL;
            /* a damaged file's strings end inside their fields */
            d->Name[PSD_MAXLEN_NAME - 1] = 0;
            d->Title[PSD_MAXLEN_TITLE - 1] = 0;
            d->Font[PSD_MAXLEN_FONT - 1] = 0;
            d->Background[PSD_MAXLEN_BACKGROUND - 1] = 0;
            if (d->DummyWasForeign)
                continue;
            if (d->Version == 12)
            {
                static const UBYTE more[4][3] = { { 0xEE, 0x44, 0x44 },
                    { 0x55, 0xDD, 0x55 }, { 0x00, 0x44, 0xDD },
                    { 0xEE, 0x99, 0x00 } };
                struct MUI_RGBcolor old[8];
                int i;

                mcopy(old, d->Palette, sizeof(old));
                d->Palette[0] = old[7];
                d->Palette[1] = old[2];
                d->Palette[2] = old[3];
                d->Palette[3] = old[5];
                for (i = 0; i < 4; i++)
                    set_rgb(&d->Palette[4 + i], more[i]);
                mcopy(d->SystemPens, pens4, 12);
            }
            return d;
        }
    }
    return NULL;
}

static BOOL L_WritePubFile(REG(a0, struct PubFile *pf), REG(a1, struct MUI_PubScreenDesc *d))
{
    d->Version = DESC_VERSION;
    return !PushChunk(pf->iff, 0, ID_MPUB, DESC_SIZE)
        && WriteChunkBytes(pf->iff, d, DESC_SIZE) == DESC_SIZE
        && !PopChunk(pf->iff);
}

#undef IFFParseBase

/* ---- info clients ---- */

static void L_AddInfoClient(REG(a0, struct MUIS_InfoClient *c))
{
    ObtainSemaphore(&Base->clientsem);
    AddTail((struct List *)&Base->clients, (struct Node *)c);
    ReleaseSemaphore(&Base->clientsem);
}

static void L_RemInfoClient(REG(a0, struct MUIS_InfoClient *c))
{
    ObtainSemaphore(&Base->clientsem);
    Remove((struct Node *)c);
    ReleaseSemaphore(&Base->clientsem);
}

/* The field after the task is a signal mask (as MUI 3.8 passes it) */
static void tell_clients(void)
{
    struct MinNode *n;

    ObtainSemaphore(&Base->clientsem);
    for (n = Base->clients.mlh_Head; n->mln_Succ; n = n->mln_Succ)
    {
        struct MUIS_InfoClient *c = (struct MUIS_InfoClient *)n;
        Signal(c->task, c->sigbit);
    }
    ReleaseSemaphore(&Base->clientsem);
}

/* ---- the screen process ---- */

/* One screen, held by its process. Every part is optional but the screen;
 * a part that cannot be made is left out. */
struct Stage
{
    struct Screen *screen;
    LONG leave;                    /* signal: the last visitor left; -1: none */
    char name[PSD_MAXLEN_NAME];
    char title[64 + PSD_MAXLEN_TITLE]; /* room for the gadget's spaces first */

    struct                         /* the screen's font */
    {
        struct TextFont *font;
        struct TextAttr attr;
        char file[PSD_MAXLEN_FONT + 6];
    } type;

    struct                         /* the background picture, tiled */
    {
        struct Hook hook;
        Object *picture;           /* datatype object that owns the bitmap */
        struct BitMap *bm;
        WORD w, h;
    } wall;

    struct                         /* the close gadget: a small backdrop window */
    {
        struct Window *window;
        struct Gadget gadget;
        Object *image;
        struct DrawInfo info;      /* the screen's, with quiet pens */
        UWORD pens[NUMDRIPENS + 1];
    } door;
};

struct Startup
{
    struct Message msg;
    struct MUI_PubScreenDesc *desc;
    BOOL ok;
};

/* The background hook: the picture tiled from the screen's corner, or
 * pen 0 */
struct BackFillMsg
{
    struct Layer *l;
    struct Rectangle r;
    LONG ox, oy;
};

static ULONG backfill_func(REG(a0, struct Hook *h), REG(a2, struct RastPort *rp),
    REG(a1, struct BackFillMsg *m))
{
    struct Stage *st = h->h_Data;
    struct RastPort my = *rp;
    LONG x, y;

    my.Layer = NULL;
    if (!st->wall.bm)
    {
        SetAPen(&my, 0);
        RectFill(&my, m->r.MinX, m->r.MinY, m->r.MaxX, m->r.MaxY);
        return 0;
    }
    for (y = m->r.MinY; y <= m->r.MaxY; )
    {
        LONG sy = (UWORD)y % (UWORD)st->wall.h, h2 = st->wall.h - sy;

        if (h2 > m->r.MaxY - y + 1)
            h2 = m->r.MaxY - y + 1;
        for (x = m->r.MinX; x <= m->r.MaxX; )
        {
            LONG sx = (UWORD)x % (UWORD)st->wall.w, w2 = st->wall.w - sx;

            if (w2 > m->r.MaxX - x + 1)
                w2 = m->r.MaxX - x + 1;
            BltBitMap(st->wall.bm, sx, sy, my.BitMap, x, y, w2, h2, 0xC0, 0xFF, NULL);
            x += w2;
        }
        y += h2;
    }
    return 0;
}

/* The picture loaded for the open screen, and drawn below its title bar
 * (in the screen's process while OpenPubScreen holds the semaphore) */
static void hang_wall(struct Stage *st, const char *file)
{
    struct Screen *s = st->screen;
    struct BitMapHeader *bmh = NULL;
    struct BackFillMsg all = { NULL,
        { 0, s->BarHeight + 1, s->Width - 1, s->Height - 1 }, 0, 0 };

    if (!DataTypesBase && !(DataTypesBase = OpenLibrary("datatypes.library", 39)))
        return;
    st->wall.picture = NewDTObject((APTR)file, DTA_GroupID, GID_PICTURE,
        PDTA_Screen, (ULONG)s, PDTA_Remap, TRUE, PDTA_FreeSourceBitMap, TRUE,
        OBP_Precision, PRECISION_IMAGE, TAG_DONE);
    if (!st->wall.picture)
        return;
    if (DoDTMethod(st->wall.picture, NULL, NULL, DTM_PROCLAYOUT, NULL, TRUE))
    {
        GetDTAttrs(st->wall.picture, PDTA_DestBitMap, (ULONG)&st->wall.bm,
            PDTA_BitMapHeader, (ULONG)&bmh, TAG_DONE);
        if (!st->wall.bm)
            GetDTAttrs(st->wall.picture, PDTA_BitMap, (ULONG)&st->wall.bm, TAG_DONE);
    }
    if (st->wall.bm && bmh && bmh->bmh_Width && bmh->bmh_Height)
    {
        st->wall.w = bmh->bmh_Width;
        st->wall.h = bmh->bmh_Height;
        backfill_func(&st->wall.hook, &s->RastPort, &all);
    }
    else
        st->wall.bm = NULL;
}

static void drop_wall(struct Stage *st)
{
    st->wall.bm = NULL;
    if (st->wall.picture)
        DisposeDTObject(st->wall.picture);
    st->wall.picture = NULL;
}

/* "name/size" (MUI's font spec) opened from disk */
static void find_type(struct Stage *st, const char *spec)
{
    struct Library *DiskfontBase;
    struct TextAttr *ta = &st->type.attr;
    char *p = st->type.file;
    LONG size = 0;

    while (*spec && *spec != '/' && p < st->type.file + PSD_MAXLEN_FONT)
        *p++ = *spec++;
    *p = 0;
    if (*spec++ != '/' || p == st->type.file)
        return;
    while (*spec >= '0' && *spec <= '9')
        size = size * 10 + *spec++ - '0';
    if (p - st->type.file < 5 || !sameci(p - 5, ".font"))
        sappend(p, ".font");
    ta->ta_Name = st->type.file;
    ta->ta_YSize = size;
    if (!(DiskfontBase = OpenLibrary("diskfont.library", 36)))
        return;
    if ((st->type.font = OpenDiskFont(ta)))
    {
        ta->ta_YSize = st->type.font->tf_YSize;
        ta->ta_Style = st->type.font->tf_Style;
        ta->ta_Flags = st->type.font->tf_Flags;
    }
    CloseLibrary(DiskfontBase);
}

static void drop_door(struct Stage *st)
{
    if (st->door.window)
        CloseWindow(st->door.window);
    if (st->door.image)
        DisposeObject(st->door.image);
    st->door.window = NULL;
    st->door.image = NULL;
}

/* The close gadget at the title bar's left end. A screen has no gadgets of
 * its own there: a backdrop window as large as the gadget carries it, and
 * the bar goes behind the backdrop windows (ShowTitle). */
static void fit_door(struct Stage *st)
{
    struct Screen *s = st->screen;
    struct Gadget *g = &st->door.gadget;
    struct DrawInfo *dri = GetScreenDrawInfo(s);
    UWORD n;

    if (!dri)
        return;
    /* a click makes the window active: it shall not show in the gadget */
    st->door.info = *dri;
    st->door.info.dri_Pens = st->door.pens;
    n = dri->dri_NumPens < NUMDRIPENS ? dri->dri_NumPens : NUMDRIPENS;
    mcopy(st->door.pens, dri->dri_Pens, n * sizeof(UWORD));
    st->door.pens[FILLPEN] = st->door.pens[BACKGROUNDPEN];
    st->door.info.dri_NumPens = n;
    FreeScreenDrawInfo(s, dri);

    st->door.image = NewObject(NULL, "sysiclass", SYSIA_Which, CLOSEIMAGE,
        SYSIA_DrawInfo, (ULONG)&st->door.info, IA_Height, s->BarHeight + 1, TAG_DONE);
    if (!st->door.image)
        return;
    g->NextGadget = NULL;
    g->Width = ((struct Image *)st->door.image)->Width;
    g->Height = ((struct Image *)st->door.image)->Height;
    g->Flags = GFLG_GADGIMAGE | GFLG_GADGHIMAGE;
    g->Activation = GACT_RELVERIFY;
    g->GadgetType = GTYP_BOOLGADGET;
    g->GadgetRender = g->SelectRender = st->door.image;
    st->door.window = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s,
        WA_Left, 0, WA_Top, 0, WA_Width, g->Width, WA_Height, g->Height, WA_Backdrop, TRUE, WA_Borderless, TRUE,
        WA_RMBTrap, TRUE, WA_IDCMP, IDCMP_GADGETUP, WA_Gadgets, (ULONG)g, TAG_DONE);
    if (!st->door.window)
        drop_door(st);
}

/* The title moved right of the gadget: spaces in front of it */
static void shift_title(struct Stage *st, const char *title)
{
    struct Screen *s = st->screen;
    UWORD space = TextLength(&s->RastPort, " ", 1);
    UWORD n = space ? (UWORD)(st->door.gadget.Width + 1 + space) / space : 0;
    char *t = st->title;

    if (n > 63)
        n = 63;
    while (n--)
        *t++ = ' ';
    scopy(t, title, PSD_MAXLEN_TITLE);
    s->Title = s->DefaultTitle = st->title;
    ShowTitle(s, TRUE);            /* drawn again */
}

/* The description's fields that are a screen tag as they are, after an
 * exclusive or and an addition */
#define FIELD(tag, f, flip, add) { tag, offsetof(struct MUI_PubScreenDesc, f), \
    sizeof(((struct MUI_PubScreenDesc *)0)->f), flip, add }
static const struct { ULONG tag; UWORD at; UBYTE size, flip, add; } fields[] = {
    FIELD(SA_DisplayID, DisplayID, 0, 0),
    FIELD(SA_Overscan, OverscanType, 0, OSCAN_TEXT),
    FIELD(SA_Width, DisplayWidth, 0, 0),
    FIELD(SA_Height, DisplayHeight, 0, 0),
    FIELD(SA_Depth, DisplayDepth, 0, 0),
    FIELD(SA_Interleaved, Interleaved, 0, 0),
    FIELD(SA_AutoScroll, AutoScroll, 0, 0),
    FIELD(SA_Exclusive, Exclusive, 0, 0),
    FIELD(SA_Draggable, NoDrag, 1, 0),
};
#define NFIELDS (sizeof(fields) / sizeof(fields[0]))

static ULONG field_value(const struct MUI_PubScreenDesc *d, int i)
{
    const UBYTE *p = (const UBYTE *)d + fields[i].at;
    ULONG v = fields[i].size == 4 ? *(const ULONG *)p
        : fields[i].size == 2 ? *(const UWORD *)p : *p;

    return (v ^ fields[i].flip) + fields[i].add;
}

/* A pen of the description counts from the first (0 to 3) or, negative,
 * from the last (-1 to -4): the pen on a screen of ncol colours */
static LONG real_pen(LONG pen, LONG ncol)
{
    return pen < 0 ? ncol + pen : pen;
}

/* Pen number and colour of the palette's entry i on a screen of ncol
 * colours: the first four pens and, from 8 colours on, the last four.
 * FALSE: the screen has no such pen. */
static BOOL palette_pen(LONG *pen, int i, LONG ncol)
{
    *pen = real_pen(i < 4 ? i : i - 8, ncol);
    return i < 4 ? i < ncol : ncol >= 8;
}

/* The palette as SA_Colors32 takes it: one run for each colour (count and
 * first pen in one long), a 0 at the end */
#define COLOURLIST (PSD_NUMCOLS * 4 + 1)

static void colour_list(ULONG *l, const struct MUI_PubScreenDesc *d, LONG ncol)
{
    LONG pen;
    int i;

    for (i = 0; i < PSD_NUMCOLS; i++)
        if (palette_pen(&pen, i, ncol))
        {
            *l++ = 1UL << 16 | pen;
            *l++ = d->Palette[i].red;
            *l++ = d->Palette[i].green;
            *l++ = d->Palette[i].blue;
        }
    *l = 0;
}

/* Open and furnish the screen of desc for this (the screen's) process.
 * It stays behind the others until it is ready. */
static BOOL raise_stage(struct Stage *st, struct MUI_PubScreenDesc *d)
{
    ULONG colours[COLOURLIST];
    struct TagItem tags[NFIELDS + 1];
    UWORD pens[PSD_NUMSYSPENS + 1];
    LONG pen, ncol = 1L << (d->DisplayDepth < 8 ? d->DisplayDepth : 8);
    BOOL picture = d->Background[0] != 0;
    int i;

    for (i = 0; i < NFIELDS; i++)
    {
        tags[i].ti_Tag = fields[i].tag;
        tags[i].ti_Data = field_value(d, i);
    }
    tags[i].ti_Tag = TAG_DONE;
    for (i = 0; i < PSD_NUMSYSPENS; i++)
        pens[i] = real_pen(d->SystemPens[i], ncol);
    pens[i] = (UWORD)~0;
    colour_list(colours, d, ncol);

    scopy(st->name, d->Name, sizeof(st->name));
    scopy(st->title, d->Title, PSD_MAXLEN_TITLE);
    find_type(st, d->Font);
    st->wall.hook.h_Entry = (HOOKFUNC)backfill_func;
    st->wall.hook.h_Data = st;
    st->leave = d->AutoClose ? AllocSignal(-1) : -1;

    st->screen = OpenScreenTags(NULL,
        SA_PubName, (ULONG)st->name,
        SA_PubTask, (ULONG)FindTask(NULL),
        SA_PubSig, st->leave,
        SA_Title, (ULONG)st->title,
        SA_Pens, (ULONG)pens,
        SA_Colors32, (ULONG)colours,
        SA_SharePens, TRUE,
        SA_Behind, TRUE,
        st->type.font ? SA_Font : SA_SysFont, st->type.font ? (ULONG)&st->type.attr : 1,
        picture ? SA_BackFill : TAG_IGNORE, (ULONG)&st->wall.hook,
        TAG_MORE, (ULONG)tags);
    if (!st->screen)
        return FALSE;
    /* the palette's pens stay as they are while the screen is open */
    for (i = 0; i < PSD_NUMCOLS; i++)
        if (palette_pen(&pen, i, ncol))
            ObtainPen(st->screen->ViewPort.ColorMap, pen, d->Palette[i].red,
                d->Palette[i].green, d->Palette[i].blue, 0);
    if (d->CloseGadget)
        fit_door(st);
    if (st->door.window)
        shift_title(st, (const char *)d->Title);
    ShowTitle(st->screen, FALSE);
    if (picture)
        hang_wall(st, (const char *)d->Background);
    if (!d->Behind)
        ScreenToFront(st->screen);
    PubScreenStatus(st->screen, 0);
    return TRUE;
}

/* Close the screen: FALSE, and it is as before, while someone uses it */
static BOOL strike_stage(struct Stage *st)
{
    BOOL door = st->door.window != NULL;

    if (!(PubScreenStatus(st->screen, PSNF_PRIVATE) & 1))
        return FALSE;
    drop_door(st);
    /* a window that is not a visitor's (opened by address) keeps it open */
    if (!st->screen->FirstWindow)
    {
        /* the picture first: it holds pens of the screen */
        drop_wall(st);
        if (CloseScreen(st->screen))
            return TRUE;
    }
    if (door)
        fit_door(st);
    PubScreenStatus(st->screen, 0);
    return FALSE;
}

/* What the screen leaves behind, or a failed opening */
static void free_stage(struct Stage *st)
{
    if (st->type.font)
        CloseFont(st->type.font);
    if (st->leave >= 0)
        FreeSignal(st->leave);
    FreeVec(st);
}

/* TRUE when the close gadget was clicked */
static BOOL door_used(struct Stage *st)
{
    struct Message *m;
    BOOL used = FALSE;

    if (st->door.window)
        while ((m = GetMsg(st->door.window->UserPort)))
        {
            used = TRUE;           /* the window asks for nothing else */
            ReplyMsg(m);
        }
    return used;
}

static void screen_process(void)
{
    struct Process *me;
    struct Startup *order;
    struct Stage *st;
    struct Library *self;
    BOOL ok;

    SysBase = *(struct ExecBase **)4;
    me = (struct Process *)FindTask(NULL);
    WaitPort(&me->pr_MsgPort);
    order = (struct Startup *)GetMsg(&me->pr_MsgPort);
    /* the library stays open for the screen's lifetime */
    self = OpenLibrary(LIBNAME, 0);
    if ((st = AllocVec(sizeof(*st), MEMF_PUBLIC | MEMF_CLEAR)))
        st->leave = -1;
    ok = order->ok = st && raise_stage(st, order->desc);
    ReplyMsg(&order->msg);
    if (ok)
    {
        ULONG asked = SIGBREAKF_CTRL_C, got;

        if (st->leave >= 0)
            asked |= 1UL << st->leave;
        tell_clients();
        do
        {
            /* the gadget's window can be a new one after a failed close */
            got = Wait(asked | (st->door.window
                ? 1UL << st->door.window->UserPort->mp_SigBit : 0));
        } while (!((got & asked) | door_used(st)) || !strike_stage(st));
        tell_clients();
    }
    if (st)
        free_stage(st);
    /* no switch to another task between the close and this code's end */
    Forbid();
    if (self)
        CloseLibrary(self);
}

static STRPTR L_OpenPubScreen(REG(a0, struct MUI_PubScreenDesc *d))
{
    char pname[sizeof(PROC_PREFIX) + PSD_MAXLEN_NAME];
    struct List *list;
    struct Node *n;
    struct MsgPort *port;
    struct Startup st;
    struct Process *proc;
    STRPTR result = NULL;

    ObtainSemaphore(&Base->screens);
    /* a public screen of that name (any, ignoring case) is not opened again */
    list = LockPubScreenList();
    for (n = list->lh_Head; n->ln_Succ; n = n->ln_Succ)
        if (n->ln_Name && sameci(n->ln_Name, d->Name))
            break;
    UnlockPubScreenList();
    if (!n->ln_Succ && (port = CreateMsgPort()))
    {
        proc_name(pname, d->Name);
        st.msg.mn_Node.ln_Type = NT_MESSAGE;
        st.msg.mn_ReplyPort = port;
        st.msg.mn_Length = sizeof(st);
        st.desc = d;
        st.ok = FALSE;
        proc = CreateNewProcTags(NP_Entry, (ULONG)screen_process, NP_Name, (ULONG)pname,
            NP_StackSize, 16384,   /* the picture's datatype runs here */
            NP_Output, 0, NP_Input, 0, NP_CloseOutput, FALSE,
            NP_CloseInput, FALSE, NP_CurrentDir, 0, TAG_DONE);
        if (proc)
        {
            PutMsg(&proc->pr_MsgPort, &st.msg);
            WaitPort(port);
            GetMsg(port);
            if (st.ok)
                result = d->Name;
        }
        DeleteMsgPort(port);
    }
    ReleaseSemaphore(&Base->screens);
    return result;
}

/* Ask the screen's process to close it (it will not while visitors
 * remain); TRUE when muiscreen.library had opened a screen of that name */
static BOOL L_ClosePubScreen(REG(a0, STRPTR name))
{
    char pname[sizeof(PROC_PREFIX) + PSD_MAXLEN_NAME];
    struct Task *t;
    int n = 0;

    if (!name)
        return FALSE;
    /* a longer name is cut by proc_name and would find another screen */
    while (name[n])
        if (++n >= PSD_MAXLEN_NAME)
            return FALSE;
    proc_name(pname, name);
    ObtainSemaphore(&Base->screens);
    Forbid();
    if ((t = FindTask(pname)))
        Signal(t, SIGBREAKF_CTRL_C);
    Permit();
    ReleaseSemaphore(&Base->screens);
    return t != NULL;
}

static ULONG L_Private96(void)
{
    return 0;
}

/* ---- library housekeeping ---- */

static struct Library *L_Open(REG(a6, struct MSBase *b))
{
    b->lib.lib_OpenCnt++;
    b->lib.lib_Flags &= ~LIBF_DELEXP;
    return &b->lib;
}

static BPTR L_Expunge(REG(a6, struct MSBase *b))
{
    BPTR seg;

    if (b->lib.lib_OpenCnt)
    {
        b->lib.lib_Flags |= LIBF_DELEXP;
        return 0;
    }
    seg = b->seglist;
    Remove(&b->lib.lib_Node);
    if (DataTypesBase)
        CloseLibrary(DataTypesBase);
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    CloseLibrary((struct Library *)DOSBase);
    FreeMem((UBYTE *)b - b->lib.lib_NegSize, b->lib.lib_NegSize + b->lib.lib_PosSize);
    return seg;
}

static BPTR L_Close(REG(a6, struct MSBase *b))
{
    if (--b->lib.lib_OpenCnt == 0 && (b->lib.lib_Flags & LIBF_DELEXP))
        return L_Expunge(b);
    return 0;
}

static ULONG L_Null(void)
{
    return 0;
}

static struct Library *L_Init(REG(d0, struct MSBase *b), REG(a0, BPTR seg), REG(a6, struct ExecBase *sys))
{
    SysBase = sys;
    b->seglist = seg;
    b->lib.lib_Node.ln_Type = NT_LIBRARY;
    b->lib.lib_Node.ln_Name = LIBNAME;
    b->lib.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    b->lib.lib_Version = VERSION;
    b->lib.lib_Revision = REVISION;
    b->lib.lib_IdString = (APTR)(VSTRING + 0);
    InitSemaphore(&b->screens);
    InitSemaphore(&b->clientsem);
    b->clients.mlh_Head = (struct MinNode *)&b->clients.mlh_Tail;
    b->clients.mlh_Tail = NULL;
    b->clients.mlh_TailPred = (struct MinNode *)&b->clients.mlh_Head;
    Base = b;
    DOSBase = (struct DosLibrary *)OpenLibrary("dos.library", 39);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    if (!DOSBase || !IntuitionBase || !GfxBase)
    {
        if (GfxBase) CloseLibrary((struct Library *)GfxBase);
        if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
        if (DOSBase) CloseLibrary((struct Library *)DOSBase);
        FreeMem((UBYTE *)b - b->lib.lib_NegSize, b->lib.lib_NegSize + b->lib.lib_PosSize);
        return NULL;
    }
    return &b->lib;
}

static const APTR functable[] = {
    (APTR)L_Open, (APTR)L_Close, (APTR)L_Expunge, (APTR)L_Null,
    (APTR)L_AllocPubScreenDesc, (APTR)L_FreePubScreenDesc,
    (APTR)L_OpenPubFile, (APTR)L_ClosePubFile, (APTR)L_ReadPubFile, (APTR)L_WritePubFile,
    (APTR)L_OpenPubScreen, (APTR)L_ClosePubScreen,
    (APTR)L_AddInfoClient, (APTR)L_RemInfoClient,
    (APTR)L_FromWorkbench, (APTR)L_Private96,
    (APTR)-1
};

static const ULONG inittab[] = {
    sizeof(struct MSBase), (ULONG)functable, 0, (ULONG)L_Init
};

const struct Resident romtag = {
    RTC_MATCHWORD, (struct Resident *)&romtag, (APTR)(&romtag + 1),
    RTF_AUTOINIT, VERSION, NT_LIBRARY, 0, LIBNAME, VSTRING "\r\n", (APTR)inittab
};
