#ifndef _GRAPH_INTERN_H_
#define _GRAPH_INTERN_H_

#include <exec/types.h>
#include <exec/lists.h>
#include <libraries/mui.h>

/* One curve. A program holds its address as the "source handle". */
struct Graph_Source
{
    struct MinNode  node;
    struct Hook    *read;
    const ULONG    *rgb[2];     /* line, area: three 32 bit values each */
    LONG            own[2];     /* the program's own pens, or -1 */
    LONG            pen[2];     /* pens obtained from rgb[], or -1 */
    ULONG          *values;     /* data->room of them, oldest first */
};

struct Graph_DATA
{
    struct MUI_InputHandlerNode ihn;
    struct MinList  sources;
    STRPTR          text;
    ULONG           sourcecount;
    ULONG           entries;        /* MUIA_Graph_EntryCount, 0 = from the period */
    ULONG           room;           /* values each source has room for */
    ULONG           used;           /* values each source has */
    ULONG           valmax, valstep;
    ULONG           permax, perstep;
    ULONG           interval;
    ULONG           elapsed;        /* ms, modulo perstep: moves the grid */
    LONG            back, axis, grid;
    BOOL            periodic, setup, shown, timer, manual, aggregate;
};

#endif /* _GRAPH_INTERN_H_ */
