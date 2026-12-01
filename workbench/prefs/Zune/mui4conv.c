/*
 * MorphOS MUI 4 settings values in OpenMUI's own forms: see mui4conv.h.
 * The parsing of the gradient and font forms is spotUP's (PR #7).
 */

#include <string.h>
#include <stdio.h>

#include "mui4conv.h"

static int hexval(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/* "RRGGBB" followed by '|' or the end; 1 on success */
static int rgb6(const char *s, unsigned rgb[3])
{
    int i, hi, lo;

    for (i = 0; i < 3; i++)
    {
        hi = hexval(s[2 * i]);
        lo = hi < 0 ? -1 : hexval(s[2 * i + 1]);
        if (lo < 0)
            return 0;
        rgb[i] = (unsigned)(hi * 16 + lo);
    }
    return s[6] == '|' || s[6] == 0;
}

/* The gradient body after "7:": "1|r010102|r2c3031|H" into OpenMUI's
 * "H,01010101,01010101,02020202-2c2c2c2c,30303030,31313131" (32-bit
 * channels). Only the first and last stops are kept, and the type digit
 * (0 to 3 in Simply Black) is not read: every type draws linear. */
static int gradient(const char *s, char *out, int outsize)
{
    unsigned start[3], end[3];
    int stops = 0;
    char dir;

    if (s[0] < '0' || s[0] > '9' || s[1] != '|')
        return 0;
    s += 2;
    for (;;)
    {
        if (s[0] == 'r')
        {
            if (!rgb6(s + 1, stops ? end : start))
                return 0;
            stops++;
            s += 7;
        }
        else if ((s[0] == 'H' || s[0] == 'h' || s[0] == 'V' || s[0] == 'v')
            && !s[1])
        {
            dir = s[0] & ~0x20;
            break;
        }
        else
            return 0;
        if (*s++ != '|')
            return 0;
    }
    if (stops < 2)
        return 0;
    return snprintf(out, outsize, "7:%c,%08x,%08x,%08x-%08x,%08x,%08x", dir,
        start[0] * 0x01010101u, start[1] * 0x01010101u,
        start[2] * 0x01010101u, end[0] * 0x01010101u,
        end[1] * 0x01010101u, end[2] * 0x01010101u) + 1;
}

/* a MUI 4 field after a font's size: colour "cRRGGBB", shadow "CRRGGBB"
 * or a one-letter style ("g", "s") */
static int is_mod_field(const char *f)
{
    int i;

    if (f[0] == 'c' || f[0] == 'C')
    {
        for (i = 1; i <= 6 && hexval(f[i]) >= 0; i++)
            ;
        if (i == 7 && (f[7] == 0 || f[7] == '/'))
            return 1;
    }
    return f[0] >= 'a' && f[0] <= 'z' && (f[1] == 0 || f[1] == '/');
}

int mui4_convert(const char *s, int font, char *out, int outsize)
{
    int n = 0;
    char *slash;

    while (s[n] && (unsigned char)s[n] != MUI4_MOD)
        n++;
    if (!n || n >= outsize)
        return 0;
    memcpy(out, s, n);
    out[n] = 0;
    if (out[0] == '7' && out[1] == ':' && out[2] >= '0' && out[2] <= '9'
        && out[3] == '|')
    {
        char body[256];

        if (n - 2 >= (int)sizeof(body))
            return 0;
        strcpy(body, out + 2);
        return gradient(body, out, outsize);
    }
    if (font)
    {
        while ((slash = strrchr(out, '/')) && is_mod_field(slash + 1))
            *slash = 0;
        /* no font name ("/-2": the screen font two smaller): unset */
        if (!out[0] || out[0] == '/')
            return 0;
    }
    return (int)strlen(out) + 1;
}
