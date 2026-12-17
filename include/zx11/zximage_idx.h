/* ZX11 - a wrapper for interface library to the X Window System
 * Copyright (C) 1999 Tomomichi Sugihara (Zhidao)
 *
 * zximage_idx - IDX (image and label set format of MNIST database) support.
 */

#ifndef __ZX_IMAGE_IDX_H__
#define __ZX_IMAGE_IDX_H__

#include <zx11/zximage.h>

__BEGIN_DECLS

/*! \brief IDX file of unsigned bytes.
 *
 * An IDX file of unsigned bytes in \a dim dimensions begins with 0x00, 0x00, 0x08 and \a dim, which are
 * followed by the sizes in the dimensions and the data in row-major order.
 *
 * zxIDXFileIsValid() checks if a file \a filename is an IDX file of unsigned bytes in \a dim dimensions,
 * namely, if it begins with the above four bytes, and its size agrees with the sizes in the header.
 *
 * zxIDXReadHeader() reads the header of an IDX file \a fp of unsigned bytes in \a dim dimensions,
 * and stores the sizes in the dimensions to \a size, which has to have \a dim elements.
 * \return
 * zxIDXFileIsValid() returns the true value if \a filename is such an IDX file, or the false value otherwise.
 * zxIDXReadHeader() returns the true value if it succeeds, or the false value otherwise.
 */
bool zxIDXFileIsValid(const char *filename, uint dim);
bool zxIDXReadHeader(FILE *fp, uint dim, uint size[]);

/*! \brief IDX file of grayscale images.
 *
 * An IDX file of grayscale images (IDX3) has three dimensions, namely, the number of images, the number
 * of rows and the number of columns, and a pixel in an unsigned byte (0: background, 255: ink).
 * zxImageFileIsIDX() checks if a file \a filename is such an IDX file.
 *
 * zxImageReadIDXHeader() reads the header of an IDX file \a fp, and stores the number of images,
 * the number of rows and the number of columns of an image to \a num, \a row and \a col, respectively.
 * zxImageReadIDX() reads the next image of \a row x \a col pixels from \a fp to \a img.
 *
 * zxImageReadIDXFile() reads the first image in an IDX file \a filename to \a img.
 * zxImageReadIDXFileOne() reads the \a i th image (counted from zero) in \a filename to \a img.
 *
 * The images are allocated in the color depth of the display if connected, otherwise in 24 bits.
 * \return
 * zxImageFileIsIDX() returns the true value if \a filename is an IDX file of grayscale images, or
 * the false value otherwise.
 * zxImageReadIDXHeader() and zxImageReadIDX() return the true value if they succeed, or the false
 * value otherwise.
 * zxImageReadIDXFile() and zxImageReadIDXFileOne() return 1 if they succeed, or 0 otherwise.
 */
#define zxImageFileIsIDX(filename) zxIDXFileIsValid( filename, 3 )

bool zxImageReadIDXHeader(FILE *fp, uint *num, uint *row, uint *col);
bool zxImageReadIDX(FILE *fp, uint row, uint col, zxImage *img);
int zxImageReadIDXFileOne(zxImage *img, const char *filename, uint i);
#define zxImageReadIDXFile(img,filename) zxImageReadIDXFileOne( img, filename, 0 )

/*! \brief IDX file of labels.
 *
 * An IDX file of labels (IDX1) has one dimension, namely, the number of labels, and a label in an
 * unsigned byte. The labels correspond to the images in an IDX file of images in the same order.
 * zxIDXFileIsLabel() checks if a file \a filename is such an IDX file.
 *
 * zxIDXReadLabelHeader() reads the header of an IDX file \a fp, and stores the number of labels to \a num.
 * zxIDXReadLabel() reads the next \a num labels from \a fp to an array \a label.
 *
 * zxIDXReadLabelFile() reads all labels in an IDX file \a filename to a newly allocated array, and stores
 * the number of labels to \a num. The array has to be freed by zFree().
 * \return
 * zxIDXFileIsLabel() returns the true value if \a filename is an IDX file of labels, or the false value
 * otherwise.
 * zxIDXReadLabelHeader() and zxIDXReadLabel() return the true value if they succeed, or the false value
 * otherwise.
 * zxIDXReadLabelFile() returns a pointer to the array of labels if it succeeds, or the null pointer
 * otherwise.
 */
#define zxIDXFileIsLabel(filename)   zxIDXFileIsValid( filename, 1 )
#define zxIDXReadLabelHeader(fp,num) zxIDXReadHeader( fp, 1, num )

bool zxIDXReadLabel(FILE *fp, uint num, ubyte label[]);
ubyte *zxIDXReadLabelFile(const char *filename, uint *num);

__END_DECLS

#endif /* __ZX_IMAGE_IDX_H__ */
