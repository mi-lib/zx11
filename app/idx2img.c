/* idx2img - convert an IDX file of MNIST database to image files or a list of labels.
 *
 * An IDX file of images (IDX3) has grayscale images of the same size. Each image is written to
 * a file named by a base name followed by its serial number and a suffix, which chooses the format
 * (bmp, png, pgm, ...). The base name is that of the IDX file if not given.
 * An IDX file of labels (IDX1) has a label of one byte for each image. The labels are printed
 * to the standard output one per line.
 */

#include <zx11/zximage_supported.h>

#define IDX2IMG_SUFFIX_DEFAULT "bmp"

void idx2img_usage(char *arg)
{
  eprintf( "Usage: %s <IDX file> [suffix [base name]]\n", arg );
  eprintf( " an IDX file of images: write each image to <base name><serial number>.<suffix>\n" );
  eprintf( "  (suffix: %s if omitted, base name: that of the IDX file if omitted)\n", IDX2IMG_SUFFIX_DEFAULT );
  eprintf( " an IDX file of labels: print labels one per line\n" );
  exit( EXIT_SUCCESS );
}

/* number of decimal digits of a value. */
int idx2img_digits(uint val)
{
  int n;

  for( n=1; val>=10; val/=10, n++ );
  return n;
}

bool idx2img_images(const char *filename, const char *suffix, const char *basename)
{
  FILE *fp;
  zxImage img;
  uint num, row, col, k;
  int width;
  char name[BUFSIZ], outputname[BUFSIZ];
  bool ret = false;

  if( !( fp = fopen( filename, "rb" ) ) ){
    ZOPENERROR( filename );
    return false;
  }
  if( !zxImageReadIDXHeader( fp, &num, &row, &col ) ) goto TERMINATE;
  eprintf( "%u images of %ux%u pixels\n", num, col, row );
  width = idx2img_digits( num > 0 ? num - 1 : 0 );
  for( k=0; k<num; k++ ){
    if( snprintf( name, BUFSIZ, "%s%0*u", basename, width, k ) >= BUFSIZ ||
        !zAppendSuffix( name, suffix, outputname, BUFSIZ ) ){
      ZRUNERROR( "too long output file name" );
      goto TERMINATE;
    }
    if( !zxImageReadIDX( fp, row, col, &img ) ) goto TERMINATE;
    if( !zxImageWriteFile( &img, outputname ) ){
      zxImageDestroy( &img );
      goto TERMINATE;
    }
    zxImageDestroy( &img );
  }
  eprintf( "%u images written to %s*.%s\n", num, basename, suffix );
  ret = true;
 TERMINATE:
  fclose( fp );
  return ret;
}

bool idx2img_labels(const char *filename)
{
  ubyte *label;
  uint num, k;

  if( !( label = zxIDXReadLabelFile( filename, &num ) ) ) return false;
  for( k=0; k<num; k++ )
    printf( "%d\n", label[k] );
  zFree( label );
  return true;
}

int main(int argc, char *argv[])
{
  FILE *fp;
  char basename[BUFSIZ];

  if( argc < 2 ) idx2img_usage( argv[0] );
  /* check if the file can be opened in advance not to repeat the error message in the following checks. */
  if( !( fp = fopen( argv[1], "rb" ) ) ){
    ZOPENERROR( argv[1] );
    return EXIT_FAILURE;
  }
  fclose( fp );
  if( zxIDXFileIsLabel( argv[1] ) )
    return idx2img_labels( argv[1] ) ? EXIT_SUCCESS : EXIT_FAILURE;
  if( !zxImageFileIsIDX( argv[1] ) ){
    ZRUNERROR( "%s is not an IDX file of images nor labels", argv[1] );
    return EXIT_FAILURE;
  }
  if( argc <= 3 && !zGetBasename( argv[1], basename, BUFSIZ ) ) return EXIT_FAILURE;
  return idx2img_images( argv[1], argc > 2 ? argv[2] : IDX2IMG_SUFFIX_DEFAULT, argc > 3 ? argv[3] : basename ) ?
    EXIT_SUCCESS : EXIT_FAILURE;
}
