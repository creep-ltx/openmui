/* Newstring.mcc for OpenMUI: names and values as in the class's public header. */
#ifndef NEWSTRING_MCC_H
#define NEWSTRING_MCC_H

#ifndef LIBRARIES_MUI_H
#include <libraries/mui.h>
#endif

#define MUIC_Newstring "Newstring.mcc"
#define NewstringObject MUI_NewObject(MUIC_Newstring

#define MUIA_Newstring_EditHook       0x81cd0001 /* [I..] struct Hook * */
#define MUIA_Newstring_WordSeparators 0x81cd0002 /* [ISG] STRPTR */
#define MUIA_Newstring_StartPos       0x81cd0025 /* [.SG] ULONG */
#define MUIA_Newstring_Version        0x81cd0026 /* [..G] CONST_STRPTR */
#define MUIA_Newstring_Copyright      0x81cd0027 /* [..G] CONST_STRPTR */

#define MUIV_Newstring_EditHook_None    0
#define MUIV_Newstring_EditHook_Integer -1
#define MUIV_Newstring_EditHook_Float   -2

#endif
