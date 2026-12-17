#include <zx11/zximage_supported.h>

#define TEST_FILE "idx_test.idx"
#define NUM 3
#define ROW 4
#define COL 5

ubyte pixel_val(uint k, uint i, uint j)
{
  return ( 37 * k + 11 * i + 3 * j ) % 256;
}

void write_uint32(FILE *fp, uint32_t val)
{
  fputc( val >> 24 & 0xff, fp );
  fputc( val >> 16 & 0xff, fp );
  fputc( val >>  8 & 0xff, fp );
  fputc( val       & 0xff, fp );
}

/* write an IDX file of images; the last image is cut short by lack bytes. */
bool write_idx(const char *filename, ubyte type, ubyte dim, uint lack)
{
  FILE *fp;
  uint k, i, j, n = 0;

  if( !( fp = fopen( filename, "wb" ) ) ) return false;
  fputc( 0, fp ); fputc( 0, fp ); fputc( type, fp ); fputc( dim, fp );
  write_uint32( fp, NUM );
  write_uint32( fp, ROW );
  write_uint32( fp, COL );
  for( k=0; k<NUM; k++ )
    for( i=0; i<ROW; i++ )
      for( j=0; j<COL; j++ )
        if( n++ < NUM * ROW * COL - lack ) fputc( pixel_val( k, i, j ), fp );
  fclose( fp );
  return true;
}

#define LABEL_NUM 12

ubyte label_val(uint k)
{
  return ( 7 * k ) % 10;
}

/* write an IDX file of labels; the labels are cut short by lack bytes. */
bool write_label_idx(const char *filename, uint lack)
{
  FILE *fp;
  uint k;

  if( !( fp = fopen( filename, "wb" ) ) ) return false;
  fputc( 0, fp ); fputc( 0, fp ); fputc( 0x08, fp ); fputc( 1, fp );
  write_uint32( fp, LABEL_NUM );
  for( k=0; k<LABEL_NUM-lack; k++ )
    fputc( label_val( k ), fp );
  fclose( fp );
  return true;
}

bool check_label(ubyte label[], uint num)
{
  uint k;

  if( num != LABEL_NUM ) return false;
  for( k=0; k<num; k++ )
    if( label[k] != label_val( k ) ) return false;
  return true;
}

bool check_image(zxImage *img, uint k)
{
  uint i, j;
  ubyte r, g, b;

  if( img->width != COL || img->height != ROW ) return false;
  for( i=0; i<ROW; i++ )
    for( j=0; j<COL; j++ ){
      zxImageCellRGB( img, j, i, &r, &g, &b );
      if( r != pixel_val( k, i, j ) || g != r || b != r ) return false;
    }
  return true;
}

void assert_idx_read(void)
{
  FILE *fp;
  zxImage img;
  uint num, row, col, k;
  bool result;

  write_idx( TEST_FILE, 0x08, 3, 0 );
  zAssert( zxImageFileIsIDX, zxImageFileIsIDX( TEST_FILE ) );

  fp = fopen( TEST_FILE, "rb" );
  zAssert( zxImageReadIDXHeader, zxImageReadIDXHeader( fp, &num, &row, &col ) && num == NUM && row == ROW && col == COL );
  for( result=true, k=0; k<NUM; k++ ){
    if( !zxImageReadIDX( fp, row, col, &img ) || !check_image( &img, k ) ) result = false;
    zxImageDestroy( &img );
  }
  fclose( fp );
  zAssert( zxImageReadIDX, result );

  for( result=true, k=0; k<NUM; k++ ){
    if( !zxImageReadIDXFileOne( &img, TEST_FILE, k ) || !check_image( &img, k ) ) result = false;
    zxImageDestroy( &img );
  }
  zAssert( zxImageReadIDXFileOne, result );
  zAssert( zxImageReadIDXFileOne (out of range), !zxImageReadIDXFileOne( &img, TEST_FILE, NUM ) );

  result = zxImageReadFile( &img, TEST_FILE ) && check_image( &img, 0 );
  zxImageDestroy( &img );
  zAssert( zxImageReadFile (IDX), result );
}

void assert_idx_invalid(void)
{
  FILE *fp;
  zxImage img;
  bool result;

  write_idx( TEST_FILE, 0x08, 1, 0 );
  zAssert( zxImageFileIsIDX (labels), !zxImageFileIsIDX( TEST_FILE ) && !zxImageReadIDXFile( &img, TEST_FILE ) );
  write_idx( TEST_FILE, 0x0d, 3, 0 );
  zAssert( zxImageFileIsIDX (float), !zxImageFileIsIDX( TEST_FILE ) && !zxImageReadIDXFile( &img, TEST_FILE ) );
  fp = fopen( TEST_FILE, "wb" ); fputc( 0, fp ); fputc( 0, fp ); fclose( fp );
  zAssert( zxImageFileIsIDX (too short), !zxImageFileIsIDX( TEST_FILE ) );
  write_idx( TEST_FILE, 0x08, 3, 0 );
  fp = fopen( TEST_FILE, "ab" ); fputc( 0, fp ); fclose( fp );
  zAssert( zxImageFileIsIDX (extra byte), !zxImageFileIsIDX( TEST_FILE ) );
  write_idx( TEST_FILE, 0x08, 3, 1 );
  zAssert( zxImageFileIsIDX (lack of a byte), !zxImageFileIsIDX( TEST_FILE ) );
  result = zxImageReadIDXFileOne( &img, TEST_FILE, NUM-2 );
  zxImageDestroy( &img );
  zAssert( zxImageReadIDXFileOne (truncated), result && !zxImageReadIDXFileOne( &img, TEST_FILE, NUM-1 ) );
}

void assert_label(void)
{
  FILE *fp;
  ubyte label[LABEL_NUM], *lp;
  uint num;
  bool result;

  write_label_idx( TEST_FILE, 0 );
  zAssert( zxIDXFileIsLabel, zxIDXFileIsLabel( TEST_FILE ) && !zxImageFileIsIDX( TEST_FILE ) );
  zAssert( zxIDXFileIsValid (dimension mismatch), !zxIDXFileIsValid( TEST_FILE, 2 ) && !zxIDXFileIsValid( TEST_FILE, 0 ) );

  fp = fopen( TEST_FILE, "rb" );
  result = zxIDXReadLabelHeader( fp, &num ) && num == LABEL_NUM;
  zAssert( zxIDXReadLabelHeader, result );
  zAssert( zxIDXReadLabel, result && zxIDXReadLabel( fp, num, label ) && check_label( label, num ) );
  fclose( fp );

  result = ( lp = zxIDXReadLabelFile( TEST_FILE, &num ) ) && check_label( lp, num );
  zFree( lp );
  zAssert( zxIDXReadLabelFile, result );

  write_label_idx( TEST_FILE, 1 );
  zAssert( zxIDXFileIsLabel (lack of a byte), !zxIDXFileIsLabel( TEST_FILE ) );
  zAssert( zxIDXReadLabelFile (truncated), !zxIDXReadLabelFile( TEST_FILE, &num ) );
  write_idx( TEST_FILE, 0x08, 3, 0 );
  zAssert( zxIDXFileIsLabel (images), !zxIDXFileIsLabel( TEST_FILE ) && !zxIDXReadLabelFile( TEST_FILE, &num ) );
}

int main(void)
{
  assert_idx_read();
  assert_idx_invalid();
  assert_label();
  remove( TEST_FILE );
  return 0;
}
