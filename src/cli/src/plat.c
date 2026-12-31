/*
 * Cisivi - Small, minimal CSV library and query tool.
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
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

#include "cisivi.h"
#include "plat.h"

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - Variables
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#ifdef _WIN32
static CSDword cscConsolePage;
#endif

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - Program
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#ifdef _WIN32
CSInt
wmain (CSInt argc, wchar_t *wide[])
{
  CSChar **argv = calloc ((CSSize)argc + 1, sizeof (*argv));
  CSBool ok = argv != NULL;
  for (CSInt i = 0; ok && i < argc; ++i)
    {
      CSInt size
          = WideCharToMultiByte (CP_UTF8, 0, wide[i], -1, NULL, 0, NULL, NULL);
      argv[i] = size > 0 ? malloc ((CSSize)size) : NULL;
      ok = argv[i]
           && WideCharToMultiByte (CP_UTF8, 0, wide[i], -1, argv[i], size,
                                   NULL, NULL)
                  > 0;
    }

  CSInt result = 2;
  if (ok)
    {
      result = cscMain (argc, argv);
    }
  else
    {
      cscError ("cisivi: cannot read the arguments\n");
    }

  for (CSInt i = 0; argv && i < argc; ++i)
    {
      free (argv[i]);
    }
  free (argv);

  return result;
}
#else
CSInt
main (CSInt argc, CSChar *argv[])
{
  return cscMain (argc, argv);
}
#endif

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - Strings
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

CSSize
cscStrLen (const CSChar *str)
{
  return strlen (str);
}

CSInt
cscStrCmp (const CSChar *a, const CSChar *b)
{
  return strcmp (a, b);
}

CSBool
cscStrEq (const CSChar *a, const CSChar *b)
{
  return strcmp (a, b) == 0;
}

CSChar *
cscStrFind (const CSChar *str, CSChar c)
{
  return strchr (str, c);
}

CSChar *
cscStrFindStr (const CSChar *str, const CSChar *part)
{
  return strstr (str, part);
}

CSChar *
cscStrDup (const CSChar *str, CSSize length)
{
  CSChar *copy = malloc (length + 1);
  if (copy)
    {
      memcpy (copy, str, length);
      copy[length] = '\0';
    }

  return copy;
}

CSBool
cscStrNumber (const CSChar *str, CSDouble *number)
{
  // Only digits, signs, the point and exponents: strtod() would also take
  // hexadecimal, inf and nan, which read as words in a table.
  const CSChar *at = str;
  for (; *at == ' ' || *at == '\t'; ++at)
    {
    }
  if (!*at || !strchr ("0123456789+-.", *at))
    {
      return CS_FALSE;
    }
  for (const CSChar *c = at; *c; ++c)
    {
      if (!strchr ("0123456789+-.eE \t", *c))
        {
          return CS_FALSE;
        }
    }

  // The C locale, as nothing calls setlocale(): the point is the decimal
  // separator everywhere.
  CSChar *end = NULL;
  CSDouble value = strtod (at, &end);
  if (end == at)
    {
      return CS_FALSE;
    }
  for (; *end == ' ' || *end == '\t'; ++end)
    {
    }
  if (*end)
    {
      return CS_FALSE;
    }

  *number = value;

  return CS_TRUE;
}

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - Memory
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

CSVoid *
cscMemAlloc (CSSize count, CSSize size)
{
  if (size && count > (CSSize)-1 / size)
    {
      return NULL;
    }

  CSSize bytes = count * size;

  return malloc (bytes > 0 ? bytes : 1);
}

CSVoid
cscMemFree (CSVoid *ptr)
{
  free (ptr);
}

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - Streams
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#ifdef _WIN32
static CSVoid
cscConsoleRestore (void)
{
  SetConsoleOutputCP (cscConsolePage);
}
#endif

CSVoid
cscStreamInit (void)
{
#ifdef _WIN32
  // Text mode would turn LF into CRLF and stop reading at Ctrl-Z: binary
  // standard streams carry the same bytes as csSave() and other platforms.
  _setmode (_fileno (stdin), _O_BINARY);
  _setmode (_fileno (stdout), _O_BINARY);

  // A console shows the UTF-8 it is given only in its UTF-8 code page; the
  // one it had comes back at exit, so the shell keeps its own. Without a
  // console the page reads as 0 and nothing changes.
  CSDword page = GetConsoleOutputCP ();
  if (page != 0 && page != CP_UTF8 && SetConsoleOutputCP (CP_UTF8))
    {
      cscConsolePage = page;
      atexit (cscConsoleRestore);
    }
#endif
}

CSSize
cscReadIn (CSVoid *user, CSChar *data, CSSize size)
{
  CSSize n = fread (data, 1, size, stdin);
  if (n == 0 && ferror (stdin))
    {
      *(CSInt *)user = errno;
      return CS_READ_ERROR;
    }

  return n;
}

CSSize
cscWriteOut (CSVoid *user, const CSChar *data, CSSize size)
{
  CS_UNUSED (user);

  return fwrite (data, 1, size, stdout);
}

CSBool
cscPrint (const CSChar *str)
{
  return fputs (str, stdout) >= 0;
}

CSBool
cscPrintChar (CSChar c)
{
  return putchar ((CSByte)c) != EOF;
}

CSBool
cscFlush (void)
{
  return fflush (stdout) == 0 && !ferror (stdout);
}

CSVoid
cscError (const CSChar *fmt, ...)
{
  CSVaList args;
  CS_VA_START (args, fmt);
  vfprintf (stderr, fmt, args);
  CS_VA_END (args);
}

/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Definitions - System errors
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

CSInt
cscSysError (void)
{
  return errno;
}

const CSChar *
cscSysErrorText (CSInt code)
{
  return strerror (code);
}
