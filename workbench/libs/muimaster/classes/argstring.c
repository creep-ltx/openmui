/* Argstring.mui (MUI 4): a form made from a ReadArgs() template, one line
 * for each argument, and the arguments as one string. What MUI 5 (21.227)
 * makes of templates and strings: tests/lean/argstring18.c. */

#define MUIMASTER_YES_INLINE_STDARG

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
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

#define ARG_MAX 32              /* arguments of a template */

/* An argument: its name in the string is the last of the template's
 * (TO=AS/K: AS), its label the first */
struct Argument
{
    char *name;                 /* in names, NUL-terminated */
    Object *gadget;             /* a String, or a check mark (/S) */
    UBYTE number;               /* /N */
    UBYTE toggle;               /* /S */
    UBYTE multi;                /* /M */
};

struct Argstring_DATA
{
    Object *form;               /* the group with the lines */
    STRPTR template;            /* as given */
    STRPTR parse;               /* for ReadArgs(): without /A and /N, so that
                                 * a missing or wrong argument leaves the
                                 * others */
    STRPTR names;               /* the template cut into names */
    STRPTR contents;            /* the last answer of OM_GET */
    LONG count;
    struct Argument args[ARG_MAX];
};

/* The template into data->args (names, flags); FALSE: no memory */
static BOOL arg_template(struct Argstring_DATA *data, CONST_STRPTR template)
{
    STRPTR copy = StrDup(template), names = StrDup(template),
        parse = AllocVec(strlen(template) + 1, MEMF_ANY), out = parse;
    char *s;

    if (!copy || !names || !parse)
    {
        FreeVec(copy);
        FreeVec(names);
        FreeVec(parse);
        return FALSE;
    }
    FreeVec(data->template);
    FreeVec(data->names);
    FreeVec(data->parse);
    data->template = copy;
    data->names = names;
    data->parse = parse;
    data->count = 0;
    for (s = names; *s && data->count < ARG_MAX; data->count++)
    {
        struct Argument *arg = &data->args[data->count];
        char *end = strchr(s, ','), *flag;

        if (end)
            *end = 0;
        memset(arg, 0, sizeof(*arg));
        arg->name = s;
        if (out != parse)
            *out++ = ',';
        if ((flag = strchr(s, '/')))
            *flag++ = 0;
        strcpy(out, s);
        out += strlen(out);
        for (; flag && *flag; flag++)
        {
            UBYTE c = ToUpper(*flag);

            if (c == 'N')
                arg->number = TRUE;
            else if (c == 'S')
                arg->toggle = TRUE;
            else if (c == 'M')
                arg->multi = TRUE;
            if (c != '/' && c != 'N' && c != 'A')
            {
                *out++ = '/';
                *out++ = c;
            }
        }
        if (!end)
        {
            data->count++;
            break;
        }
        s = end + 1;
    }
    *out = 0;
    return TRUE;
}

/* The form of data->args; NULL: no memory */
static Object *arg_form(struct Argstring_DATA *data)
{
    Object *form = MUI_NewObject(MUIC_Group, MUIA_Group_Columns, 2, TAG_DONE);
    LONG i;

    for (i = 0; form && i < data->count; i++)
    {
        struct Argument *arg = &data->args[i];
        char label[64], *last;
        Object *text, *line;

        last = strrchr(arg->name, '=');
        strlcpy(label, arg->name, sizeof(label) - 1);
        if (strchr(label, '='))
            *strchr(label, '=') = 0;
        strcat(label, ":");
        if (last)
            arg->name = last + 1;

        text = MUI_MakeObject(MUIO_Label, (IPTR)label, MUIO_Label_DoubleFrame);
        if (arg->toggle)
        {
            arg->gadget = MUI_MakeObject(MUIO_Checkmark, (IPTR)NULL);
            line = MUI_NewObject(MUIC_Group, MUIA_Group_Horiz, TRUE,
                MUIA_Group_Child, (IPTR)arg->gadget, MUIA_Group_Child,
                (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE), TAG_DONE);
        }
        else
            line = arg->gadget = MUI_NewObject(MUIC_String,
                MUIA_Frame, MUIV_Frame_String, MUIA_CycleChain, 1,
                MUIA_String_MaxLen, 256,
                arg->number ? MUIA_String_Accept : TAG_IGNORE,
                (IPTR)"-0123456789", TAG_DONE);
        if (text && line)
        {
            DoMethod(form, OM_ADDMEMBER, (IPTR)text);
            DoMethod(form, OM_ADDMEMBER, (IPTR)line);
        }
        else
        {
            MUI_DisposeObject(text);
            MUI_DisposeObject(line);
            MUI_DisposeObject(form);
            form = NULL;
        }
    }
    return form;
}

/* An argument string into the form: what it does not give is emptied */
static void arg_fill(struct Argstring_DATA *data, CONST_STRPTR contents)
{
    IPTR values[ARG_MAX];
    struct RDArgs *rda, *done = NULL;
    STRPTR line;
    LONG i, length;

    if (!contents)
        contents = "";
    length = strlen(contents);
    memset(values, 0, sizeof(values));
    rda = AllocDosObject(DOS_RDARGS, NULL);
    if ((line = AllocVec(length + 2, MEMF_ANY)) && rda)
    {
        strcpy(line, contents);
        strcpy(line + length, "\n");
        rda->RDA_Source.CS_Buffer = line;
        rda->RDA_Source.CS_Length = length + 1;
        rda->RDA_Flags |= RDAF_NOPROMPT;
        done = ReadArgs(data->parse, (LONG *)values, rda);
    }
    for (i = 0; i < data->count; i++)
    {
        struct Argument *arg = &data->args[i];
        IPTR value = done ? values[i] : 0;

        if (arg->toggle)
            set(arg->gadget, MUIA_Selected, value != 0);
        else if (arg->multi && value)
        {
            STRPTR *part = (STRPTR *)value;
            char all[256];

            for (all[0] = 0; *part; part++)
            {
                if (all[0])
                    strlcat(all, " ", sizeof(all));
                strlcat(all, *part, sizeof(all));
            }
            set(arg->gadget, MUIA_String_Contents, all);
        }
        else
            set(arg->gadget, MUIA_String_Contents, value ? value : (IPTR)"");
    }
    if (done)
        FreeArgs(done);
    if (rda)
        FreeDosObject(DOS_RDARGS, rda);
    FreeVec(line);
}

/* The form as an argument string: every argument as NAME="text" or
 * NAME=number, a switch as its name when it is on. With a NULL out the
 * length alone. */
static LONG arg_string(struct Argstring_DATA *data, char *out)
{
    LONG i, length = 0;

#define PUT(c) do { if (out) out[length] = (c); length++; } while (0)
    for (i = 0; i < data->count; i++)
    {
        struct Argument *arg = &data->args[i];
        IPTR value = 0;
        CONST_STRPTR s;

        get(arg->gadget, arg->toggle ? MUIA_Selected
            : MUIA_String_Contents, &value);
        if (arg->toggle && !value)
            continue;
        if (length)
            PUT(' ');
        for (s = arg->name; *s; s++)
            PUT(*s);
        if (arg->toggle)
            continue;
        PUT('=');
        s = value ? (CONST_STRPTR)value : (CONST_STRPTR)"";
        if (arg->number)
        {
            LONG n = 0;
            char digits[14];

            StrToLong(s, &n);
            snprintf(digits, sizeof(digits), "%ld", (long)n);
            for (s = digits; *s; s++)
                PUT(*s);
            continue;
        }
        PUT('"');
        for (; *s; s++)
        {
            if (*s == '"' || *s == '*')
                PUT('*');       /* as ReadItem() takes it back */
            PUT(*s);
        }
        PUT('"');
    }
    PUT(0);
#undef PUT
    return length;
}

static IPTR Argstring__OM_NEW(struct IClass *cl, Object *obj,
    struct opSet *msg)
{
    struct Argstring_DATA *data;
    CONST_STRPTR contents;

    if (!(obj = (Object *)DoSuperMethodA(cl, obj, (Msg)msg)))
        return 0;
    data = INST_DATA(cl, obj);
    if (!arg_template(data, (CONST_STRPTR)GetTagData(MUIA_Argstring_Template,
            (IPTR)"", msg->ops_AttrList)) || !(data->form = arg_form(data)))
    {
        CoerceMethod(cl, obj, OM_DISPOSE);
        return 0;
    }
    DoMethod(obj, OM_ADDMEMBER, (IPTR)data->form);
    contents = (CONST_STRPTR)GetTagData(MUIA_Argstring_Contents, 0,
        msg->ops_AttrList);
    if (contents)
        arg_fill(data, contents);
    return (IPTR)obj;
}

static IPTR Argstring__OM_SET(struct IClass *cl, Object *obj,
    struct opSet *msg)
{
    struct Argstring_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tag = FindTagItem(MUIA_Argstring_Template,
        msg->ops_AttrList);

    if (tag && tag->ti_Data && arg_template(data, (CONST_STRPTR)tag->ti_Data))
    {
        Object *form = arg_form(data);

        if (!form)
            data->count = 0;
        DoMethod(obj, MUIM_Group_InitChange);
        if (data->form)
        {
            DoMethod(obj, OM_REMMEMBER, (IPTR)data->form);
            MUI_DisposeObject(data->form);
        }
        if ((data->form = form))
            DoMethod(obj, OM_ADDMEMBER, (IPTR)form);
        DoMethod(obj, MUIM_Group_ExitChange);
    }
    if ((tag = FindTagItem(MUIA_Argstring_Contents, msg->ops_AttrList)))
        arg_fill(data, (CONST_STRPTR)tag->ti_Data);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

static IPTR Argstring__OM_GET(struct IClass *cl, Object *obj,
    struct opGet *msg)
{
    struct Argstring_DATA *data = INST_DATA(cl, obj);

    switch (msg->opg_AttrID)
    {
    case MUIA_Argstring_Contents:
        FreeVec(data->contents);
        if ((data->contents = AllocVec(arg_string(data, NULL), MEMF_ANY)))
            arg_string(data, data->contents);
        *msg->opg_Storage = (IPTR)data->contents;
        return TRUE;
    case MUIA_Argstring_Template:
        *msg->opg_Storage = (IPTR)data->template;
        return TRUE;
    }
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

static IPTR Argstring__OM_DISPOSE(struct IClass *cl, Object *obj, Msg msg)
{
    struct Argstring_DATA *data = INST_DATA(cl, obj);

    FreeVec(data->template);
    FreeVec(data->names);
    FreeVec(data->parse);
    FreeVec(data->contents);
    return DoSuperMethodA(cl, obj, msg);
}

BOOPSI_DISPATCHER(IPTR, Argstring_Dispatcher, cl, obj, msg)
{
    switch (msg->MethodID)
    {
    case OM_NEW:
        return Argstring__OM_NEW(cl, obj, (struct opSet *)msg);
    case OM_SET:
        return Argstring__OM_SET(cl, obj, (struct opSet *)msg);
    case OM_GET:
        return Argstring__OM_GET(cl, obj, (struct opGet *)msg);
    case OM_DISPOSE:
        return Argstring__OM_DISPOSE(cl, obj, msg);
    }
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Argstring_desc =
{
    MUIC_Argstring,
    MUIC_Group,
    sizeof(struct Argstring_DATA),
    (void *) Argstring_Dispatcher
};
