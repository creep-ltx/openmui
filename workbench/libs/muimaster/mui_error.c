/*
    Copyright (C) 2002-2026, The AROS Development Team. All rights reserved.
*/

#include <proto/exec.h>
#include <proto/muimaster.h>
#include "muimaster_intern.h"

static struct Task *last_task;
static LONG last_error;

void zune_set_error(LONG error)
{
    Forbid();
    last_task = FindTask(NULL);
    last_error = error;
    Permit();
}

/*****************************************************************************

    NAME */
        AROS_LH0(LONG, MUI_Error,

/*  SYNOPSIS */

/*  LOCATION */
        struct Library *, MUIMasterBase, 11, MUIMaster)

/*  FUNCTION
        Tell why the calling task's last object could not be made, and
        forget it. MUI 3.8 and MUI 5 always return 0 here, so a program
        that shows the number shows "error 0" there.

    INPUTS
        None.

    RESULT
        MUIE_OK (0)            nothing known
        MUIE_OutOfMemory (1)   an object was not made and memory is low
        MUIE_MissingLibrary (4) a class was not found
        MUIE_SingleTask (6)    the application runs already
        or the number given to MUI_SetError().

    NOTES
        Only useful after a call failed: a program that did without a
        missing class finds 4 here too.

    SEE ALSO
        MUI_SetError(), dos.library/IoErr()

*****************************************************************************/
{
    AROS_LIBFUNC_INIT

    LONG error = 0;

    Forbid();
    if (last_task == FindTask(NULL))
    {
        error = last_error;
        last_task = NULL;
    }
    Permit();
    return error;

    AROS_LIBFUNC_EXIT

} /* MUIA_Error */
