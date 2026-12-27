#ifndef POPPLACEHOLDER_MCC_H
#define POPPLACEHOLDER_MCC_H

/*
    Popplaceholder.mcc for OpenMUI: the interface of Marcin Orlowski's class,
    from its public documentation (mcc_popplaceholder.doc).
*/

#include <libraries/mui.h>

#define MUIC_Popplaceholder         "Popplaceholder.mcc"
#define PopplaceholderObject        MUI_NewObject(MUIC_Popplaceholder
#define MUIC_Popph                  MUIC_Popplaceholder
#define PopphObject                 PopplaceholderObject

#define MUIA_Popph_Array            0x898f0010UL /* [IS.] STRPTR * */
#define MUIA_Popph_Separator        0x898f0011UL /* [ISG] char */
#define MUIA_Popph_Contents         0x898f0012UL /* [ISG] STRPTR */
#define MUIA_Popph_StringKey        0x898f0013UL /* [IS.] char */
#define MUIA_Popph_PopbuttonKey     0x898f0014UL /* [IS.] char */
#define MUIA_Popph_StringMaxLen     0x898f0015UL /* [I..] ULONG */
#define MUIA_Popph_CopyEntries      0x898f0016UL /* [ISG] BOOL */
#define MUIA_Popph_PopAsl           0x898f0017UL /* [I..] BOOL */
#define MUIA_Popph_AslActive        0x898f0018UL /* [..G] ULONG */
#define MUIA_Popph_AslType          0x898f0019UL /* [I..] ULONG */
#define MUIA_Popph_Avoid            0x898f001aUL /* [I..] ULONG, ignored */
#define MUIA_Popph_StringType       0x898f001bUL /* [..G] ULONG */
#define MUIA_Popph_ReplaceMode      0x898f001cUL /* [ISG] BOOL */
#define MUIA_Popph_StringObject     0x898f001dUL /* [..G] Object * */
#define MUIA_Popph_ListObject       0x898f001eUL /* [..G] Object * */
#define MUIA_Popph_ContextMenu      0x898f0022UL /* [ISG] BOOL, ignored */
#define MUIA_Popph_PopCycleChain    0x898f0023UL /* [ISG] BOOL */
#define MUIA_Popph_Title            0x898f0024UL /* [IS.] STRPTR */
#define MUIA_Popph_SingleColumn     0x898f0025UL /* [ISG] BOOL */
#define MUIA_Popph_AutoClose        0x898f0026UL /* [ISG] BOOL */
#define MUIA_Popph_InsertMode       0x898f0027UL /* [ISG] ULONG */

#define MUIV_Popph_StringType_String        0
#define MUIV_Popph_StringType_Betterstring  1
#define MUIV_Popph_StringType_Textinput     2

#define MUIV_Popph_Avoid_Betterstring       (1<<0)
#define MUIV_Popph_Avoid_Textinput          (1<<1)
#define MUIV_Popph_Avoid_Nlist              (1<<2)

#define MUIV_Popph_InsertMode_DD_Default    (1<<0)
#define MUIV_Popph_InsertMode_DD_CursorPos  (1<<1)
#define MUIV_Popph_InsertMode_DD_Append     (1<<2)
#define MUIV_Popph_InsertMode_DD_Prepend    (1<<3)
#define MUIV_Popph_InsertMode_DC_Default    (1<<4)
#define MUIV_Popph_InsertMode_DC_CursorPos  (1<<5)
#define MUIV_Popph_InsertMode_DC_Append     (1<<6)
#define MUIV_Popph_InsertMode_DC_Prepend    (1<<7)
#define MUIV_Popph_InsertMode_Default   (MUIV_Popph_InsertMode_DD_Default   | MUIV_Popph_InsertMode_DC_Default)
#define MUIV_Popph_InsertMode_CursorPos (MUIV_Popph_InsertMode_DD_CursorPos | MUIV_Popph_InsertMode_DC_CursorPos)
#define MUIV_Popph_InsertMode_Append    (MUIV_Popph_InsertMode_DD_Append    | MUIV_Popph_InsertMode_DC_Append)
#define MUIV_Popph_InsertMode_Prepend   (MUIV_Popph_InsertMode_DD_Prepend   | MUIV_Popph_InsertMode_DC_Prepend)

#define POPPH_MAX_KEY_LEN       50
#define POPPH_MAX_STRING_LEN   128

#endif
