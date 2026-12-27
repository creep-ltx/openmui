/* LayGroup.mcc for OpenMUI: names and values as in the class's public header. */
#ifndef LAYGROUP_MCC_H
#define LAYGROUP_MCC_H

#ifndef LIBRARIES_MUI_H
#include <libraries/mui.h>
#endif

#define MUIC_LayGroup "LayGroup.mcc"
#define LayGroupObject MUI_NewObject(MUIC_LayGroup

#define MUIA_LayGroup_ChildNumber       0xa5530001 /* [..G] ULONG */
#define MUIA_LayGroup_MaxHeight         0xa5530002 /* [I..] LONG, not used */
#define MUIA_LayGroup_MaxWidth          0xa5530003 /* [I..] LONG, not used */
#define MUIA_LayGroup_HorizSpacing      0xa5530004 /* [ISG] LONG */
#define MUIA_LayGroup_VertSpacing       0xa5530005 /* [ISG] LONG */
#define MUIA_LayGroup_Spacing           0xa5530006 /* [IS.] LONG */
#define MUIA_LayGroup_LeftOffset        0xa5530007 /* [ISG] LONG */
#define MUIA_LayGroup_TopOffset         0xa5530008 /* [ISG] LONG */
#define MUIA_LayGroup_AskLayout         0xa5530009 /* [I..] BOOL */
#define MUIA_LayGroup_NumberOfColumns   0xa553000a /* [..G] ULONG */
#define MUIA_LayGroup_NumberOfRows      0xa553000b /* [..G] ULONG */
#define MUIA_LayGroup_InheritBackground 0xa553000c /* [I..] BOOL */
#define MUIA_LayGroup_Selection         0xa553000d /* [I..] ULONG */

#define MUIV_LayGroup_Spacing_Default    4
#define MUIV_LayGroup_Spacing_Minimum    0
#define MUIV_LayGroup_Spacing_Maximum    24
#define MUIV_LayGroup_LeftOffset_Default 0
#define MUIV_LayGroup_LeftOffset_Minimum 0
#define MUIV_LayGroup_LeftOffset_Maximum 32
#define MUIV_LayGroup_LeftOffset_Center  -1
#define MUIV_LayGroup_TopOffset_Default  0
#define MUIV_LayGroup_TopOffset_Minimum  0
#define MUIV_LayGroup_TopOffset_Maximum  32
#define MUIV_LayGroup_TopOffset_Center   -1
#define MUIV_LayGroup_Selection_None      0
#define MUIV_LayGroup_Selection_Immediate 1
#define MUIV_LayGroup_Selection_Immediat  MUIV_LayGroup_Selection_Immediate
#define MUIV_LayGroup_MaxHeight_Auto     -1
#define MUIV_LayGroup_MaxWidth_Auto      -1

#define MUIM_LayGroup_AskLayout 0xa5530101
struct MUIP_LayGroup_AskLayout { ULONG MethodID; struct MUI_LayGroup_Layout *lgl; };
struct MUI_LayGroup_Layout
{
    Object *lgl_Object;
    UWORD lgl_Height;
    UWORD lgl_Width;
};

#endif
