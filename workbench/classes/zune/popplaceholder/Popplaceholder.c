/*
    Popplaceholder.mcc for OpenMUI: a string with a popup list of the
    placeholders it understands (SimpleMail, AmIRC, CManager).

    Written from the class's public documentation, made of the library's own
    String, Popobject, Popasl and List. Only a program that asks for it opens
    this file. Differences: the string is always a String.mui (Avoid has
    nothing to avoid), and the DoCut/DoCopy/DoPaste/DoClear methods are not
    there (the string has its own menu and keys).
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <libraries/asl.h>

#include <proto/exec.h>
#include <proto/alib.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include <string.h>

#include "Popplaceholder_mcc.h"

/* private: a double click in the list; the string's contents changed */
#define MUIM_Popph_Pick     0x898f0081UL
#define MUIM_Popph_Changed  0x898f0082UL

/* String.mui's (BetterString's) insertion at the cursor */
#ifndef MUIM_String_Insert
#define MUIM_String_Insert  0xad001002UL
#endif
#define INSERT_START        0UL
#define INSERT_END          0xfffffffeUL
#define INSERT_CURSOR       0xffffffffUL

/* an entry copied for MUIA_Popph_CopyEntries. The entries of before it was
 * switched on are the program's own strings, so List's string hooks, which
 * free every entry, will not do. */
struct Copy
{
    struct Copy *next;
    char text[1];
};

struct Popplaceholder_DATA
{
    Object *string, *button, *aslbutton, *pop, *asl, *list;
    struct Hook display, construct;
    struct Copy *copies;
    UBYTE separator;
    BOOL single, copy, replace, autoclose, cycle;
    BOOL setting;                           /* a set from outside, not typed */
    ULONG insertmode;
    char *title;                            /* our copy (AllocVec) or NULL */
    char key[POPPH_MAX_KEY_LEN + 1];        /* the row being drawn */
    char titlekey[POPPH_MAX_KEY_LEN + 1];
};

/* the part before the separator, at most a key's length; the rest or NULL */
static CONST_STRPTR split(struct Popplaceholder_DATA *data, CONST_STRPTR entry, char *key)
{
    ULONG n = 0;
    while (*entry && *entry != data->separator)
    {
        if (n < POPPH_MAX_KEY_LEN) key[n++] = *entry;
        entry++;
    }
    key[n] = 0;
    return *entry ? entry + 1 : NULL;
}

HOOKPROTO(PopphDisplay, LONG, char **array, CONST_STRPTR entry)
{
    struct Popplaceholder_DATA *data = hook->h_Data;
    CONST_STRPTR rest;
    if (!entry) entry = data->title ? data->title : "";
    /* the title's text apart from a row's: the list may keep both */
    array[0] = entry == (CONST_STRPTR)data->title ? data->titlekey : data->key;
    rest = split(data, entry, array[0]);
    if (!data->single) array[1] = rest ? (char *)rest : "";
    return 0;
}
MakeStaticHook(PopphDisplayHook, PopphDisplay);

HOOKPROTO(PopphConstruct, APTR, APTR pool, CONST_STRPTR entry)
{
    struct Popplaceholder_DATA *data = hook->h_Data;
    struct Copy *copy;
    if (!data->copy || !entry) return (APTR)entry;
    if (!(copy = AllocVec(sizeof(*copy) + strlen(entry), MEMF_ANY))) return NULL;
    strcpy(copy->text, entry);
    copy->next = data->copies;
    data->copies = copy;
    return copy->text;
}
MakeStaticHook(PopphConstructHook, PopphConstruct);

static void free_copies(struct Popplaceholder_DATA *data)
{
    struct Copy *copy;
    while ((copy = data->copies))
    {
        data->copies = copy->next;
        FreeVec(copy);
    }
}

static void set_title(struct Popplaceholder_DATA *data, CONST_STRPTR title)
{
    if (data->title) FreeVec(data->title);
    data->title = NULL;
    if (title && (data->title = AllocVec(strlen(title) + 1, MEMF_ANY)))
        strcpy(data->title, title);
}

/* the program's tags for the string or the file requester: a copy with the
 * others ignored (FreeTagItems) */
static struct TagItem *part_tags(struct TagItem *tags, BOOL asl)
{
    static const ULONG string_tags[] = {MUIA_String_Accept, MUIA_String_Reject,
        MUIA_String_AdvanceOnCR, MUIA_String_Contents, MUIA_String_Format,
        MUIA_String_Integer, MUIA_String_Secret, MUIA_String_AttachedList,
        MUIA_String_EditHook, MUIA_String_LonelyEditHook, MUIA_ObjectID, TAG_DONE};
    struct TagItem *copy = CloneTagItems(tags), *state = copy, *tag;
    while ((tag = NextTagItem(&state)))
    {
        if (asl ? (tag->ti_Tag & 0xffff0000UL) != ASL_TB
                  && tag->ti_Tag != MUIA_Popasl_StartHook && tag->ti_Tag != MUIA_Popasl_StopHook
                : !TagInArray(tag->ti_Tag, (Tag *)string_tags))
            tag->ti_Tag = TAG_IGNORE;
    }
    return copy;
}

/* the list's own part of a set or a new object; *tag's answer */
static void list_attr(struct Popplaceholder_DATA *data, struct TagItem *tag)
{
    switch (tag->ti_Tag)
    {
    case MUIA_Popph_Array:
        if (tag->ti_Data)
            DoMethod(data->list, MUIM_List_Insert, tag->ti_Data, -1, MUIV_List_Insert_Bottom);
        break;
    case MUIA_Popph_Separator:
        data->separator = tag->ti_Data;
        break;
    case MUIA_Popph_CopyEntries:
        data->copy = tag->ti_Data != 0;
        break;
    case MUIA_Popph_SingleColumn:
        data->single = tag->ti_Data != 0;
        set(data->list, MUIA_List_Format, data->single ? (IPTR)"" : (IPTR)"BAR,");
        break;
    case MUIA_Popph_Title:
        set_title(data, (CONST_STRPTR)tag->ti_Data);
        set(data->list, MUIA_List_Title, data->title != NULL);
        break;
    case MUIA_Popph_ReplaceMode:
        data->replace = tag->ti_Data != 0;
        break;
    case MUIA_Popph_AutoClose:
        data->autoclose = tag->ti_Data != 0;
        break;
    case MUIA_Popph_InsertMode:
        data->insertmode |= tag->ti_Data;
        break;
    case MUIA_Popph_StringKey:
        set(data->string, MUIA_ControlChar, tag->ti_Data);
        break;
    case MUIA_Popph_PopbuttonKey:
        set(data->button, MUIA_ControlChar, tag->ti_Data);
        break;
    case MUIA_Popph_PopCycleChain:
        data->cycle = tag->ti_Data != 0;
        set(data->button, MUIA_CycleChain, data->cycle);
        if (data->aslbutton) set(data->aslbutton, MUIA_CycleChain, data->cycle);
        break;
    case MUIA_Popph_Contents:
        data->setting = TRUE;
        set(data->string, MUIA_String_Contents, tag->ti_Data);
        data->setting = FALSE;
        break;
    }
}

/* put the entry's key into the string; "mode" the InsertMode bits of the way
 * it came (DD's; DC's shifted down) */
static void put_key(Object *obj, struct Popplaceholder_DATA *data, CONST_STRPTR entry, ULONG mode)
{
    char key[POPPH_MAX_KEY_LEN + 1];
    if (!entry) return;
    split(data, entry, key);
    if (data->replace)
        set(data->string, MUIA_String_Contents, (IPTR)key);
    else
    {
        DoMethod(data->string, MUIM_String_Insert, (IPTR)key,
            mode & MUIV_Popph_InsertMode_DD_Prepend ? INSERT_START :
            mode & MUIV_Popph_InsertMode_DD_Append ? INSERT_END : INSERT_CURSOR);
        DoMethod(obj, MUIM_Popph_Changed);      /* Insert tells nobody */
    }
}

static CONST_STRPTR active_entry(struct Popplaceholder_DATA *data)
{
    CONST_STRPTR entry = NULL;
    DoMethod(data->list, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (IPTR)&entry);
    return entry;
}

static BOOL build(Object *obj, struct Popplaceholder_DATA *data, struct TagItem *tags)
{
    BOOL asl = GetTagData(MUIA_Popph_PopAsl, FALSE, tags) != 0;
    struct TagItem *part;
    Object *listview, *inner;

    InitHook(&data->display, PopphDisplayHook, data);
    InitHook(&data->construct, PopphConstructHook, data);
    if (!(part = part_tags(tags, FALSE))) return FALSE;
    data->string = MUI_NewObject(MUIC_String, MUIA_Frame, MUIV_Frame_String,
        MUIA_CycleChain, TRUE,
        MUIA_String_MaxLen, GetTagData(MUIA_Popph_StringMaxLen,
            asl ? POPPH_MAX_STRING_LEN * 2 : POPPH_MAX_STRING_LEN, tags),
        TAG_MORE, (IPTR)part);
    FreeTagItems(part);
    data->button = MUI_MakeObject(MUIO_PopButton, MUII_PopUp);
    data->list = MUI_NewObject(MUIC_List, MUIA_Frame, MUIV_Frame_InputList,
        MUIA_List_Format, (IPTR)"BAR,", MUIA_List_DisplayHook, (IPTR)&data->display,
        MUIA_List_ConstructHook, (IPTR)&data->construct,
        TAG_DONE);
    listview = data->list ? MUI_NewObject(MUIC_Listview, MUIA_Listview_List, (IPTR)data->list,
        MUIA_Listview_DragType, MUIV_Listview_DragType_Immediate, TAG_DONE) : NULL;
    inner = data->string;
    if (asl && inner && (part = part_tags(tags, TRUE)))
    {
        data->aslbutton = MUI_MakeObject(MUIO_PopButton, MUII_PopFile);
        inner = data->asl = MUI_NewObject(MUIC_Popasl, MUIA_Popstring_String, (IPTR)data->string,
            MUIA_Popstring_Button, (IPTR)data->aslbutton,
            MUIA_Popasl_Type, GetTagData(MUIA_Popph_AslType, ASL_FileRequest, tags),
            TAG_MORE, (IPTR)part);
        FreeTagItems(part);
    }
    /* a part that is missing makes the object fail and dispose the others */
    data->pop = MUI_NewObject(MUIC_Popobject, MUIA_Popstring_String, (IPTR)inner,
        MUIA_Popstring_Button, (IPTR)data->button, MUIA_Popobject_Object, (IPTR)listview,
        TAG_DONE);
    if (!data->pop) return FALSE;
    DoMethod(obj, OM_ADDMEMBER, (IPTR)data->pop);
    if (!data->string || !data->button || !listview) return FALSE;

    set(data->button, MUIA_CycleChain, TRUE);
    if (data->aslbutton) set(data->aslbutton, MUIA_CycleChain, TRUE);
    DoMethod(listview, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE,
        (IPTR)obj, 1, MUIM_Popph_Pick);
    DoMethod(data->string, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
        (IPTR)obj, 1, MUIM_Popph_Changed);
    return TRUE;
}

/*** Methods ****************************************************************/
IPTR Popplaceholder__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct TagItem *tags = msg->ops_AttrList, *tag;
    struct Popplaceholder_DATA *data;

    obj = (Object *)DoSuperNewTags(cl, obj, NULL, MUIA_Group_Horiz, TRUE,
        MUIA_Dropable, TRUE, TAG_MORE, (IPTR)tags);
    if (!obj) return 0;
    data = INST_DATA(cl, obj);
    data->separator = '|';
    data->autoclose = data->cycle = TRUE;
    if (!build(obj, data, tags))
    {
        CoerceMethod(cl, obj, OM_DISPOSE);
        return 0;
    }
    /* before the entries, whatever the order: how they are kept and read */
    if ((tag = FindTagItem(MUIA_Popph_CopyEntries, tags))) list_attr(data, tag);
    if ((tag = FindTagItem(MUIA_Popph_Separator, tags))) list_attr(data, tag);
    while ((tag = NextTagItem(&tags)))
        list_attr(data, tag);
    return (IPTR)obj;
}

IPTR Popplaceholder__OM_DISPOSE(Class *cl, Object *obj, Msg msg)
{
    struct Popplaceholder_DATA *data = INST_DATA(cl, obj);
    set_title(data, NULL);
    free_copies(data);
    return DoSuperMethodA(cl, obj, msg);
}

IPTR Popplaceholder__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct Popplaceholder_DATA *data = INST_DATA(cl, obj);
    struct TagItem *tags = msg->ops_AttrList, *tag;
    while ((tag = NextTagItem(&tags)))
        list_attr(data, tag);
    return DoSuperMethodA(cl, obj, (Msg)msg);
}

IPTR Popplaceholder__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct Popplaceholder_DATA *data = INST_DATA(cl, obj);
    IPTR value;
    switch (msg->opg_AttrID)
    {
    case MUIA_Popph_Contents:     return get(data->string, MUIA_String_Contents, msg->opg_Storage);
    case MUIA_Popph_StringMaxLen: return get(data->string, MUIA_String_MaxLen, msg->opg_Storage);
    case MUIA_Popph_AslActive:
        if (data->asl) return get(data->asl, MUIA_Popasl_Active, msg->opg_Storage);
        value = FALSE; break;
    case MUIA_Popph_Separator:    value = data->separator; break;
    case MUIA_Popph_CopyEntries:  value = data->copy; break;
    case MUIA_Popph_StringType:   value = MUIV_Popph_StringType_String; break;
    case MUIA_Popph_ReplaceMode:  value = data->replace; break;
    case MUIA_Popph_StringObject: value = (IPTR)data->string; break;
    case MUIA_Popph_ListObject:   value = (IPTR)data->list; break;
    case MUIA_Popph_PopCycleChain: value = data->cycle; break;
    case MUIA_Popph_SingleColumn: value = data->single; break;
    case MUIA_Popph_AutoClose:    value = data->autoclose; break;
    case MUIA_Popph_InsertMode:   value = data->insertmode; break;
    default: return DoSuperMethodA(cl, obj, (Msg)msg);
    }
    *msg->opg_Storage = value;
    return TRUE;
}

IPTR Popplaceholder__MUIM_DragQuery(Class *cl, Object *obj, struct MUIP_DragQuery *msg)
{
    struct Popplaceholder_DATA *data = INST_DATA(cl, obj);
    return msg->obj == data->list ? MUIV_DragQuery_Accept : MUIV_DragQuery_Refuse;
}

IPTR Popplaceholder__MUIM_DragDrop(Class *cl, Object *obj, struct MUIP_DragDrop *msg)
{
    struct Popplaceholder_DATA *data = INST_DATA(cl, obj);
    if (msg->obj == data->list)
        put_key(obj, data, active_entry(data), data->insertmode);
    return 0;
}

IPTR Popplaceholder__MUIM_Popph_Pick(Class *cl, Object *obj, Msg msg)
{
    struct Popplaceholder_DATA *data = INST_DATA(cl, obj);
    put_key(obj, data, active_entry(data), data->insertmode >> 4);
    if (data->autoclose)
        DoMethod(data->pop, MUIM_Popstring_Close, FALSE);
    return 0;
}

/* typed or picked: tell those who listen to MUIA_Popph_Contents (a set from
 * outside tells them itself) */
IPTR Popplaceholder__MUIM_Popph_Changed(Class *cl, Object *obj, Msg msg)
{
    struct Popplaceholder_DATA *data = INST_DATA(cl, obj);
    IPTR contents = 0;
    if (data->setting) return 0;
    get(data->string, MUIA_String_Contents, &contents);
    SetSuperAttrs(cl, obj, MUIA_Popph_Contents, contents, TAG_DONE);
    return 0;
}

/* most List methods work on the popup's list */
static IPTR to_list(Class *cl, Object *obj, Msg msg)
{
    struct Popplaceholder_DATA *data = INST_DATA(cl, obj);
    return DoMethodA(data->list, msg);
}

IPTR Popplaceholder__MUIM_List_Clear(Class *cl, Object *obj, Msg msg)
{
    IPTR rc = to_list(cl, obj, msg);
    free_copies(INST_DATA(cl, obj));
    return rc;
}

#define Popplaceholder__MUIM_List_Insert to_list
#define Popplaceholder__MUIM_List_InsertSingle to_list
#define Popplaceholder__MUIM_List_Remove to_list
#define Popplaceholder__MUIM_List_GetEntry to_list
#define Popplaceholder__MUIM_List_Sort to_list
#define Popplaceholder__MUIM_List_Exchange to_list
#define Popplaceholder__MUIM_List_Move to_list
#define Popplaceholder__MUIM_List_Jump to_list
#define Popplaceholder__MUIM_List_Redraw to_list
#define Popplaceholder__MUIM_List_Select to_list
#define Popplaceholder__MUIM_List_NextSelected to_list
