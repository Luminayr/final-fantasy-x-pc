#ifndef FFX_MOVIE_DISPLAY_H
#define FFX_MOVIE_DISPLAY_H

/* YCbCr macroblocks before IPU colour conversion, destination in GS scanlines. */
void ffxMovieUpload(const void *blocks, int columns, int rows, int y, int first);

#endif
