/* Popfrimage.mui: a button that shows a background inside a frame and opens
 * a window to choose both. Its attributes are MUIA_Framedisplay_Spec and
 * MUIA_Imagedisplay_Spec ([ISGN], copied) and MUIA_Window_Title ([I..]). */
#ifndef POPFRIMAGE_MUI_H
#define POPFRIMAGE_MUI_H
#define MUIC_Popfrimage "Popfrimage.mui"
/* private */
#define MUIM_Popfrimage_Open  0xfec9f001
#define MUIM_Popfrimage_Close 0xfec9f002
struct MUIP_Popfrimage_Close { ULONG MethodID; LONG ok; };
#endif
