#ifndef FFX_MOVIE_DISPLAY_H
#define FFX_MOVIE_DISPLAY_H

/* YCbCr macroblocks before IPU colour conversion, destination in GS scanlines. */
void ffxMovieUpload(const void *blocks, int columns, int rows, int y, int first);
/* Active FMV letterbox crop in movie scanlines. Returns 1 while a movie is playing. */
int ffxMovieCrop(int *top, int *bottom, int *movieW, int *movieH);

#endif
