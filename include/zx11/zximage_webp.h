/* ZX11 - a wrapper for interface library to the X Window System
 * Copyright (C) 1999 Tomomichi Sugihara (Zhidao)
 *
 * zximage_webp - WebP support on zxImage (requires libwebp).
 */

#ifndef __ZX_IMAGE_WEBP_H__
#define __ZX_IMAGE_WEBP_H__

#include <zx11/zximage.h>

__BEGIN_DECLS

#define ZX_WEBP_SUFFIX "webp"

#define ZX_WEBP_DEFAULT_QUALITY 75

/* check if a file is WebP. */
bool zxImageFileIsWebP(const char *filename);

/* read a WebP file. */
int zxImageReadWebP(FILE *fp, zxImage *img);
int zxImageReadWebPFile(zxImage *img, const char *filename);

/* write a WebP file. */
int zxImageWriteWebP(FILE *fp, const zxImage *img, float quality);
int zxImageWriteWebPFile(const zxImage *img, const char *filename, float quality);
int zxImageWriteWebPFileDefault(const zxImage *img, const char *filename);

__END_DECLS

#endif /* __ZX_IMAGE_WEBP_H__ */
