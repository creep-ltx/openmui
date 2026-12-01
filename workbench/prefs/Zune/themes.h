#ifndef ZUNEPREFS_THEMES_H
#define ZUNEPREFS_THEMES_H

/*
 * Themes (spotUP's idea, PR #8), done in the preferences program only: a
 * theme is a settings file in ENVARC:OpenMUI/Themes, OpenMUI's own or a
 * MorphOS MUI 4 one (its MUI 4 values are converted, mui4conv.h). Save,
 * Use and Test write the global settings with the theme's values under
 * the user's own (where the user set nothing), and the theme's name
 * (MUICFG_Theme). The library reads an ordinary settings file and never
 * hears of themes: no program pays anything for them.
 */

#include <intuition/classusr.h>

#define THEMES_DIR "ENVARC:OpenMUI/Themes"
#define THEME_NAME_SIZE 64

/* Take the values of the theme cfg names (MUICFG_Theme) out of cfg where
 * cfg has exactly the theme's value, so the pages show the user's own
 * settings and the next save can lay another theme under them */
void theme_strip(Object *cfg);

/* Lay the values of the theme cfg names under cfg's: each record of the
 * theme whose setting cfg has none of */
void theme_underlay(Object *cfg);

/* The themes' names (files *.prefs in THEMES_DIR without the suffix),
 * at most max; their number */
int theme_list(char (*names)[THEME_NAME_SIZE], int max);

#endif
