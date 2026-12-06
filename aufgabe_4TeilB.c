/*
parallele gitterberchnung

berechne innere Zelle auf bases des mittelwerts ihrer direkten nachbarn
rand ist konstant, zwei uffer

innere zeilen auf threads aufteilen, feste konfigurierbare anzahl von iterationen

*/

#include <stdio.h>
#include <stdlib.h>

#define ROWS 6
#define COLS 6
#define ITERATIONEN 10

#define IDX(r, c) ((r) * COLS + (c))

double *src;   // wird gelesen
double *dst;   // wird beschrieben

void init_grid(double *g) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            g[IDX(r, c)] = (r == 0) ? 100.0 : 0.0;
        }
    }
}

void print_grid(double *g) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            printf("%7.2f ", g[IDX(r, c)]);
        }
        printf("\n");
    }
}

// sequenzielle lösung
void iteration(const double *src, double *dst) {
    for (int r = 1; r < ROWS - 1; r++) {
        for (int c = 1; c < COLS - 1; c++) {
            dst[IDX(r, c)] = (src[IDX(r - 1, c)] +
                              src[IDX(r + 1, c)] +
                              src[IDX(r, c - 1)] +
                              src[IDX(r, c + 1)]) / 4.0;
        }
    }
    print_grid(src);
}

int main(void) {
    src = malloc(ROWS * COLS * sizeof(double));
    dst = malloc(ROWS * COLS * sizeof(double));

    init_grid(src);
    init_grid(dst);   // beide Puffer mit identischen Randwerten

    for (int k = 0; k < ITERATIONEN; k++) {
        iteration(src, dst);   // alle inneren Zeilen

        double *tmp = src;                  // Puffer tauschen
        src = dst;
        dst = tmp;
    }

    free(src);
    free(dst);
    return 0;
}