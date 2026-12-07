#define _DEFAULT_SOURCE
#include <string.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <sys/stat.h>
#include "headers/utils.h"

#define SIGNATURE_POSITION 0
#define OFFSET_POSITION 10
#define OFFSET_SIZE 4
#define DIB_HEADER_SIZE_POSITION 14
#define DIB_HEADER_SIZE_SIZE 4
#define MIN_DIB_HEADER_SIZE 40 // BITMAPINFOHEADER
#define WIDTH_POSITION 18
#define WIDTH_SIZE 4
#define HEIGHT_POSITION 22
#define HEIGHT_SIZE 4
#define BITS_PER_PIXEL_POSITION 28
#define BITS_PER_PIXEL_SIZE 2
#define COMPRESSION_POSITION 30
#define COMPRESSION_SIZE 4
#define HEADER_SIZE 54

#define CHUNK 5

// Funciones auxiliares
unsigned int byteArrayToUint(byte_t array[4]);
unsigned int readLittleEndian(FILE * file, size_t bytesQty);
unsigned int readField(FILE * file, long position, size_t bytesQty);
char * getFullName(const char * directory, const char * filename);
void rek_mkdir(char *path);

int stringEndsWith(const char * str, const char * suffix) {
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    return
            (str_len >= suffix_len) &&
            (0 == strcmp(str + (str_len-suffix_len), suffix));
}

int numberOfFilesInDirectory(const char * directoryPath) {
    size_t file_count;
    char ** paths = getFilePathsInDirectory(directoryPath, &file_count);
    freeFilePaths(paths, file_count);
    return (int) file_count;
}

static int comparePaths(const void * a, const void * b) {
    return strcmp(*(char * const *) a, *(char * const *) b);
}

char ** getFilePathsInDirectory(const char * directoryPath, size_t * filesQty) {
    char ** paths = NULL;
    *filesQty = 0;
    struct dirent * entry;

    DIR * dirp = opendir(directoryPath);
    if(dirp == NULL) {
        perror(directoryPath);
        exit(EXIT_FAILURE);
    }
    while ((entry = readdir(dirp)) != NULL) {
        char * path = getFullName(directoryPath, entry->d_name);
        struct stat sb;
        // stat instead of d_type: some file systems report every entry as DT_UNKNOWN
        if(stat(path, &sb) == 0 && S_ISREG(sb.st_mode)) {
            if(*filesQty % CHUNK == 0) {
                paths = realloc(paths, (*filesQty + CHUNK) * sizeof(*paths));
                if(paths == NULL) {
                    perror("realloc");
                    exit(EXIT_FAILURE);
                }
            }
            paths[(*filesQty)++] = path;
        } else {
            free(path);
        }
    }
    closedir(dirp);
    // readdir's order depends on the file system
    if(*filesQty > 0) {
        qsort(paths, *filesQty, sizeof(*paths), comparePaths);
    }
    return paths;
}

void freeFilePaths(char ** paths, size_t filesQty) {
    for(size_t i = 0; i < filesQty; i++) {
        free(paths[i]);
    }
    free(paths);
}

FILE ** openFiles(char ** paths, size_t filesQty, const char * mode) {
    FILE ** files = malloc(filesQty * sizeof(*files));
    if(files == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    for(size_t i = 0; i < filesQty; i++) {
        files[i] = fopen(paths[i], mode);
        if(files[i] == NULL) {
            perror(paths[i]);
            exit(EXIT_FAILURE);
        }
    }
    return files;
}

int allFilesAreBmp(char *directoryPath) {
    struct dirent * entry;

    DIR * dirp = opendir(directoryPath);
    if(dirp == NULL) {
        perror("opendir");
        exit(EXIT_FAILURE);
    }

    while ((entry = readdir(dirp)) != NULL) {
        if(strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0){
            continue;
        }
        if(!stringEndsWith(entry->d_name, ".bmp")) {
            closedir(dirp);
            return 0; // Failure
        }
    }
    closedir(dirp);
    return 1; // Success
}

unsigned int byteArrayToUint(byte_t array[4]){
    unsigned int answer = 0;
    unsigned int base = 1;
    for (size_t byte = 0; byte < 4; byte++, base<<=8)
    {
        answer += array[3-byte] * base;
    }
    return answer;
}

unsigned int readLittleEndian(FILE * file, size_t bytesQty){
    byte_t bytes[4] = {0};
    for (size_t byte = 0; byte < bytesQty; byte++)
    {
        bytes[3 - byte] = fgetc(file); // obtengo el int que esta en formato little endian
    }
    return byteArrayToUint(bytes);
}

unsigned int readField(FILE * file, long position, size_t bytesQty){
    fseek(file, position, SEEK_SET);
    return readLittleEndian(file, bytesQty);
}

int readBmpHeader(FILE * file, const char * path, bmp_header_t * header){
    if(fseek(file, 0, SEEK_END) != 0) {
        perror(path);
        return 0;
    }
    long fileSize = ftell(file);
    fseek(file, SIGNATURE_POSITION, SEEK_SET);
    if(fileSize < HEADER_SIZE || fgetc(file) != 'B' || fgetc(file) != 'M') {
        fprintf(stderr, "\"%s\" no es un archivo BMP\n", path);
        return 0;
    }
    if(readField(file, DIB_HEADER_SIZE_POSITION, DIB_HEADER_SIZE_SIZE) < MIN_DIB_HEADER_SIZE) {
        fprintf(stderr, "\"%s\" usa un encabezado BMP antiguo, que no está soportado\n", path);
        return 0;
    }
    unsigned int bitsPerPixel = readField(file, BITS_PER_PIXEL_POSITION, BITS_PER_PIXEL_SIZE);
    if(bitsPerPixel != 8) {
        fprintf(stderr, "\"%s\" debe tener 8 bits por píxel y tiene %u\n", path, bitsPerPixel);
        return 0;
    }
    if(readField(file, COMPRESSION_POSITION, COMPRESSION_SIZE) != 0) {
        fprintf(stderr, "\"%s\" no debe estar comprimido\n", path);
        return 0;
    }
    unsigned int height = readField(file, HEIGHT_POSITION, HEIGHT_SIZE);
    if(height > INT32_MAX) { // Alto negativo
        fprintf(stderr, "\"%s\" guarda las filas de arriba hacia abajo (alto negativo), y eso no está soportado\n", path);
        return 0;
    }
    header->offset = readField(file, OFFSET_POSITION, OFFSET_SIZE);
    header->width = readField(file, WIDTH_POSITION, WIDTH_SIZE);
    header->height = height;
    if(header->width == 0 || header->height == 0 || header->width % 4 != 0 || header->height % 2 != 0) {
        fprintf(stderr, "\"%s\" mide %zux%zu: el ancho debe ser múltiplo de 4 y el alto par\n", path, header->width, header->height);
        return 0;
    }
    if(header->offset < HEADER_SIZE || header->offset + header->width * header->height > (size_t) fileSize) {
        fprintf(stderr, "\"%s\" está incompleto\n", path);
        return 0;
    }
    return 1;
}

void closeFiles(FILE ** files, size_t filesQty){
    for (size_t i = 0; i < filesQty; i++)
    {
        if(fclose(files[i]) != 0) {
            perror("fclose");
            exit(EXIT_FAILURE);
        }
    }
    free(files);
}

void blockPixels(size_t width, size_t height, size_t blockNumber, size_t pixels[4]){
    size_t blockRow = (2 * blockNumber) / width; // Contando desde arriba de la imagen
    size_t column = (2 * blockNumber) % width;
    // Las filas de un BMP se guardan de abajo hacia arriba
    pixels[0] = width * (height - 1 - 2*blockRow) + column; // Arriba a la izquierda
    pixels[1] = pixels[0] + 1;                              // Arriba a la derecha
    pixels[2] = width * (height - 2 - 2*blockRow) + column; // Abajo a la izquierda
    pixels[3] = pixels[2] + 1;                              // Abajo a la derecha
}

byte_t getPixel(FILE * file, size_t offset, size_t pixel){
    fseek(file, offset + pixel, SEEK_SET);
    return (byte_t) fgetc(file);
}

void setPixel(FILE * file, size_t offset, size_t pixel, byte_t byte){
    fseek(file, offset + pixel, SEEK_SET);
    fputc(byte, file);
}

char * getFullName(const char * directory, const char * filename){
    char * ans = malloc(strlen(directory) + strlen(filename) + 2);
    if(ans == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    strcpy(ans, directory);
    strcat(ans, "/");
    strcat(ans, filename);
    return ans;
}

char parity(byte_t byte){
    char bitsInOne = 0;
    for (size_t i = 0; i < 8; i++, byte >>= 1)
    {
        bitsInOne ^= byte & 1;
    }

    return bitsInOne;
}

byte_t ** getTopLeftBlocks(FILE * file, const bmp_header_t * header, size_t blocksQty){
    byte_t ** blocks = malloc(blocksQty * sizeof(*blocks));
    if(blocks == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    for (size_t blockNumber = 0; blockNumber < blocksQty; blockNumber++)
    {
        size_t pixels[4];
        blockPixels(header->width, header->height, blockNumber, pixels);
        blocks[blockNumber] = malloc(4 * sizeof(**blocks));
        if(blocks[blockNumber] == NULL) {
            perror("malloc");
            exit(EXIT_FAILURE);
        }
        for (size_t i = 0; i < 4; i++) {
            blocks[blockNumber][i] = getPixel(file, header->offset, pixels[i]);
        }
    }

    return blocks;
}

void rek_mkdir(char *path) {
    char *sep = strrchr(path, '/');
    if(sep != NULL) {
        *sep = 0;
        rek_mkdir(path);
        *sep = '/';
    }
    if(mkdir(path, 0755) && errno != EEXIST)
        printf("error while trying to create '%s'\n%s\n", path, strerror(errno));
}

FILE *fopen_mkdir(const char *path, const char *mode) {
    char *sep = strrchr(path, '/');
    if(sep) {
        char *path0 = strdup(path);
        path0[ sep - path ] = 0;
        rek_mkdir(path0);
        free(path0);
    }
    return fopen(path,mode);
}

void freeBlocks(byte_t ** blocks, size_t blocksQty){
    for(size_t block = 0; block < blocksQty; block++){
        free(blocks[block]);
    }
    free(blocks);
}
