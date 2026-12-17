/* ZX11 - a wrapper for interface library to the X Window System
 * Copyright (C) 1999 Tomomichi Sugihara (Zhidao)
 *
 * zximage_idx - IDX (image and label set format of MNIST database) support.
 */

#include <zx11/zximage_idx.h>

/* An IDX file consists of
 *  - magic number of four bytes: 0x00, 0x00, type of data (0x08 for unsigned bytes), number of dimensions,
 *  - size in each dimension as a 32-bit integer in big endian,
 *  - data in row-major order.
 * Only unsigned bytes are dealt with, which are used in MNIST database. */
#define ZX_IDX_IDENT_SIZE 4
#define ZX_IDX_TYPE_UBYTE 0x08

/* size of the header of an IDX file in dim dimensions. */
#define ZX_IDX_HEADER_SIZE(dim) ( ZX_IDX_IDENT_SIZE + (dim) * sizeof(uint32_t) )

/* color depth of an image if the display is not connected. */
#define ZX_IDX_DEPTH 24

/* magic number of an IDX file of unsigned bytes in dim dimensions. */
static void _zxIDXIdent(unsigned char ident[], uint dim)
{
  ident[0] = ident[1] = 0x00;
  ident[2] = ZX_IDX_TYPE_UBYTE;
  ident[3] = dim;
}

/* read a 32-bit integer in big endian. */
static bool _zxIDXReadUint32(FILE *fp, uint32_t *val)
{
  int i, c;

  for( *val=0, i=0; i<4; i++ ){
    if( ( c = fgetc( fp ) ) == EOF ) return false;
    *val = ( *val << 8 ) | (uint32_t)c;
  }
  return true;
}

/* check if a file is an IDX file of unsigned bytes. */
/* The magic number alone could appear at the head of another file, e.g. one beginning with a
 * big-endian integer 0x803, so that the size of the file is also checked against the header of
 * a file which passes the check of the magic number. */
bool zxIDXFileIsValid(const char *filename, uint dim)
{
  FILE *fp;
  unsigned char ident[ZX_IDX_IDENT_SIZE];
  uint32_t s;
  unsigned long datasize;
  long filesize;
  uint i;
  bool ret = false;

  if( dim == 0 || dim > 0xff ) return false;
  _zxIDXIdent( ident, dim );
  if( !zxImageFileIdent( filename, ident, ZX_IDX_IDENT_SIZE ) ) return false;
  if( !( fp = fopen( filename, "rb" ) ) ){
    ZOPENERROR( filename );
    return false;
  }
  if( fseek( fp, ZX_IDX_IDENT_SIZE, SEEK_SET ) != 0 ) goto TERMINATE;
  for( datasize=1, i=0; i<dim; i++ ){
    if( !_zxIDXReadUint32( fp, &s ) ) goto TERMINATE;
    if( s > 0 && datasize > (unsigned long)-1 / s ) goto TERMINATE; /* too large */
    datasize *= s;
  }
  if( fseek( fp, 0, SEEK_END ) == 0 && ( filesize = ftell( fp ) ) >= 0 )
    ret = (unsigned long)filesize == ZX_IDX_HEADER_SIZE(dim) + datasize;
 TERMINATE:
  fclose( fp );
  return ret;
}

/* read the header of an IDX file of unsigned bytes. */
bool zxIDXReadHeader(FILE *fp, uint dim, uint size[])
{
  unsigned char ident[ZX_IDX_IDENT_SIZE], ident_expected[ZX_IDX_IDENT_SIZE];
  uint32_t s;
  uint i;

  _zxIDXIdent( ident_expected, dim );
  if( fread( ident, sizeof(unsigned char), ZX_IDX_IDENT_SIZE, fp ) != ZX_IDX_IDENT_SIZE ||
      memcmp( ident, ident_expected, ZX_IDX_IDENT_SIZE ) != 0 ){
    ZRUNERROR( "not an IDX file of unsigned bytes in %u dimension(s)", dim );
    return false;
  }
  for( i=0; i<dim; i++ ){
    if( !_zxIDXReadUint32( fp, &s ) ){
      ZRUNERROR( "unexpected end of file" );
      return false;
    }
    size[i] = s;
  }
  return true;
}

/* IDX file of grayscale images */

/* read the header of an IDX file of grayscale images. */
bool zxImageReadIDXHeader(FILE *fp, uint *num, uint *row, uint *col)
{
  uint size[3];

  if( !zxIDXReadHeader( fp, 3, size ) ) return false;
  /* an image has to fit in a buffer of 32-bit pixels. */
  if( size[1] == 0 || size[2] == 0 || size[1] > (uint)-1 / size[2] / sizeof(uint32_t) ){
    ZRUNERROR( "invalid image size %ux%u", size[2], size[1] );
    return false;
  }
  *num = size[0];
  *row = size[1];
  *col = size[2];
  return true;
}

/* read the next image in an IDX file of grayscale images. */
bool zxImageReadIDX(FILE *fp, uint row, uint col, zxImage *img)
{
  uint i, j;
  int c;

  if( !zxImageAlloc( img, col, row, zxdepth > 0 ? zxdepth : ZX_IDX_DEPTH ) ) return false;
  for( i=0; i<row; i++ )
    for( j=0; j<col; j++ ){
      if( ( c = fgetc( fp ) ) == EOF ){
        ZRUNERROR( "unexpected end of file" );
        zxImageDestroy( img );
        return false;
      }
      zxImageCellFromGS( img, j, i, (ubyte)c );
    }
  return true;
}

/* read the i-th image in an IDX file of grayscale images. */
int zxImageReadIDXFileOne(zxImage *img, const char *filename, uint i)
{
  FILE *fp;
  uint num, row, col;
  int result = 0;

  if( !( fp = fopen( filename, "rb" ) ) ){
    ZOPENERROR( filename );
    return 0;
  }
  if( !zxImageReadIDXHeader( fp, &num, &row, &col ) ) goto TERMINATE;
  if( i >= num ){
    ZRUNERROR( "image %u out of range (%u images)", i, num );
    goto TERMINATE;
  }
  if( fseek( fp, ZX_IDX_HEADER_SIZE(3) + (long)i * row * col, SEEK_SET ) != 0 ){
    ZRUNERROR( "cannot seek image %u", i );
    goto TERMINATE;
  }
  result = zxImageReadIDX( fp, row, col, img ) ? 1 : 0;
 TERMINATE:
  fclose( fp );
  return result;
}

/* IDX file of labels */

/* read the next labels in an IDX file of labels. */
bool zxIDXReadLabel(FILE *fp, uint num, ubyte label[])
{
  if( fread( label, sizeof(ubyte), num, fp ) != num ){
    ZRUNERROR( "unexpected end of file" );
    return false;
  }
  return true;
}

/* read all labels in an IDX file of labels. */
ubyte *zxIDXReadLabelFile(const char *filename, uint *num)
{
  FILE *fp;
  ubyte *label = NULL;

  if( !( fp = fopen( filename, "rb" ) ) ){
    ZOPENERROR( filename );
    return NULL;
  }
  if( !zxIDXReadLabelHeader( fp, num ) ) goto TERMINATE;
  if( !( label = zAlloc( ubyte, *num > 0 ? *num : 1 ) ) ){
    ZALLOCERROR();
    goto TERMINATE;
  }
  if( !zxIDXReadLabel( fp, *num, label ) ) zFree( label );
 TERMINATE:
  fclose( fp );
  return label;
}
