/*
 * Cisivi Library - Small, minimal CSV reader and writer.
 * Copyright (C) 2026 Fabrika Charvat s.r.o.
 * Developed by Partoska Laboratory team, <https://lab.partoska.com>
 *
 * MIT License
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 *
 * You can contact the author(s) via email at ask <at> partoska.com.
 */

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Includes
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "plat.h"

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - Memory
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

CSVoid *
csMemZalloc (CSSize size)
{
  return calloc (1, size ? size : 1);
}

CSVoid *
csMemRealloc (CSVoid *ptr, CSSize size)
{
  return realloc (ptr, size ? size : 1);
}

CSVoid
csMemFree (CSVoid *ptr)
{
  free (ptr);
}

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - Strings
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

static CSInt
csLower (CSChar c)
{
  return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : (CSByte)c;
}

CSSize
csStrLen (const CSChar *str)
{
  return strlen (str);
}

CSInt
csStrCompare (const CSChar *a, const CSChar *b, CSBool icase)
{
  if (!icase)
    {
      return strcmp (a, b);
    }

  // Portable ASCII folding: no strcasecmp() on Windows, no locale surprises.
  while (*a && csLower (*a) == csLower (*b))
    {
      ++a;
      ++b;
    }

  return csLower (*a) - csLower (*b);
}

CSInt
csStrCompareN (const CSChar *a, const CSChar *b, CSSize n)
{
  return strncmp (a, b, n);
}

CSChar *
csStrFindAny (const CSChar *str, const CSChar *set)
{
  return strpbrk (str, set);
}

CSChar *
csStrDup (const CSChar *str, CSSize length)
{
  CSChar *copy = malloc (length + 1);
  if (copy)
    {
      memcpy (copy, str, length);
      copy[length] = '\0';
    }

  return copy;
}

CSInt
csStrFormat (CSChar *dst, CSSize size, const CSChar *fmt, ...)
{
  CSVaList args;
  CS_VA_START (args, fmt);
  CSInt n = vsnprintf (dst, size, fmt, args);
  CS_VA_END (args);

  return n;
}

CSInt
csStrFormatV (CSChar *dst, CSSize size, const CSChar *fmt, CSVaList args)
{
  return vsnprintf (dst, size, fmt, args);
}

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - Files
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

CSFile *
csFileOpen (const CSChar *path, CSBool write)
{
#ifdef _WIN32
  // fopen() reads a path in the ANSI code page, so UTF-8 names with
  // characters beyond ASCII go through _wfopen(). A path that is not valid
  // UTF-8 keeps the ANSI meaning.
  CSInt length
      = MultiByteToWideChar (CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
  if (length > 0)
    {
      wchar_t *wide = csMemZalloc ((CSSize)length * sizeof (wchar_t));
      if (!wide)
        {
          errno = ENOMEM;
          return NULL;
        }

      MultiByteToWideChar (CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide,
                           length);
      FILE *file = _wfopen (wide, write ? L"wb" : L"rb");
      csMemFree (wide);

      return (CSFile *)file;
    }
#endif

  return (CSFile *)fopen (path, write ? "wb" : "rb");
}

CSSize
csFileRead (CSFile *file, CSVoid *data, CSSize size)
{
  return fread (data, 1, size, (FILE *)file);
}

CSSize
csFileWrite (CSFile *file, const CSVoid *data, CSSize size)
{
  return fwrite (data, 1, size, (FILE *)file);
}

CSBool
csFileFailed (CSFile *file)
{
  return ferror ((FILE *)file) != 0;
}

CSBool
csFileClose (CSFile *file)
{
  return fclose ((FILE *)file) == 0;
}

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - System errors
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

CSInt
csSysError (void)
{
  return errno;
}

const CSChar *
csSysErrorText (CSInt code)
{
  return strerror (code);
}
