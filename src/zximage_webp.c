/* ZX11 - a wrapper for interface library to the X Window System
 * Copyright (C) 1999 Tomomichi Sugihara (Zhidao)
 *
 * zximage_webp - WebP support on zxImage (requires libwebp).
 */

#include <zx11/zximage_webp.h>

#include <webp/encode.h>
#include <webp/decode.h>

/* check if a file is WebP. */
bool zxImageFileIsWebP(const char *filename)
{
  FILE *fp;
  char buf[BUFSIZ];
  const unsigned char __zx_riff_ident[] = {
    0x52, 0x49, 0x46, 0x46, /* RIFF */
  };
  const unsigned char __zx_webp_ident[] = {
    0x57, 0x45, 0x42, 0x50, /* WEBP */
  };
  size_t size;
  bool result = true;

  if( !( fp = fopen( filename, "rb" ) ) ){
    ZOPENERROR( filename );
    return false;
  }
  size = sizeof(__zx_riff_ident)/sizeof(char);
  if( fread( buf, sizeof(byte), size, fp ) != size );
  if( memcmp( buf, __zx_riff_ident, size ) ) result = false;
  fseek( fp, 8, SEEK_SET );
  if( fread( buf, sizeof(byte), size, fp ) != size );
  if( memcmp( buf, __zx_webp_ident, size ) ) result = false;
  fclose( fp );
  return result;
}

/* convert RGB data array to a buffer of zxImage. */
static void _zxWebPRGBToImageRGB24(ubyte *src, int width, int height, ubyte *dest)
{
  int i, j;

  for( i=0; i<height; i++ )
    for( j=0; j<width; j++ ){
      *(dest+3) = 0;
      *(dest+2) = *(src  );
      *(dest+1) = *(src+1);
      *(dest  ) = *(src+2);
      dest += 4;
      src += 3;
    }
}

/* convert a buffer of zxImage to RGB data array. */
static void _zxImageRGB24ToWebPRGB(ubyte *src, int width, int height, ubyte *dest)
{
  int i, j;

  for( i=0; i<height; i++ )
    for( j=0; j<width; j++ ){
      *(dest+2) = *(src  );
      *(dest+1) = *(src+1);
      *(dest  ) = *(src+2);
      dest += 3;
      src += 4;
    }
}

/* convert RGBA data array from/to a buffer of zxImage. */
static void _zxWebPRGBAConvertImageRGB32(ubyte *src, int width, int height, ubyte *dest)
{
  int i, j;

  for( i=0; i<height; i++ )
    for( j=0; j<width; j++ ){
      *(dest+3) = *(src  );
      *(dest+2) = *(src+1);
      *(dest+1) = *(src+2);
      *(dest  ) = *(src+3);
      dest += 4;
      src += 4;
    }
}

/* read a WebP image from a file stream. */
int zxImageReadWebP(FILE *fp, zxImage *img)
{
  WebPBitstreamFeatures features;
  size_t size;
  ubyte *src;
  ubyte *decodeddata;
  int width, height, depth;
  void (* convert)(ubyte *, int, int, ubyte *);
  ubyte *(* decode)(const ubyte *, size_t, int *, int *);
  VP8StatusCode ret;
  int retval = 0;

  size = zFileSize( fp );
  if( !( src = zAlloc( ubyte, size ) ) ){
    ZALLOCERROR();
    return 0;
  }
  if( !fread( src, size, 1, fp ) );
  if( ( ret = WebPGetFeatures( src, size, &features ) ) != VP8_STATUS_OK ){
    ZRUNERROR( "failed to get feature" );
    free( src );
    return 0;
  }
  if( features.has_alpha == 0 ){
    convert = _zxWebPRGBToImageRGB24;
    decode = WebPDecodeRGB;
    depth = 24;
  } else{
    convert = _zxWebPRGBAConvertImageRGB32;
    decode = WebPDecodeRGBA;
    depth = 32;
  }
  decodeddata = decode( src, size, &width, &height );
  free( src );
  if( zxImageAlloc( img, width, height, depth ) ){
    convert( decodeddata, width, height, img->buf );
    retval = 1;
  }
  WebPFree( decodeddata );
  return retval;
}

/* read a WebP file. */
int zxImageReadWebPFile(zxImage *img, const char *filename)
{
  FILE *fp;
  int result;

  if( ( fp = fopen( filename, "rb" ) ) == NULL ){ 
    ZOPENERROR( filename );
    return 0;
  }
  result = zxImageReadWebP( fp, img );
  fclose( fp );
  return result;
}

/* write a WebP image to a file stream. */
int zxImageWriteWebP(FILE *fp, const zxImage *img, float quality)
{
  ubyte *dest, *buf;
  size_t encodedsize;
  void (* convert)(ubyte *, int, int, ubyte *);
  size_t (* encode)(const ubyte *, int, int, int, float, ubyte **);
  int stride;

  if( img->pm->depth == 24 ){
    stride = img->width * 3;
    convert = _zxImageRGB24ToWebPRGB;
    encode = WebPEncodeRGB;
  } else if( img->pm->depth == 32 ){
    stride = img->width * 4;
    convert = _zxWebPRGBAConvertImageRGB32;
    encode = WebPEncodeRGBA;
  } else{
    ZRUNERROR( "cannot convert image with depth = %d to a webp file", img->pm->depth );
    return 0;
  }
  if( !( buf = zAlloc( ubyte, img->height * stride ) ) ){
    ZALLOCERROR();
    return 0;
  }
  convert( img->buf, img->width, img->height, buf );
  encodedsize = encode( buf, img->width, img->height, stride, quality, &dest );
  free( buf );
  fwrite( dest, encodedsize, 1, fp );
  WebPFree( dest );
  return 1;
}

/* write a WebP file. */
int zxImageWriteWebPFile(const zxImage *img, const char *filename, float quality)
{
  FILE *fp;
  int result;

  if( ( fp = fopen( filename, "wb" ) ) == NULL ){ 
    ZOPENERROR( filename );
    return 0;
  }
  result = zxImageWriteWebP( fp, img, quality );
  fclose( fp );
  return result;
}

/* write a WebP file with a default quality. */
int zxImageWriteWebPFileDefault(const zxImage *img, const char *filename)
{
  return zxImageWriteWebPFile( img, filename, ZX_WEBP_DEFAULT_QUALITY );
}
