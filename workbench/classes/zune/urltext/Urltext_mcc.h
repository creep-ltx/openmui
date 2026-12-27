#ifndef URLTEXT_MCC_H
#define URLTEXT_MCC_H

/*
    Urltext.mcc for OpenMUI: the interface of Alfonso Ranieri's class, from its
    public documentation (MCC_Urltext.doc).
*/

#include <libraries/mui.h>

#define MUIC_Urltext                "Urltext.mcc"
#define UrltextObject               MUI_NewObject(MUIC_Urltext

#define MUIA_Urltext_Url            0xfec900d0UL /* [ISGN] STRPTR */
#define MUIA_Urltext_Text           0xfec900d1UL /* [ISG.] STRPTR */
#define MUIA_Urltext_Active         0xfec900d2UL /* [..G.] BOOL */
#define MUIA_Urltext_Visited        0xfec900d3UL /* [..GN] BOOL */
#define MUIA_Urltext_Underline      0xfec900d4UL /* [I...] BOOL, ignored */
#define MUIA_Urltext_FallBack       0xfec900d5UL /* [I...] BOOL, ignored */
#define MUIA_Urltext_DoVisitedPen   0xfec900d6UL /* [I...] BOOL, ignored */
#define MUIA_Urltext_SetMax         0xfec900d7UL /* [I...] BOOL */
#define MUIA_Urltext_DoOpenURL      0xfec900d8UL /* [I...] BOOL */
#define MUIA_Urltext_NoMenu         0xfec900d9UL /* [I...] BOOL */
#define MUIA_Urltext_NoOpenURLPrefs 0xfec900dcUL /* [I...] BOOL, ignored */

#define MUIM_Urltext_OpenURL        0xfec900c9UL
#define MUIM_Urltext_Copy           0xfec900caUL

struct MUIP_Urltext_OpenURL { STACKED ULONG MethodID; STACKED ULONG flags; };
struct MUIP_Urltext_Copy    { STACKED ULONG MethodID; STACKED ULONG unit; };

#endif
