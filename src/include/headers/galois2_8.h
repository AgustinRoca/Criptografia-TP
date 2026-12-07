#ifndef GALOIS_2_8_H
#define GALOIS_2_8_H

// Aritmética en GF(2^8) con el polinomio x^8 + x^6 + x^5 + x + 1

int sum(int a, int b);

int multiply(int a, int b);

// El inverso multiplicativo de a, o 0 si a es 0
int inverse(int a);

#endif // GALOIS_2_8_H
