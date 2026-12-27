#ifndef GUIGFX_MCC_H
#define GUIGFX_MCC_H
/*
    Guigfx.mcc for OpenMUI: a picture from a file, a bitmap or an Intuition
    image, scaled and in the screen's colours. Names and values are the ones of
    the public Guigfx_mcc.h.
*/
#ifndef GRAPHICS_GFX_H
#include <graphics/gfx.h>
#endif

#define MUIC_Guigfx "Guigfx.mcc"
#define GuigfxObject MUI_NewObject(MUIC_Guigfx

#define NEWIMAGE_TAGBASE 0xfec20000UL

#define MUIA_Guigfx_Picture          (NEWIMAGE_TAGBASE + 0) /* [ISG] a guigfx.library picture: kept, not shown */
#define MUIA_Guigfx_FileName         (NEWIMAGE_TAGBASE + 1) /* [ISG] STRPTR, copied */
#define MUIA_Guigfx_BitmapInfo       (NEWIMAGE_TAGBASE + 2) /* [IS.] struct MUIP_Guigfx_BitMapInfo * */
#define MUIA_Guigfx_ImageInfo        (NEWIMAGE_TAGBASE + 3) /* [IS.] struct MUIP_Guigfx_ImageInfo * */
#define MUIA_Guigfx_Transparency     (NEWIMAGE_TAGBASE + 4) /* [ISG] NITRF_... */
#define MUIA_Guigfx_TransparentColor (NEWIMAGE_TAGBASE + 5) /* [ISG] 0x00rrggbb */
#define MUIA_Guigfx_Quality          (NEWIMAGE_TAGBASE + 6) /* [ISG] MUIV_Guigfx_Quality_... */
#define MUIA_Guigfx_ScaleMode        (NEWIMAGE_TAGBASE + 7) /* [ISG] NISMF_... */
#define MUIA_Guigfx_ShowRect         (NEWIMAGE_TAGBASE + 8) /* [ISG] struct Rect32 * */

#define MUIV_Guigfx_Quality_Low    0
#define MUIV_Guigfx_Quality_Medium 1
#define MUIV_Guigfx_Quality_High   2
#define MUIV_Guigfx_Quality_Best   3

#define NISMB_SCALEUP            0
#define NISMB_SCALEDOWN          1
#define NISMB_KEEPASPECT_PICTURE 2
#define NISMB_KEEPASPECT_SCREEN  3
#define NISMF_NONE               0
#define NISMF_SCALEUP            (1 << NISMB_SCALEUP)
#define NISMF_SCALEDOWN          (1 << NISMB_SCALEDOWN)
#define NISMF_KEEPASPECT_PICTURE (1 << NISMB_KEEPASPECT_PICTURE)
#define NISMF_KEEPASPECT_SCREEN  (1 << NISMB_KEEPASPECT_SCREEN)
#define NISMF_SCALEFREE          (NISMF_SCALEUP | NISMF_SCALEDOWN)
#define NISMF_KEEPASPECT         (NISMF_KEEPASPECT_PICTURE | NISMF_KEEPASPECT_SCREEN)
#define NISMF_SCALEMASK          0x0f

#define NITRB_MASK 0
#define NITRB_RGB  1
#define NITRF_MASK (1 << NITRB_MASK)
#define NITRF_RGB  (1 << NITRB_RGB)

#define NEWIMAGE_BITMAPINFO_VERSION 1
struct MUIP_Guigfx_BitMapInfo
{
    UWORD Version;
    UWORD pad;
    struct BitMap *Bitmap;
    ULONG *ColorTable;      /* 32-bit red, green, blue triplets, or MUIV_Guigfx_...Palette */
    PLANEPTR Mask;
    UWORD AspectX, AspectY;
};

#define NEWIMAGE_IMAGEINFO_VERSION 1
struct MUIP_Guigfx_ImageInfo
{
    UWORD Version;
    UWORD pad;
    struct Image *Image;
    ULONG *ColorTable;
};

#define MUIV_Guigfx_WBPalette      (-1)
#define MUIV_Guigfx_GreyPalette    (-3)
#define MUIV_Guigfx_CurrentPalette (-5)

#endif /* GUIGFX_MCC_H */
