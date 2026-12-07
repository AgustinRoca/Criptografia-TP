#ifndef UTILS_H
#define UTILS_H
#include <stdio.h>

typedef unsigned char byte_t;

typedef struct {
    size_t offset; // Where the pixels start
    size_t width;
    size_t height;
} bmp_header_t;

int stringEndsWith(const char * str, const char * suffix);

int numberOfFilesInDirectory(const char * directoryPath);

int allFilesAreBmp(char *directoryPath);

// Paths of the regular files in the directory, sorted by name. *filesQty gets how many there are
char ** getFilePathsInDirectory(const char * directoryPath, size_t * filesQty);

void freeFilePaths(char ** paths, size_t filesQty);

// Opens every file, or exits with an error naming the one that failed
FILE ** openFiles(char ** paths, size_t filesQty, const char * mode);

void closeFiles(FILE ** files, size_t filesQty);

// Reads the header of an uncompressed 8-bit BMP and checks that the program supports it: rows without padding
// (width multiple of 4), even dimensions and bottom-up rows. On failure prints why, naming the file, and returns 0
int readBmpHeader(FILE * file, const char * path, bmp_header_t * header);

// Pixels of the 2x2 block blockNumber (blocks numbered left to right, top to bottom), as indexes in the pixel
// stream: top left, top right, bottom left, bottom right
void blockPixels(size_t width, size_t height, size_t blockNumber, size_t pixels[4]);

byte_t getPixel(FILE * file, size_t offset, size_t pixel);

void setPixel(FILE * file, size_t offset, size_t pixel, byte_t byte);

char parity(byte_t byte);

// The pixels of the first blocksQty 2x2 blocks, in the order of blockPixels
byte_t ** getTopLeftBlocks(FILE * file, const bmp_header_t * header, size_t blocksQty);

FILE *fopen_mkdir(const char *path, const char *mode);

void freeBlocks(byte_t ** blocks, size_t blocksQty);

#endif //UTILS_H
