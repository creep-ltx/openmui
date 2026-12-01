#ifndef ZUNEPREFS_MUI4CONV_H
#define ZUNEPREFS_MUI4CONV_H

/*
 * MorphOS MUI 4 settings values in OpenMUI's own forms, for themes
 * (themes.c). The preferences program converts a theme's values once,
 * when it applies the theme; the library never sees a MUI 4 form, so no
 * program pays for them. Plain C with <string.h> and <stdio.h> only:
 * tests/check_mui4_specs.py compiles it on the host.
 *
 * The forms (spotUP, from Simply Black by Jambalah):
 *   modifiers after 0xa7  "102211\xa7TI=1fa6ff VIS=50", "\xa7BR=11"
 *                         cut off (tint, opacity, rounded corners: OpenMUI
 *                         has none); nothing left: the record is dropped,
 *                         so the setting's default applies
 *   gradient              "7:1|r010102|r2c3031|H" -> "7:H,01010101,...-..."
 *                         (first and last stop; the type digit is not read)
 *   font                  "Verdana/15/g/cb7ffff/C234d4d" -> "Verdana/15"
 *                         (colour, shadow, style fields cut); no font name
 *                         ("/-2/cace6e6"): dropped
 */

#define MUI4_MOD 0xa7

/* Convert the string value s into out (outsize bytes): the length of the
 * result with its NUL, or 0 when the record is better left out (nothing
 * of it OpenMUI can use). font: the setting is a font. A MUI 3 value
 * comes out as it went in. */
int mui4_convert(const char *s, int font, char *out, int outsize);

#endif
