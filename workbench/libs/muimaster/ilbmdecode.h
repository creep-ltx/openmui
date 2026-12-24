#ifndef _ZUNE_ILBMDECODE_H
#define _ZUNE_ILBMDECODE_H

/* A MUI brush OpenMUI read itself (ilbmdecode.c, in the picture module);
 * datatypescache.c draws it from these fields. */

struct ilbm_pic
{
    struct BitMap *bm;      /* in the screen's format */
    PLANEPTR mask;          /* NULL: no transparent pixels */
    UWORD w, h;
    UWORD pens[MPEN_COUNT]; /* the window's pens it was made for */
};

#endif /* _ZUNE_ILBMDECODE_H */
