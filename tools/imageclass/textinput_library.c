/* Textinput.mcc and Textinputscroll.mcc. String.mui edits the text, several
 * lines too (MUI 4 and later have the Textinput API in it); these classes
 * are what the original Textinput.mcc has around that: its sizes, a text
 * of several lines that grows, word wrap while typing, "new text shows
 * from its start", the external editor, and Textinputscroll's scrollers.
 * What the original does was measured (tests/lean/probe/tisize.c, tibeh.c).
 * Build with TEXTINPUTSCROLL for Textinputscroll. */
#include <string.h>
#include <libraries/mui.h>
#include <mcc_common.h>
#include <SDI_hook.h>
#include <clib/alib_protos.h>
#include <dos/dostags.h>
#include <dos/var.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <stdarg.h>
#include <stdio.h>

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#define DEBUG 0
#define D(...) ((void)0)
#define E(...) ((void)0)
#include "shellstart.c"

/* the two classes' own (the original has the same three, private) */
#define MUIA_Textinput_TSCO         MCC_TI_ID(107)  /* the Textinputscroll */
#define MUIM_Textinputscroll_Inform MCC_TI_ID(2)
#ifndef MUIA_Textinput_LeftOffset
#define MUIA_Textinput_LeftOffset   MCC_TI_ID(105)
#endif
/* first column and line, their number, how many are in view */
struct Inform { ULONG MethodID; LONG xo, yo, xs, ys, xv, yv; };

#ifdef TEXTINPUTSCROLL
struct Data
{
    Object *string, *vert, *horiz;
};
#define CLASS MUIC_Textinputscroll
#define SUPERCLASS MUIC_Group
#else
struct Data
{
    Object *scroll;         /* MUIA_Textinput_TSCO */
    STRPTR ext;             /* MUIA_Textinput_TmpExtension */
    struct Inform told;     /* what the scroller knows */
    UBYTE multi, expand, noinput, columns;
    UBYTE setmin, setmax, setvmin, setvmax;
    UBYTE nested;           /* inside a method that edits */
    UBYTE shown;            /* between MUIM_Show and MUIM_Hide */
};
#define CLASS MUIC_Textinput
#define SUPERCLASS MUIC_String
#endif
#define INSTDATA Data
#define VERSION 29
#define REVISION 2
#define USERLIBID CLASS " 29.2 (25.12.2026) OpenMUI"
#define MASTERVERSION 19
#define MIN_STACKSIZE 16384
#define SetupDebug() ((void)0)
#define CleanupDebug() ((void)0)
#include "mccinit.c"

static Object *DoSuperNew(struct IClass *cl, Object *obj, ...)
{
    va_list args;
    struct opSet message;
    Object *result;

    va_start(args, obj);
    message.MethodID = OM_NEW;
    message.ops_AttrList = (struct TagItem *)args;
    message.ops_GInfo = NULL;
    result = (Object *)DoSuperMethodA(cl, obj, (Msg)&message);
    va_end(args);
    return result;
}

#ifdef TEXTINPUTSCROLL
/* What is the text's: everything of Textinput and String */
static BOOL IsStringAttribute(ULONG id)
{
    switch (id)
    {
    case MUIA_String_Accept:
    case MUIA_String_AdvanceOnCR:
    case MUIA_String_AttachedList:
    case MUIA_String_EditHook:
    case MUIA_String_LonelyEditHook:
    case MUIA_String_Reject:
    case MUIA_String_Contents:
    case MUIA_Text_Contents:        /* the same for a String */
    case MUIA_String_BufferPos:
    case MUIA_String_DisplayPos:
    case MUIA_String_Format:
    case MUIA_String_Acknowledge:
    case MUIA_String_Integer:
    case MUIA_String_Secret:
    case MUIA_String_MaxLen:
        return TRUE;
    }
    return id >= MUIA_Textinput_Multiline && id <= MUIA_Textinput_NoExtraSpacing;
}

/* What is the group's, not the text's, when the object is made */
static const ULONG group_tags[] =
{
    MUIA_HorizWeight, MUIA_VertWeight, MUIA_Weight, MUIA_ShowMe, MUIA_UserData,
    MUIA_FixWidth, MUIA_FixHeight, MUIA_MaxWidth, MUIA_MaxHeight,
    MUIA_HorizDisappear, MUIA_VertDisappear
};

static Object *Scroller(BOOL horiz, BOOL border)
{
    return MUI_NewObject(MUIC_Scrollbar, MUIA_Group_Horiz, horiz,
        border ? MUIA_Prop_UseWinBorder : TAG_IGNORE, horiz
            ? MUIV_Prop_UseWinBorder_Bottom : MUIV_Prop_UseWinBorder_Right,
        TAG_DONE);
}

static IPTR ScrollNew(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct TagItem own[sizeof(group_tags) / sizeof(group_tags[0]) + 1];
    struct TagItem *copy, *tags, *tag;
    Object *string, *vert, *horiz = NULL, *edit = NULL, *left, *right;
    struct Data *data;
    BOOL border, multi, noinput, only;
    unsigned int i, n = 0;

    if (msg->ops_AttrList && !(copy = CloneTagItems(msg->ops_AttrList)))
        return 0;
    if (!msg->ops_AttrList)
        copy = NULL;
    for (tags = copy; (tag = NextTagItem(&tags));)
        for (i = 0; i < sizeof(group_tags) / sizeof(group_tags[0]); i++)
            if (tag->ti_Tag == group_tags[i]
                && n < sizeof(own) / sizeof(own[0]) - 1)
            {
                own[n++] = *tag;
                tag->ti_Tag = TAG_IGNORE;
                break;
            }
    own[n].ti_Tag = TAG_DONE;
    multi = GetTagData(MUIA_Textinput_Multiline, FALSE, copy) != 0;
    noinput = GetTagData(MUIA_Textinput_NoInput, FALSE, copy) != 0;
    only = GetTagData(MUIA_Textinputscroll_VertScrollerOnly, FALSE, copy) != 0;
    border = GetTagData(MUIA_Textinputscroll_UseWinBorder, FALSE, copy) != 0;

    /* Frame, background, font, control character and cycle chain belong to
     * the text; the scrollers are beside its frame */
    string = MUI_NewObject(MUIC_Textinput, MUIA_Frame, MUIV_Frame_String,
        TAG_MORE, (IPTR)copy);
    vert = Scroller(FALSE, border);
    if (!only)
        horiz = Scroller(TRUE, border);
    /* the external editor's button in the corner */
    if (multi && !noinput && !only)
        edit = MUI_NewObject(MUIC_Image, MUIA_Image_Spec, MUII_TapeRecord,
            MUIA_InputMode, MUIV_InputMode_RelVerify,
            MUIA_ShowSelState, FALSE, MUIA_Image_FreeHoriz, TRUE,
            MUIA_Image_FreeVert, TRUE, MUIA_InnerLeft, 4, MUIA_InnerRight, 4,
            MUIA_InnerTop, 1, MUIA_InnerBottom, 1, MUIA_FixHeight, 12,
            TAG_DONE);
    left = MUI_NewObject(MUIC_Group, MUIA_Group_Spacing, 0,
        MUIA_Group_Child, (IPTR)string,
        only ? TAG_IGNORE : MUIA_Group_Child, (IPTR)horiz, TAG_DONE);
    right = MUI_NewObject(MUIC_Group, MUIA_Group_Spacing, 0,
        MUIA_HorizWeight, 0, MUIA_Group_Child, (IPTR)vert,
        multi && !noinput && !only ? MUIA_Group_Child : TAG_IGNORE,
        (IPTR)edit, TAG_DONE);
    FreeTagItems(copy);
    /* (a missing child: NULL to MUIA_Group_Child fails the group, which
     * disposes the others) */
    obj = (Object *)DoSuperNew(cl, obj, MUIA_Group_Horiz, TRUE,
        MUIA_Group_Spacing, 0, MUIA_Group_Child, (IPTR)left,
        MUIA_Group_Child, (IPTR)right, TAG_MORE, (IPTR)own);
    if (!obj)
        return 0;
    data = INST_DATA(cl, obj);
    data->string = string;
    data->vert = vert;
    data->horiz = horiz;
    set(string, MUIA_Textinput_TSCO, obj);
    DoMethod(vert, MUIM_Notify, MUIA_Prop_First, MUIV_EveryTime, (IPTR)string,
        3, MUIM_Set, MUIA_Textinput_TopLine, MUIV_TriggerValue);
    if (horiz)
        DoMethod(horiz, MUIM_Notify, MUIA_Prop_First, MUIV_EveryTime,
            (IPTR)string, 3, MUIM_Set, MUIA_Textinput_LeftOffset,
            MUIV_TriggerValue);
    if (edit)
        DoMethod(edit, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)string, 1,
            MUIM_Textinput_ExternalEdit);
    return (IPTR)obj;
}

/* The text's attributes go to the text alone: notifications on them are
 * its own (MUIM_Notify below), as in the original */
static IPTR ScrollSet(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct Data *data = INST_DATA(cl, obj);
    struct TagItem *tags, *tag, *copy;
    IPTR result;
    BOOL mine = FALSE, others = FALSE;

    for (tags = msg->ops_AttrList; (tag = NextTagItem(&tags));)
        if (IsStringAttribute(tag->ti_Tag))
            mine = TRUE;
        else if (tag->ti_Tag != MUIA_NoNotify)
            others = TRUE;
    if (!mine)
        return DoSuperMethodA(cl, obj, (Msg)msg);
    SetAttrsA(data->string, msg->ops_AttrList);
    if (!others || !(copy = CloneTagItems(msg->ops_AttrList)))
        return 0;
    for (tags = copy; (tag = NextTagItem(&tags));)
        if (IsStringAttribute(tag->ti_Tag))
            tag->ti_Tag = TAG_IGNORE;
    result = DoSuperMethod(cl, obj, OM_SET, (IPTR)copy, (IPTR)msg->ops_GInfo);
    FreeTagItems(copy);
    return result;
}

static void SetScroller(Object *prop, LONG first, LONG all, LONG view)
{
    if (prop)
        SetAttrs(prop, MUIA_NoNotify, TRUE, MUIA_Prop_Entries, all,
            MUIA_Prop_Visible, view, MUIA_Prop_First, first, TAG_DONE);
}

DISPATCHER(_Dispatcher)
{
    struct Data *data;

    switch (msg->MethodID)
    {
    case OM_NEW:
        return ScrollNew(cl, obj, (APTR)msg);
    case OM_SET:
        return ScrollSet(cl, obj, (APTR)msg);
    case OM_GET:
        data = INST_DATA(cl, obj);
        if (IsStringAttribute(((struct opGet *)msg)->opg_AttrID))
            return DoMethodA(data->string, msg);
        break;
    /* (their second long is the attribute in all three) */
    case MUIM_Notify:
    case MUIM_KillNotify:
    case MUIM_KillNotifyObj:
        data = INST_DATA(cl, obj);
        if (IsStringAttribute(((struct MUIP_Notify *)msg)->TrigAttr))
            return DoMethodA(data->string, msg);
        break;
    case MUIM_GoActive:
        data = INST_DATA(cl, obj);
        if (_win(obj))
            set(_win(obj), MUIA_Window_ActiveObject, data->string);
        return 0;
    case MUIM_Textinputscroll_Inform:
        {
            struct Inform *m = (APTR)msg;

            data = INST_DATA(cl, obj);
            SetScroller(data->vert, m->yo, m->ys, m->yv);
            SetScroller(data->horiz, m->xo, m->xs, m->xv);
            return 0;
        }
    default:
        if (msg->MethodID >= MUIM_Textinput_ExternalEdit
            && msg->MethodID <= MUIM_Textinput_DoCopyCut)
        {
            data = INST_DATA(cl, obj);
            return DoMethodA(data->string, msg);
        }
    }
    return DoSuperMethodA(cl, obj, msg);
}
#else

/* The original's: 79 characters in one line, 2047 in several */
#define DEFAULT_SINGLE 79
#define DEFAULT_MULTI 2047
#define SLACK 512               /* room a growing text gets at a time */

static STRPTR Contents(Object *obj)
{
    STRPTR text = NULL;

    get(obj, MUIA_String_Contents, &text);
    return text ? text : (STRPTR)"";
}

static LONG Get(Object *obj, ULONG attr)
{
    IPTR value = 0;

    get(obj, attr, &value);
    return (LONG)value;
}

/* The longest line's length and the number of lines */
static void Measure(CONST_STRPTR text, LONG *longest, LONG *lines)
{
    CONST_STRPTR start = text;

    *longest = 0;
    *lines = 1;
    for (;; text++)
        if (*text == '\n' || !*text)
        {
            if (text - start > *longest)
                *longest = text - start;
            if (!*text)
                return;
            ++*lines;
            start = text + 1;
        }
}

/* The widest line in pixels */
static LONG TextWidth(Object *obj, CONST_STRPTR text)
{
    struct RastPort rp;
    CONST_STRPTR end;
    LONG width = 0, w;

    InitRastPort(&rp);
    SetFont(&rp, _font(obj));
    for (;; text = end + 1)
    {
        for (end = text; *end && *end != '\n'; end++)
            ;
        w = TextLength(&rp, text, end - text);
        if (w > width)
            width = w;
        if (!*end)
            return width;
    }
}

/* Room for need characters more in a text that grows (the String keeps to
 * its size otherwise, and does while MUIA_Textinput_Secret is on) */
static void Grow(struct IClass *cl, Object *obj, LONG need)
{
    struct Data *data = INST_DATA(cl, obj);

    if (data->expand && Get(obj, MUIA_String_MaxLen) < need)
        SetSuperAttrs(cl, obj, MUIA_NoNotify, TRUE, MUIA_Textinput_AutoExpand,
            need + SLACK, TAG_DONE);
}

/* The scrollers' positions, when something about them changed */
static void Tell(Object *obj, struct Data *data)
{
    struct Inform m;

    if (!data->scroll || !data->shown)
        return;
    m.MethodID = MUIM_Textinputscroll_Inform;
    Measure(Contents(obj), &m.xs, &m.ys);
    m.xs++;                     /* the cursor behind the last character */
    m.xo = Get(obj, MUIA_Textinput_LeftOffset);
    m.yo = Get(obj, MUIA_Textinput_TopLine);
    m.xv = _mwidth(obj) / _font(obj)->tf_XSize;
    m.yv = _mheight(obj) / _font(obj)->tf_YSize;
    if (memcmp(&m, &data->told, sizeof(m)))
    {
        data->told = m;
        DoMethodA(data->scroll, (Msg)&m);
    }
}

/* MUIA_Textinput_WordWrap: the last space of the first characters of a
 * line that got longer becomes a newline; a line without one stays. Only
 * for a character typed, not for text set or inserted. */
static void Wrap(struct IClass *cl, Object *obj)
{
    LONG limit = Get(obj, MUIA_Textinput_WordWrap), i;
    LONG pos = Get(obj, MUIA_String_BufferPos);
    STRPTR text = Contents(obj), line, end;

    if (limit <= 0)
        return;
    for (line = text + pos; line > text && line[-1] != '\n'; line--)
        ;
    for (end = line; *end && *end != '\n'; end++)
        ;
    if (end - line <= limit)
        return;
    for (i = limit; i > 0 && line[i] != ' '; i--)
        ;
    if (i <= 0)
        return;
    line[i] = '\n';
    /* the same length: the cursor stays, the text is drawn again */
    SetSuperAttrs(cl, obj, MUIA_NoNotify, TRUE, MUIA_Textinput_CursorPos, pos,
        TAG_DONE);
}

/* A method that may edit: room before it, word wrap and the scrollers
 * after it (the outermost one: String sends itself some) */
static IPTR Edit(struct IClass *cl, Object *obj, Msg msg)
{
    struct Data *data = INST_DATA(cl, obj);
    LONG length = strlen(Contents(obj)), more = 1;
    IPTR result;

    if (msg->MethodID == MUIM_Textinput_InsertText
        || msg->MethodID == MUIM_Textinput_AppendText)
    {
        struct MUIP_Textinput_InsertText *m = (APTR)msg;

        more += m->len >= 0 ? m->len : m->text ? strlen(m->text) : 0;
    }
    else if (msg->MethodID == MUIM_HandleEvent
        || msg->MethodID == MUIM_Textinput_DoPaste)
        more += SLACK;
    Grow(cl, obj, length + more);
    data->nested = TRUE;
    result = DoSuperMethodA(cl, obj, msg);
    data->nested = FALSE;
    if (data->multi && (msg->MethodID == MUIM_HandleEvent
            || msg->MethodID == MUIM_Textinput_HandleChar)
        && (LONG)strlen(Contents(obj)) == length + 1)
        Wrap(cl, obj);
    Tell(obj, data);
    return result;
}

static LONG FileSize(CONST_STRPTR name)
{
    BPTR fh = Open(name, MODE_OLDFILE);
    LONG size = 0;

    if (fh)
    {
        Seek(fh, 0, OFFSET_END);
        size = Seek(fh, 0, OFFSET_BEGINNING);
        Close(fh);
    }
    return size;
}

/* The text in the editor of ENV:EDITOR (else C:Ed), the program asleep
 * meanwhile */
static IPTR ExternalEdit(struct IClass *cl, Object *obj)
{
    struct Data *data = INST_DATA(cl, obj);
    char name[60], editor[200], command[280];
    BPTR in;

    if (!data->multi || data->noinput || !Get(obj, MUIA_Textinput_Editable))
        return FALSE;
    if (GetVar("EDITOR", editor, sizeof(editor), 0) <= 0)
        strcpy(editor, "C:Ed");
    snprintf(name, sizeof(name), "T:Textinput.%lx%.20s", (ULONG)obj,
        data->ext ? (char *)data->ext : "");
    if (!DoMethod(obj, MUIM_Textinput_SaveToFile, (IPTR)name))
        return FALSE;
    snprintf(command, sizeof(command), "%s \"%s\"", editor, name);
    if ((in = Open("NIL:", MODE_OLDFILE)))
    {
        set(_app(obj), MUIA_Application_Sleep, TRUE);
        if (SystemTags(command, SYS_Input, in, SYS_Output, 0,
            NP_StackSize, 16384, TAG_DONE) == 0)
        {
            Grow(cl, obj, FileSize(name) + 1);
            DoMethod(obj, MUIM_Textinput_LoadFromFile, (IPTR)name);
            set(obj, MUIA_Textinput_CursorPos, 0);
        }
        set(_app(obj), MUIA_Application_Sleep, FALSE);
        Close(in);
    }
    DeleteFile(name);
    return TRUE;
}

/* The tags a String takes: MaxLen counts the terminator there, and a text
 * loses its carriage returns (into *clean, to be freed). A text of several
 * lines that grows gets room for what it is given. */
static struct TagItem *Translate(struct Data *data, struct TagItem *list,
    STRPTR *clean)
{
    struct TagItem *copy = CloneTagItems(list), *tags = copy, *tag;

    *clean = NULL;
    while ((tag = NextTagItem(&tags)))
        switch (tag->ti_Tag)
        {
        case MUIA_Textinput_AutoExpand:
            data->expand = tag->ti_Data != 0;
            tag->ti_Tag = TAG_IGNORE;
            break;
        case MUIA_Textinput_TmpExtension:
            data->ext = (STRPTR)tag->ti_Data;
            break;
        case MUIA_Textinput_TSCO:
            data->scroll = (Object *)tag->ti_Data;
            break;
        case MUIA_Textinput_SetMin:
            data->setmin = tag->ti_Data != 0;
            break;
        case MUIA_Textinput_SetMax:
            data->setmax = tag->ti_Data != 0;
            break;
        case MUIA_Textinput_SetVMin:
            data->setvmin = tag->ti_Data != 0;
            break;
        case MUIA_Textinput_SetVMax:
            data->setvmax = tag->ti_Data != 0;
            break;
        case MUIA_String_Contents:
        case MUIA_Text_Contents:
        case MUIA_Textinput_Contents:
            if (tag->ti_Data && strchr((char *)tag->ti_Data, '\r')
                && !*clean && (*clean = AllocVec(
                    strlen((char *)tag->ti_Data) + 1, MEMF_ANY)))
            {
                STRPTR from = (STRPTR)tag->ti_Data, to = *clean;

                do
                    if (*from != '\r')
                        *to++ = *from;
                while (*from++);
                tag->ti_Data = (IPTR)*clean;
            }
            break;
        }
    return copy;
}

static CONST_STRPTR NewText(struct TagItem *tags)
{
    struct TagItem *tag = FindTagItem(MUIA_Textinput_Contents, tags);

    if (!tag)
        tag = FindTagItem(MUIA_String_Contents, tags);
    if (!tag)
        tag = FindTagItem(MUIA_Text_Contents, tags);
    return tag ? tag->ti_Data ? (CONST_STRPTR)tag->ti_Data
        : (CONST_STRPTR)"" : NULL;
}

static IPTR New(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct Data init, *data;
    struct TagItem *copy = NULL, *tag, *tags;
    CONST_STRPTR text;
    STRPTR clean = NULL;
    LONG size, need;

    memset(&init, 0, sizeof(init));
    if (GetTagData(MUIA_Textinput_MinVersion, 0, msg->ops_AttrList) > VERSION)
        return 0;
    init.multi = GetTagData(MUIA_Textinput_Multiline, FALSE,
        msg->ops_AttrList) != 0;
    init.expand = init.multi;
    init.noinput = GetTagData(MUIA_Textinput_NoInput, FALSE,
        msg->ops_AttrList) != 0;
    init.columns = FindTagItem(MUIA_String_Columns, msg->ops_AttrList) != NULL;
    if (msg->ops_AttrList
        && !(copy = Translate(&init, msg->ops_AttrList, &clean)))
        return 0;
    size = init.multi ? DEFAULT_MULTI : DEFAULT_SINGLE;
    for (tags = copy; (tag = NextTagItem(&tags));)
        if (tag->ti_Tag == MUIA_Textinput_MaxLen
            || tag->ti_Tag == MUIA_String_MaxLen)
        {
            size = tag->ti_Data;
            tag->ti_Tag = TAG_IGNORE;
        }
    size++;
    text = NewText(copy);
    if (init.expand && text && (need = strlen(text) + 1) > size)
        size = need + SLACK;
    obj = (Object *)DoSuperNew(cl, obj, MUIA_String_MaxLen, size,
        copy ? TAG_MORE : TAG_DONE, (IPTR)copy);
    FreeTagItems(copy);
    FreeVec(clean);
    if (!obj)
        return 0;
    data = INST_DATA(cl, obj);
    *data = init;
    return (IPTR)obj;
}

static IPTR Set(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct Data *data = INST_DATA(cl, obj);
    struct TagItem top[2], *copy;
    CONST_STRPTR text;
    STRPTR clean;
    IPTR result;

    /* (MUIA_Pressed and the like come often: nothing to do for them) */
    if (data->nested || !msg->ops_AttrList
        || !(copy = Translate(data, msg->ops_AttrList, &clean)))
        return DoSuperMethodA(cl, obj, (Msg)msg);
    if ((text = NewText(copy)))
        Grow(cl, obj, strlen(text) + 1);
    /* new text shows from its start, the cursor there, unless the program
     * says where */
    top[0].ti_Tag = text && !FindTagItem(MUIA_Textinput_CursorPos, copy)
        && !FindTagItem(MUIA_String_BufferPos, copy)
        ? MUIA_String_BufferPos : TAG_IGNORE;
    top[0].ti_Data = 0;
    top[1].ti_Tag = TAG_MORE;
    top[1].ti_Data = (IPTR)copy;
    result = DoSuperMethod(cl, obj, OM_SET, (IPTR)top, (IPTR)msg->ops_GInfo);
    FreeTagItems(copy);
    FreeVec(clean);
    Tell(obj, data);
    return result;
}

/* The original's sizes: four characters wide at least (nothing for a
 * read-only text of several lines), as wide as the text with SetMin and
 * for a read-only line, no wider with SetMax; several lines are as high as
 * there is room, at least one line, with SetVMin all of them */
static void Sizes(struct IClass *cl, Object *obj, struct MUIP_AskMinMax *msg)
{
    struct Data *data = INST_DATA(cl, obj);
    struct MUI_MinMax *mm = msg->MinMaxInfo;
    LONG frame, width = 0, longest, lines, rows;

    if (data->columns)
        return;
    frame = mm->MinWidth - 20;  /* String.mui's own 20 */
    if (data->setmin || data->setmax || (data->noinput && !data->multi))
        width = TextWidth(obj, Contents(obj));
    if (data->setmin || (data->noinput && !data->multi))
        mm->MinWidth = frame + width;
    else
        mm->MinWidth = frame + (data->noinput ? 0
            : 4 * _font(obj)->tf_XSize);
    if (data->setmax)
        mm->MaxWidth = MAX(mm->MinWidth, frame + width);
    if (data->multi)
    {
        rows = mm->MinHeight;
        if (data->setvmin)
        {
            Measure(Contents(obj), &longest, &lines);
            rows += (lines - 1) * _font(obj)->tf_YSize;
        }
        mm->MinHeight = mm->DefHeight = MIN(rows, MUI_MAXMAX);
        mm->MaxHeight = data->setvmax ? mm->MinHeight : MUI_MAXMAX;
    }
    mm->DefWidth = mm->MinWidth;
}

DISPATCHER(_Dispatcher)
{
    struct Data *data;
    IPTR result;

    switch (msg->MethodID)
    {
    case OM_NEW:
        return New(cl, obj, (APTR)msg);
    case OM_SET:
        return Set(cl, obj, (APTR)msg);
    case OM_GET:
        data = INST_DATA(cl, obj);
        switch (((struct opGet *)msg)->opg_AttrID)
        {
        case MUIA_Textinput_AutoExpand:
            *((struct opGet *)msg)->opg_Storage = data->expand;
            return TRUE;
        case MUIA_Textinput_MaxLen:     /* without the terminator */
            result = DoSuperMethodA(cl, obj, msg);
            --*((struct opGet *)msg)->opg_Storage;
            return result;
        }
        break;
    case MUIM_AskMinMax:
        DoSuperMethodA(cl, obj, msg);
        Sizes(cl, obj, (APTR)msg);
        return 0;
    case MUIM_Show:
        result = DoSuperMethodA(cl, obj, msg);
        data = INST_DATA(cl, obj);
        data->shown = TRUE;
        Tell(obj, data);
        return result;
    case MUIM_Hide:
        data = INST_DATA(cl, obj);
        data->shown = FALSE;
        break;
    case MUIM_Textinput_ExternalEdit:
        return ExternalEdit(cl, obj);
    case MUIM_HandleEvent:
        data = INST_DATA(cl, obj);
        if (!data->nested)
            return Edit(cl, obj, msg);
        break;
    default:
        data = INST_DATA(cl, obj);
        if (msg->MethodID >= MUIM_Textinput_LoadFromFile
            && msg->MethodID <= MUIM_Textinput_DoCopyCut && !data->nested)
        {
            /* a newline is a key's (Return), not a character's */
            if (msg->MethodID == MUIM_Textinput_HandleChar
                && ((struct MUIP_Textinput_HandleChar *)msg)->ch == '\n')
                return 0;
            return Edit(cl, obj, msg);
        }
    }
    return DoSuperMethodA(cl, obj, msg);
}
#endif
