# Third-party notices (enhancements/)

The enhancement code is MIT-licensed (see LICENSE), except where noted here.

## SGI OpenGL Sample Implementation GLU

`gfx/Glu.cpp` follows the math and structure of the SGI GLU sample implementation (project.c,
mipmap.c, quad.c) to reproduce the original game's GLU output exactly. That code is used under:

```
SGI FREE SOFTWARE LICENSE B (Version 2.0, Sept. 18, 2008)
Copyright (C) 1991-2000 Silicon Graphics, Inc. All Rights Reserved.

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the "Software"),
to deal in the Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:

The above copyright notice including the dates of first publication and
either this permission notice or a reference to
http://oss.sgi.com/projects/FreeB/
shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
SILICON GRAPHICS, INC. BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF
OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Except as contained in this notice, the name of Silicon Graphics, Inc.
shall not be used in advertising or otherwise to promote the sale, use or
other dealings in this Software without prior written authorization from
Silicon Graphics, Inc.
```

## Programs the player may have (not distributed)

The intro movie converter (`import/MovieConvert.h`, content/MOVIE.md) runs **FFmpeg** if the player
already has it installed: as a separate program, found on the player's own computer. FFmpeg is not
part of this program, not bundled with it, and never downloaded by it; no FFmpeg code or library is
linked. The movie decoder that ships (`movie/Jpeg.h`) is our own code under the MIT licence.
