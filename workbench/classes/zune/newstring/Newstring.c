/*
    Newstring.mcc for OpenMUI: a String for numbers or with a program's own
    edit hook and word separators (Ruediger Sopp's and Mikolaj Calusinski's).

    Written from the class's public documentation. Only a program that asks for
    it opens this file. Nearly all of it is an edit hook of the String, which
    knows MUIA_Newstring_StartPos itself.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <exec/memory.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/sghooks.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include <string.h>

#include "Newstring_mcc.h"

struct Newstring_DATA
{
    struct Hook hook;
    struct Hook *user;      /* the program's, or a MUIV_Newstring_EditHook_ */
    char *separators;       /* our copy or NULL: the String's own words */
};

static BOOL is_digit(char c)
{
    return c >= '0' && c <= '9';
}

/* a number, or the beginning of one */
static BOOL is_number(const char *s, BOOL real)
{
    if (*s == '-' || *s == '+') s++;
    while (is_digit(*s)) s++;
    if (real && *s == '.')
    {
        s++;
        while (is_digit(*s)) s++;
    }
    if (real && (*s == 'e' || *s == 'E'))
    {
        s++;
        if (*s == '-' || *s == '+') s++;
        while (is_digit(*s)) s++;
    }
    return !*s;
}

static ULONG edit(struct Hook *hook, struct SGWork *sgw, ULONG *command)
{
    struct Newstring_DATA *data = (struct Newstring_DATA *)hook;
    LONG kind = (LONG)data->user, pos;
    const char *text = (const char *)sgw->WorkBuffer, *sep = data->separators;
    UWORD qual = sgw->IEvent->ie_Qualifier, code = sgw->IEvent->ie_Code;

    if (*command == SGH_KEY && sep && (qual & IEQUALIFIER_CONTROL)
        && !(qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) && (code == 0x4e || code == 0x4f))
    {
        pos = sgw->StringInfo->BufferPos;
        if (code == 0x4e)
        {
            /* to the beginning of the next word */
            while (text[pos] && !strchr(sep, text[pos])) pos++;
            while (text[pos] && strchr(sep, text[pos])) pos++;
        }
        else
        {
            while (pos > 0 && strchr(sep, text[pos - 1])) pos--;
            while (pos > 0 && !strchr(sep, text[pos - 1])) pos--;
        }
        sgw->BufferPos = pos;
    }
    if (kind == MUIV_Newstring_EditHook_Integer || kind == MUIV_Newstring_EditHook_Float)
    {
        /* what is typed or pasted into a number leaves a number; one the
         * program has set to something else can still be corrected */
        BOOL real = kind == MUIV_Newstring_EditHook_Float;
        if (!is_number(text, real) && is_number((const char *)sgw->PrevBuffer, real))
            sgw->Actions = (sgw->Actions & ~SGA_USE) | SGA_BEEP;
    }
    else if (kind)
        return CallHookPkt(data->user, sgw, command);
    return *command == SGH_KEY || *command == SGH_CLICK;
}

static void set_separators(struct Newstring_DATA *data, const char *s)
{
    char *copy = NULL;

    if (s && !(copy = AllocVec(strlen(s) + 1, MEMF_ANY))) return;
    if (copy) strcpy(copy, s);
    FreeVec(data->separators);
    data->separators = copy;
}

/* the String gets our hook only when there is something for it to do */
static void use_hook(Class *cl, Object *obj, struct Newstring_DATA *data)
{
    if (data->user || data->separators)
        SetSuperAttrs(cl, obj, MUIA_String_EditHook, (IPTR)&data->hook, TAG_DONE);
}

IPTR Newstring__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct Newstring_DATA *data;

    if (!(obj = (Object *)DoSuperMethodA(cl, obj, (Msg)msg))) return 0;
    data = INST_DATA(cl, obj);
    data->hook.h_Entry = (HOOKFUNC)HookEntry;
    data->hook.h_SubEntry = (HOOKFUNC)edit;
    data->user = (struct Hook *)GetTagData(MUIA_Newstring_EditHook, 0, msg->ops_AttrList);
    set_separators(data, (const char *)GetTagData(MUIA_Newstring_WordSeparators, 0, msg->ops_AttrList));
    use_hook(cl, obj, data);
    return (IPTR)obj;
}

IPTR Newstring__OM_DISPOSE(Class *cl, Object *obj, Msg msg)
{
    struct Newstring_DATA *data = INST_DATA(cl, obj);

    set_separators(data, NULL);
    return DoSuperMethodA(cl, obj, msg);
}

IPTR Newstring__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct Newstring_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tags = msg->ops_AttrList, *tag;

    while ((tag = NextTagItem(&tags)))
        if (tag->ti_Tag == MUIA_Newstring_WordSeparators)
        {
            set_separators(data, (const char *)tag->ti_Data);
            use_hook(cl, obj, data);
        }
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Newstring__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct Newstring_DATA *data = INST_DATA(cl, obj);
    IPTR v = 0;

    switch (msg->opg_AttrID)
    {
    case MUIA_Newstring_WordSeparators: v = (IPTR)data->separators; break;
    case MUIA_Newstring_Version: v = (IPTR)"16.17"; break;
    case MUIA_Newstring_Copyright: v = (IPTR)"(c) 2026 OpenMUI"; break;
    default: return DoSuperMethodA(cl, obj, (Msg)msg);
    }
    *msg->opg_Storage = v;
    return TRUE;
}
