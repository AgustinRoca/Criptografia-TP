#include <stdio.h>
#include <stdlib.h>
#include "headers/recuperar.h"
#include "headers/utils.h"
#include "headers/galois2_8.h"

// Funciones auxiliares
static void interpolate(const byte_t * xs, const byte_t * ys, size_t k, byte_t * coefficients);
static byte_t lagrangeAtZero(const byte_t * xs, const byte_t * ys, size_t pointsQty);

void recuperar(const char * nombreImagenSecreta, size_t k, const char *nombreDirectorio) {
    size_t filesQty;
    char ** paths = getFilePathsInDirectory(nombreDirectorio, &filesQty);
    FILE ** files = openFiles(paths, filesQty, "rb");
    bmp_header_t * headers = malloc(filesQty * sizeof(*headers));
    if(headers == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    for (size_t fileNumber = 0; fileNumber < filesQty; fileNumber++) {
        if(!readBmpHeader(files[fileNumber], paths[fileNumber], &headers[fileNumber])) {
            exit(EXIT_FAILURE);
        }
        if(headers[fileNumber].width != headers[0].width || headers[fileNumber].height != headers[0].height) {
            fprintf(stderr, "Todas las sombras deben medir lo mismo: \"%s\" mide %zux%zu y \"%s\" %zux%zu\n",
                    paths[0], headers[0].width, headers[0].height,
                    paths[fileNumber], headers[fileNumber].width, headers[fileNumber].height);
            exit(EXIT_FAILURE);
        }
    }

    // Bloques de k pixeles del secreto; el ultimo puede estar incompleto
    size_t pixelsQty = headers[0].width * headers[0].height;
    size_t blockQty = (pixelsQty + k - 1) / k;

    // Los pares (X, F(X)) de cada sombra, y si pasan la verificacion de paridad. El bloque b de la sombra f esta en f * blockQty + b
    byte_t * x = malloc(filesQty * blockQty);
    byte_t * fx = malloc(filesQty * blockQty);
    char * valid = malloc(filesQty * blockQty);
    byte_t * secreto = malloc(blockQty * k);
    if(x == NULL || fx == NULL || valid == NULL || secreto == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    for (size_t camuflageFile = 0; camuflageFile < filesQty; camuflageFile++) {
        size_t discarded = 0;
        byte_t ** camuflageBlocks = getTopLeftBlocks(files[camuflageFile], &headers[camuflageFile], blockQty);
        for (size_t blockNumber = 0; blockNumber < blockQty; blockNumber++)
        {
            const byte_t * block = camuflageBlocks[blockNumber];
            byte_t fxInBlock = (byte_t) (((block[1] & 0x07) << 5) | ((block[2] & 0x07) << 2) | (block[3] & 0x03));
            size_t i = camuflageFile * blockQty + blockNumber;
            x[i] = block[0];
            fx[i] = fxInBlock;
            valid[i] = parity(fxInBlock) == ((block[3] >> 2) & 1);
            if(!valid[i]) {
                discarded++;
            }
        }
        freeBlocks(camuflageBlocks, blockQty);
        if(discarded > 0) {
            fprintf(stderr, "Aviso: la sombra \"%s\" no pasa la verificación de paridad en %zu de %zu bloques\n",
                    paths[camuflageFile], discarded, blockQty);
        }
    }

    // Cada bloque se recupera con las primeras k sombras que pasan la verificacion. Si no hay k, se completan con las
    // que no la pasan: puede ser una sombra alterada, pero tambien una que no trae el bit de paridad
    size_t unverifiedBlocks = 0;
    byte_t xs[k];
    byte_t ys[k];
    for (size_t blockNumber = 0; blockNumber < blockQty; blockNumber++) {
        size_t chosen = 0;
        int usedUnverified = 0;
        for (int wanted = 1; wanted >= 0 && chosen < k; wanted--) {
            for (size_t file = 0; file < filesQty && chosen < k; file++) {
                size_t i = file * blockQty + blockNumber;
                if(valid[i] == wanted) {
                    xs[chosen] = x[i];
                    ys[chosen] = fx[i];
                    chosen++;
                    usedUnverified |= !wanted;
                }
            }
        }
        if(usedUnverified) {
            unverifiedBlocks++;
        }
        interpolate(xs, ys, k, secreto + blockNumber * k);
    }
    if(unverifiedBlocks > 0) {
        fprintf(stderr, "Aviso: en %zu de %zu bloques no hay %zu sombras que pasen la verificación de paridad; "
                        "se usaron igual y el secreto puede no ser correcto\n", unverifiedBlocks, blockQty, k);
    }

    FILE * secret = fopen_mkdir(nombreImagenSecreta, "wb");
    if(secret == NULL)
    {
        perror(nombreImagenSecreta);
        exit(EXIT_FAILURE);
    }

    // El encabezado y la paleta se copian de la primera sombra, con el tamaño del archivo corregido
    size_t offset = headers[0].offset;
    byte_t * header = malloc(offset);
    if(header == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    fseek(files[0], 0, SEEK_SET);
    if(fread(header, 1, offset, files[0]) != offset) {
        fprintf(stderr, "No se pudo leer el encabezado de \"%s\"\n", paths[0]);
        exit(EXIT_FAILURE);
    }
    size_t fileSize = offset + pixelsQty;
    for (size_t byte = 0; byte < 4; byte++) {
        header[2 + byte] = (fileSize >> (8 * byte)) & 0xFF;
    }
    if(fwrite(header, 1, offset, secret) != offset || fwrite(secreto, 1, pixelsQty, secret) != pixelsQty
       || fclose(secret) != 0) {
        perror(nombreImagenSecreta);
        exit(EXIT_FAILURE);
    }

    free(header);
    free(secreto);
    free(valid);
    free(fx);
    free(x);
    free(headers);
    closeFiles(files, filesQty);
    freeFilePaths(paths, filesQty);
}

// Coeficientes del polinomio de grado k-1 que pasa por los k puntos (xs[i], ys[i]), con los xs distintos.
// a0 = P(0), por Lagrange. Despues P1(x) = (P(x) - a0) / x tiene grado k-2 y a1 = P1(0), y asi sucesivamente.
// Como hay que dividir por x, desde a1 se usan solo los puntos con x distinto de 0 (hay a lo sumo uno con x = 0)
static void interpolate(const byte_t * xs, const byte_t * ys, size_t k, byte_t * coefficients) {
    coefficients[0] = lagrangeAtZero(xs, ys, k);
    byte_t px[k];
    byte_t py[k];
    size_t nonZero = 0;
    for (size_t i = 0; i < k; i++) {
        if(xs[i] != 0) {
            px[nonZero] = xs[i];
            py[nonZero] = ys[i];
            nonZero++;
        }
    }
    for (size_t r = 1; r < k; r++) {
        for (size_t i = 0; i < nonZero; i++) {
            py[i] = multiply(sum(py[i], coefficients[r - 1]), inverse(px[i]));
        }
        size_t pointsQty = k - r < nonZero ? k - r : nonZero; // Solo con sombras alteradas puede haber menos
        coefficients[r] = lagrangeAtZero(px, py, pointsQty);
    }
}

// P(0) para el polinomio de grado pointsQty-1 que pasa por los puntos: suma de y_i * prod_{q != i} x_q / (x_i - x_q)
static byte_t lagrangeAtZero(const byte_t * xs, const byte_t * ys, size_t pointsQty) {
    byte_t ans = 0;
    for (size_t i = 0; i < pointsQty; i++) {
        byte_t term = ys[i];
        for (size_t q = 0; q < pointsQty && term != 0; q++) {
            if(q != i) {
                term = multiply(term, multiply(xs[q], inverse(sum(xs[i], xs[q]))));
            }
        }
        ans = sum(ans, term);
    }
    return ans;
}
