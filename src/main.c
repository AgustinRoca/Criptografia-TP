#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include "headers/utils.h"
#include "headers/distribuir.h"
#include "headers/recuperar.h"

#define MIN_K 4
#define MAX_K 6
#define MAX_CARRIERS 256 // X tiene que ser distinto en cada sombra, y es un byte

// Prototypes
static void showHelp();


int main(int argc, const char *argv[]) {
    if(argc == 2 && strcmp(argv[1],"--help") == 0) {
        showHelp();
        return EXIT_SUCCESS;
    }
    if(argc != 5) {
        fprintf(stderr, "Se esperan 4 parámetros.\nVease la opción --help para ver cómo invocar al programa.\n");
        return EXIT_FAILURE;
    }
    // Tenemos los 4 parámetros
    const int distribute = strcmp(argv[1], "d") == 0;
    if(!distribute && strcmp(argv[1], "r") != 0) {
        fprintf(stderr, "Mal uso del programa.\nVease la opción --help para ver cómo invocar al programa.\n");
        return EXIT_FAILURE;
    }

    char * end;
    errno = 0;
    const long k = strtol(argv[3], &end, 10);
    if(errno != 0 || end == argv[3] || *end != '\0' || k < MIN_K || k > MAX_K){
        fprintf(stderr, "K debe ser un número entre %d y %d\n", MIN_K, MAX_K);
        return EXIT_FAILURE;
    }

    // Verificamos que el archivo sea de extensión .bmp
    if(!stringEndsWith(argv[2], ".bmp")) {
        fprintf(stderr, "El nombre del archivo debe ser de formato \"nombre.bmp\"\n");
        return EXIT_FAILURE;
    }

    // Verificamos que el directorio exista
    char directory_path[PATH_MAX];
    if (argv[4][0] == '/') {
        directory_path[0] = '\0';
    } else {
        if (getcwd(directory_path, sizeof(directory_path)) == NULL) {
            perror("getcwd()");
            return EXIT_FAILURE;
        }
        strcat(directory_path, "/");
    }
    if (strlen(directory_path) + strlen(argv[4]) >= sizeof(directory_path)) {
        fprintf(stderr, "El path del directorio es demasiado largo\n");
        return EXIT_FAILURE;
    }
    struct stat sb;
    strcat(directory_path, argv[4]);
    if (stat(directory_path, &sb) != 0 || !S_ISDIR(sb.st_mode)) {
        fprintf(stderr, "El directorio provisto debe existir\n");
        return EXIT_FAILURE;
    }

    // Verificamos que el directorio contenga k archivos
    const int filesQty = numberOfFilesInDirectory(directory_path);
    if(k > filesQty) {
        fprintf(stderr, "El directorio \"%s\" debe tener al menos %ld archivos\n", argv[4], k);
        return EXIT_FAILURE;
    }
    if(distribute && filesQty > MAX_CARRIERS) {
        fprintf(stderr, "El directorio \"%s\" tiene %d archivos, y se pueden usar a lo sumo %d\n", argv[4], filesQty, MAX_CARRIERS);
        return EXIT_FAILURE;
    }

    // Verificamos que todos los archivos sean de extensión .bmp
    if(!allFilesAreBmp(directory_path)) {
        fprintf(stderr, "Error: todos los archivos del directorio \"%s\" deben ser del tipo .bmp\n", argv[4]);
        return EXIT_FAILURE;
    }

    // Ejecutamos distribuir() o recuperar() segun corresponda
    if(distribute) {
        distribuir(argv[2], (size_t) k, argv[4]);
    } else {
        recuperar(argv[2], (size_t) k, argv[4]);
    }

    return EXIT_SUCCESS;
}

static void showHelp() {
    printf("\nEl programa debe recibir como parámetros (EN EL SIGUIENTE ORDEN):\n\n");
    printf("\t. d : indica que se va a distribuir una imagen secreta en otras imágenes\n\n");
    printf("\t. r : indica que se va a recuperar una imagen secreta a partir de otras imágenes\n\n");
    printf("\t\tNOTA: los parámetros d y r no pueden ingresarse al mismo tiempo\n\n");
    printf("\t. imagenSecreta : Corresponde al nombre de un archivo de extensión .bmp. En el caso de que se haya elegido la opción (d) este archivo debe existir ya que es la imagen a ocultar y debe ser una imagen en blanco y negro (8 bits por pixel) Si se eligió la opción (r) este archivo será el archivo de salida, con la imagen secreta revelada al finalizar el programa.\n\n");
    printf("\t. Número k : El número corresponde a la cantidad mínima de sombras necesarias para recuperar el secreto en un esquema (k, n).\n\n");
    printf("\t. directorio : El directorio donde se encuentran las imágenes en las que se distribuirá el secreto (en el caso de que se haya elegido la opción (d)), o donde están las imágenes que contienen oculto el secreto ( en el caso de que se haya elegido la opción (r)). Debe contener imágenes de extensión .bmp, de 8 bits por pixel, de igual tamaño que la imagen secreta. Además, deberá verificarse que existan por lo menos k imágenes en el directorio.\n\n");
    printf("EJEMPLOS:\n");
    printf("1) Distribuir la imagen “Albert.bmp” según esquema (4,8) guardando las sombras en imágenes del directorio “color280x440”:\n");
    printf("\t./ss  d  Albert.bmp  4  color280x440/\n");
    printf("2) Recuperar la imagen “secreto.bmp”, en un esquema (4,8) buscando imágenes en el directorio “color280x440/”\n");
    printf("\t./ss r secreto.bmp 4 color280x440/\n\n");
}
