/* The MUI 4 drawing module (modules.h): what only windows with MUI 4
 * settings need (mui4draw.c). The library keeps its table (zune_mui4draw)
 * from the setup of the first such window. */

#include "../mui4draw.c"

/* Not static: tests/check_window_pens.py finds the table by its name. */
const struct ZuneMui4drawModule mui4draw_module = {
    mui4_open_pens, mui4_close_pens, mui4_area_setup, mui4_font_pen,
    mui4_text_draw, mui4_frame_draw, mui4_bg_setup, mui4_bg_draw,
    mui4_menu_open, mui4_menu_close, mui4_menu_draw,
    mui4_pic_frame, mui4_register_backfill
};

BOOPSI_DISPATCHER(IPTR, Zmui4draw_Dispatcher, cl, obj, msg)
{
    if (msg->MethodID == MUIM_ZuneModule_Get)
        return (IPTR)&mui4draw_module;
    return DoSuperMethodA(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

const struct __MUIBuiltinClass _MUI_Zmui4draw_desc =
{
    MUIC_Zmui4draw,
    ROOTCLASS,
    0,
    (void *) Zmui4draw_Dispatcher
};
