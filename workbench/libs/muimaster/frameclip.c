/*
    Copyright  2002-2026, The AROS Development Team.
    All rights reserved.
*/

/* The clip region of a rounded frame's inside: only MUI 4/5's
 * MUIM_CreateFrameClippingRegion (mui45.c) and the background under a
 * rounded frame (arearound.c) ask for it, so each of their modules
 * includes its own copy and the library has none. */
#include <proto/graphics.h>

/**
 * Create a clipping region for rounded frames
 * @param left Left coordinate of frame
 * @param top Top coordinate of frame
 * @param width Width of frame
 * @param height Height of frame
 * @param clipinfo Output Frame clipping information
 * @return Clipping region or NULL on error
 */
static __attribute__((noinline)) struct Region *
zune_frame_create_clip_region(int left, int top, int width,
        int height, UWORD border_radius)
{
    struct Region *region;
    struct Rectangle rect;

    if (width <= 0 || height <= 0)
        return NULL;

    /* For non-rounded frames, return full rectangular region */
    if (border_radius == 0) {
        region = NewRegion();
        if (region) {
            rect.MinX = left;
            rect.MinY = top;
            rect.MaxX = left + width - 1;
            rect.MaxY = top + height - 1;
            OrRectRegion(region, &rect);
        }
        return region;
    }

    /* Create clipping region for rounded corners */
    region = NewRegion();
    if (!region)
        return NULL;

    int radius = border_radius;

    /* Ensure radius doesn't exceed frame dimensions */
    if (radius * 2 > width)
        radius = width / 2;
    if (radius * 2 > height)
        radius = height / 2;

    /* Add main rectangular area (excluding corner areas): the bands
     * above and below the corners whenever there are corners (with the
     * radius at half the height the middle is empty, and without them the
     * inside was the corner pixels alone) */

    if (radius > 0) {
        /* Top rectangle (above corners) */
        rect.MinX = left + radius;
        rect.MinY = top;
        rect.MaxX = left + width - radius - 1;
        rect.MaxY = top + radius - 1;
        if (rect.MinX <= rect.MaxX && rect.MinY <= rect.MaxY)
            OrRectRegion(region, &rect);

        /* Bottom rectangle (below corners) */
        rect.MinY = top + height - radius;
        rect.MaxY = top + height - 1;
        if (rect.MinX <= rect.MaxX && rect.MinY <= rect.MaxY)
            OrRectRegion(region, &rect);
    }

    /* Middle rectangle (full width between corners) */
    rect.MinX = left;
    rect.MinY = top + radius;
    rect.MaxX = left + width - 1;
    rect.MaxY = top + height - radius - 1;
    if (rect.MinX <= rect.MaxX && rect.MinY <= rect.MaxY)
        OrRectRegion(region, &rect);

    /* The rounded corners: in each row the pixels inside the circle are
     * the ones from the first inside one to the corner's inner edge, so
     * one span per row and corner (it was one region call per pixel). */
    int x, y;
    /* Use a more conservative threshold to prevent background leaking */
    int threshold = (radius > 2) ? (radius - 2) * (radius - 2) : 1;

    for (y = 0; y < radius; y++) {
        int dy = radius - y - 1;

        for (x = 0; x < radius; x++) {
            int dx = radius - x - 1;
            if (dx * dx + dy * dy < threshold)
                break;
        }
        if (x == radius)
            continue;   /* no pixel of this row is inside */

        /* Top-left and top-right corners */
        rect.MinY = rect.MaxY = top + y;
        rect.MinX = left + x;
        rect.MaxX = left + radius - 1;
        OrRectRegion(region, &rect);
        rect.MinX = left + width - radius;
        rect.MaxX = left + width - x - 1;
        OrRectRegion(region, &rect);

        /* Bottom-left and bottom-right corners */
        rect.MinY = rect.MaxY = top + height - y - 1;
        OrRectRegion(region, &rect);
        rect.MinX = left + x;
        rect.MaxX = left + radius - 1;
        OrRectRegion(region, &rect);
    }

    return region;
}
