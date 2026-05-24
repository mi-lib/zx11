#include <zm/zm.h>
#include <zx11/zximage.h>

int main(int argc, char *argv[])
{
  zxWindow win;
  zxImage img;

  if( argc < 2 ){
    eprintf( "Usage: %s <image file>\n", argv[0] );
    exit( 0 );
  }
  zxInit();
  if( zxImageReadFile( &img, argv[1] ) == 0 )
    exit( 1 );
  zxWindowCreateAndOpen( &win, 0, 0, img.width, img.height );
  zxImageDrawAll( &win, &img, 0, 0 );
  zxFlush();
  getchar();
  zxImageDestroy( &img );
  zxExit();
  return 0;
} 
