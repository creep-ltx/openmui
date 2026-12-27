/* GIFAnim.mcc for OpenMUI: names and values as in the class's public header. */
#ifndef GIFANIM_MCC_H
#define GIFANIM_MCC_H

#ifndef LIBRARIES_MUI_H
#include <libraries/mui.h>
#endif

#define MUIC_GIFAnim "GIFAnim.mcc"
#define GIFAnimObject MUI_NewObject(MUIC_GIFAnim

#define MUIA_GIFAnim_File        0xfec90116 /* [I..] CONST_STRPTR */
#define MUIA_GIFAnim_Anim        0xfec90117 /* [I.G] BOOL */
#define MUIA_GIFAnim_Decoded     0xfec90118 /* [..G] BOOL */
#define MUIA_GIFAnim_Fallback    0xfec90119 /* [I..] BOOL */
#define MUIA_GIFAnim_Transparent 0xfec9011a /* [IS.] BOOL */
#define MUIA_GIFAnim_Pics        0xfec9011b /* [..G] LONG */
#define MUIA_GIFAnim_Current     0xfec9011c /* [ISG] ULONG */
#define MUIA_GIFAnim_Invalid     0xfec9011e /* [..G] BOOL */
#define MUIA_GIFAnim_Sync        0xfec90120 /* [I..] BOOL */
#define MUIA_GIFAnim_Data        0xfec90121 /* [I..] CONST_APTR */
#define MUIA_GIFAnim_DataSize    0xfec90122 /* [I..] ULONG */
#define MUIA_GIFAnim_Scale       0xfec90123 /* [I..] ULONG */
#define MUIA_GIFAnim_Precision   0xfec90124 /* [I..] ULONG */

#define MUIM_GIFAnim_Play  0xfec90116
#define MUIM_GIFAnim_Next  0xfec90117
#define MUIM_GIFAnim_Pred  0xfec90118
#define MUIM_GIFAnim_First 0xfec90119
#define MUIM_GIFAnim_Last  0xfec9011a
struct MUIP_GIFAnim_Play { ULONG MethodID; ULONG flags; };

#define MUIV_GIFAnim_Play_Off    (0)
#define MUIV_GIFAnim_Play_On     (1 << 0)
#define MUIV_GIFAnim_Play_Rewind (MUIV_GIFAnim_Play_On | (1 << 1))
#define MUIV_GIFAnim_Play_Once   (MUIV_GIFAnim_Play_On | (1 << 2))

#endif
