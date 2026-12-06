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

int main(void) {
    src = malloc(ROWS * COLS * sizeof(double));
    dst = malloc(ROWS * COLS * sizeof(double));

    init_grid(src);
    init_grid(dst);   // beide Puffer mit identischen Randwerten

    print_grid(src);

    free(src);
    free(dst);
    return 0;
}