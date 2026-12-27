/*
    Copyright (C) 2002-2012, The AROS Development Team. All rights reserved.
*/

#ifndef _FLOATTEXT_PRIVATE_H_
#define _FLOATTEXT_PRIVATE_H_

#include <exec/types.h>
#include <utility/hooks.h>

struct Floattext_DATA
{
    STRPTR       text;
    BOOL         justify;
    BOOL         typesetting;
    BOOL         keepstyles;    /* MUIA_Floattext_KeepStyles */
    STRPTR       skipchars;
    ULONG        tabsize;
    ULONG        oldwidth;
    BOOL         quiet;         /* the program set MUIA_List_Quiet */
};

#endif /* _FLOATTEXT_PRIVATE_H_ */
