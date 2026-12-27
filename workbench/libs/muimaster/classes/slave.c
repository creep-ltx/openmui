/* Slave.mui (MUI 4): methods of one object run on a process of their own,
 * and methods sent from that process run on the program's. Written from
 * MUI's documentation; tests/lean/slave18.c.
 *
 * Two queues: slave_queue, taken by the process at SIGBREAKF_CTRL_F, and
 * main_queue, one entry taken at every MUIM_Slave_Main, which the
 * application's method queue brings. What is left in them when the object
 * goes is given to MUIM_Slave_Error. */

#define MUIMASTER_YES_INLINE_STDARG

#include <string.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>

#include "mui.h"
#include "muimaster_intern.h"
#include "support.h"
#include "support_classes.h"

extern struct Library *MUIMasterBase;

/* to the Slave itself, through the application's queue */
#define MUIM_Slave_Main (MUIB_ZUNE | 0x00005100)

/* a method without MUIM_Slave_Dispatch: this many parameters are copied */
#define SLAVE_PARAMETERS 16

struct Slave_DATA
{
    Object *object;             /* MUIA_Slave_Object */
    struct IClass *class;       /* MUIA_Slave_Class or NULL */
    Object *app;                /* MUIA_Slave_Application, or the object's */
    struct MinList slave_queue;
    struct MinList main_queue;
};

struct SlaveMethod
{
    struct MinNode node;
    ULONG msg[1];
};

static IPTR slave_call(struct Slave_DATA *data, Msg msg)
{
    return data->class ? CoerceMethodA(data->class, data->object, msg)
        : DoMethodA(data->object, msg);
}

static struct SlaveMethod *slave_take(struct MinList *queue)
{
    struct SlaveMethod *m;

    Forbid();
    m = (struct SlaveMethod *)RemHead((struct List *)queue);
    Permit();
    return m;
}

static BOOL slave_dispatch(Object *obj, struct Slave_DATA *data, ULONG flags,
    LONG count, const ULONG *params)
{
    struct SlaveMethod *m;
    struct Task *task = NULL;
    BOOL done = FALSE;

    if (count < 1 || !(m = AllocVec(sizeof(*m) + (count - 1) * sizeof(ULONG),
            MEMF_PUBLIC)))
        return FALSE;
    CopyMem(params, m->msg, count * sizeof(ULONG));
    get(obj, MUIA_Process_Task, &task);
    if ((flags & MUIF_Slave_Delegate_ForceSlave) || FindTask(NULL) != task)
    {
        /* (asked again: the process may have ended) */
        Forbid();
        get(obj, MUIA_Process_Task, &task);
        if (task)
        {
            AddTail((struct List *)&data->slave_queue, (struct Node *)m);
            Signal(task, SIGBREAKF_CTRL_F);
            done = TRUE;
        }
        Permit();
    }
    else
    {
        if (!data->app)
            get(data->object, MUIA_ApplicationObject, &data->app);
        if (data->app)
        {
            Forbid();
            AddTail((struct List *)&data->main_queue, (struct Node *)m);
            Permit();
            done = DoMethod(data->app, MUIM_Application_PushMethod,
                (IPTR)obj, 1, MUIM_Slave_Main) != 0;
            if (!done)
            {
                Forbid();
                Remove((struct Node *)m);
                Permit();
            }
        }
    }
    if (!done)
        FreeVec(m);
    return done;
}

static IPTR Slave__OM_NEW(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct TagItem *tags = msg->ops_AttrList, *tag, pass[5];
    static const ULONG passed[] =
        { MUIA_Process_Name, MUIA_Process_StackSize, MUIA_Process_Priority };
    struct Slave_DATA *data;
    Object *object = (Object *)GetTagData(MUIA_Slave_Object, 0, tags);
    struct opSet ops = *msg;
    int i, n = 0;

    if (!object)
        return 0;
    /* Process's other attributes are ignored (documented); the process
     * starts when the data below is there */
    pass[n].ti_Tag = MUIA_Process_AutoLaunch;
    pass[n++].ti_Data = FALSE;
    for (i = 0; i < 3; i++)
        if ((tag = FindTagItem(passed[i], tags)))
            pass[n++] = *tag;
    pass[n].ti_Tag = TAG_DONE;
    ops.ops_AttrList = pass;
    if (!(obj = (Object *)DoSuperMethodA(cl, obj, (Msg)&ops)))
        return 0;

    data = INST_DATA(cl, obj);
    data->object = object;
    data->class = (struct IClass *)GetTagData(MUIA_Slave_Class, 0, tags);
    data->app = (Object *)GetTagData(MUIA_Slave_Application, 0, tags);
    if (!data->app)
        get(object, MUIA_ApplicationObject, &data->app);
    NewList((struct List *)&data->slave_queue);
    NewList((struct List *)&data->main_queue);
    if (!DoMethod(obj, MUIM_Process_Launch))
    {
        CoerceMethod(cl, obj, OM_DISPOSE);
        return 0;
    }
    return (IPTR)obj;
}

static void slave_fail(struct Slave_DATA *data, struct MinList *queue)
{
    struct SlaveMethod *m;

    while ((m = slave_take(queue)))
    {
        struct MUIP_Slave_Error error = { MUIM_Slave_Error, (Msg)m->msg };

        slave_call(data, (Msg)&error);
        FreeVec(m);
    }
}

static IPTR Slave__OM_DISPOSE(struct IClass *cl, Object *obj, Msg msg)
{
    struct Slave_DATA *data = INST_DATA(cl, obj);

    /* the process ends (MUIM_Slave_Cleanup), then nobody adds any more */
    DoMethod(obj, MUIM_Process_Kill, 0);
    if (data->app)
        DoMethod(data->app, MUIM_Application_UnpushMethod, (IPTR)obj, 0, 0);
    slave_fail(data, &data->slave_queue);
    slave_fail(data, &data->main_queue);
    return DoSuperMethodA(cl, obj, msg);
}

/* The process */
static IPTR Slave__MUIM_Process_Process(struct Slave_DATA *data,
    struct MUIP_Process_Process *msg)
{
    volatile ULONG *kill = msg->kill;
    ULONG setup = MUIM_Slave_Setup, cleanup = MUIM_Slave_Cleanup, mask, got;
    struct SlaveMethod *m;

    mask = slave_call(data, (Msg)&setup) & ~(SIGBREAKF_CTRL_C
        | SIGBREAKF_CTRL_D | SIGBREAKF_CTRL_E | SIGBREAKF_CTRL_F);
    for (;;)
    {
        while (!*kill && (m = slave_take(&data->slave_queue)))
        {
            slave_call(data, (Msg)m->msg);
            FreeVec(m);
        }
        if (*kill)
            break;
        got = Wait(mask | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_F) & mask;
        if (got && !*kill)
        {
            struct MUIP_Slave_SignalsReceived sm =
                { MUIM_Slave_SignalsReceived, got };

            slave_call(data, (Msg)&sm);
        }
    }
    slave_call(data, (Msg)&cleanup);
    return 0;
}

BOOPSI_DISPATCHER(IPTR, Slave_Dispatcher, cl, obj, msg)
{
    struct Slave_DATA *data;

    if (msg->MethodID == OM_NEW)
        return Slave__OM_NEW(cl, obj, (struct opSet *)msg);
    data = INST_DATA(cl, obj);
    switch (msg->MethodID)
    {
    case OM_DISPOSE:
        return Slave__OM_DISPOSE(cl, obj, msg);
    case MUIM_Process_Process:
        return Slave__MUIM_Process_Process(data, (APTR)msg);
    case MUIM_Slave_Dispatch:
        {
            struct MUIP_Slave_Dispatch *m = (APTR)msg;

            return slave_dispatch(obj, data, m->flags, m->count,
                (const ULONG *)(m + 1));
        }
    case MUIM_Slave_Main:
        {
            struct SlaveMethod *m = slave_take(&data->main_queue);

            if (m)
            {
                slave_call(data, (Msg)m->msg);
                FreeVec(m);
            }
            return 0;
        }
    case OM_SET:
    case OM_GET:
    case OM_ADDTAIL:
    case OM_REMOVE:
    case OM_NOTIFY:
    case OM_UPDATE:
    case OM_ADDMEMBER:
    case OM_REMMEMBER:
    case MUIM_Process_Kill:
    case MUIM_Process_Launch:
    case MUIM_Process_Signal:
    case MUIM_Semaphore_Attempt:
    case MUIM_Semaphore_AttemptShared:
    case MUIM_Semaphore_Obtain:
    case MUIM_Semaphore_ObtainShared:
    case MUIM_Semaphore_Release:
        return DoSuperMethodA(cl, obj, msg);
    }
    /* any other method is for the object */
    return slave_dispatch(obj, data, 0, 1 + SLAVE_PARAMETERS,
        (const ULONG *)msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Slave_desc =
{
    MUIC_Slave,
    MUIC_Process,
    sizeof(struct Slave_DATA),
    (void *) Slave_Dispatcher
};
