#ifndef _TITLE_PRIVATE_H_
#define _TITLE_PRIVATE_H_

/*** Instance data **********************************************************/
struct Title_DATA
{
    struct Hook *layout_hook;
    struct MUI_EventHandlerNode ehn;
    LONG activetab;
    ULONG position, onlastclose;
    BOOL clickable, closable, newable, sortable;
    LONG pressed, first, last;
    BOOL overflow;
    BOOL framed;            /* drawing MUI 5's frame round the pages */
    BYTE top;               /* framed: the page group's inner top, taken away */
    BOOL settop;            /* and it is to be put back */
    WORD oldtab;            /* a switch: the tab that was active, or -1 */
    WORD each, spare;       /* a tab's width; 0: its own and spare more */
    Object *page_menu;
};

#endif /* _TITLE_PRIVATE_H_ */
