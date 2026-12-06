/*
parallele gitterberchnung

berechne innere Zelle auf bases des mittelwerts ihrer direkten nachbarn
rand ist konstant, zwei uffer

innere zeilen auf threads aufteilen, feste konfigurierbare anzahl von iterationen

*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define ROWS        6
#define COLS        6
#define ITERATIONEN 100000
#define NUM_THREADS 10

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
    printf("\n");
}

// sequenzielle lösung
void seq_iteration(const double *src, double *dst) {
    for (int r = 1; r < ROWS - 1; r++) {
        for (int c = 1; c < COLS - 1; c++) {
            dst[IDX(r, c)] = (src[IDX(r - 1, c)] +
                              src[IDX(r + 1, c)] +
                              src[IDX(r, c - 1)] +
                              src[IDX(r, c + 1)]) / 4.0;
        }
    }

}

// lösung mit thread
// funktion erhält den Werte bereich
void iteration_nicht_sequentiell(const double *src, double *dst, int r_start, int r_end){
    for (int r=r_start; r<r_end; r++){
        for (int c = 1; c < COLS - 1; c++) {
            dst[IDX(r, c)] = (src[IDX(r - 1, c)] +
                              src[IDX(r + 1, c)] +
                              src[IDX(r, c - 1)] +
                              src[IDX(r, c + 1)]) / 4.0;
        }
    }
}

void *worker(void *arg) {
    int id = *(int *)arg;

    // innere Zeilen 1 .. ROWS-2 auf die Threads verteilen
    int innere = ROWS - 2;
    int basis  = innere / NUM_THREADS;
    int rest   = innere % NUM_THREADS;

    int r_start = 1 + id * basis + (id < rest ? id : rest);
    int r_end   = r_start + basis + (id < rest ? 1 : 0);

    iteration_nicht_sequentiell(src, dst, r_start, r_end);
    return NULL;
}

// initialisiere die beiden puffer
void init_program(void) {
    src = malloc(ROWS * COLS * sizeof(double));
    dst = malloc(ROWS * COLS * sizeof(double));
    if (src == NULL || dst == NULL) {
        fprintf(stderr, "Speicher konnte nicht reserviert werden\n");
        exit(1);
    }
    init_grid(src);
    init_grid(dst);   // beide Puffer mit identischen Randwerten
}

// sauber beenden so dass hinterher ein sauberer neustart starten kann
void cleanup_program(void) {
    free(src);
    free(dst);
    src = NULL;
    dst = NULL;
}


int main(void) {
    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];

    // parallele Lösung
    init_program();
    for (int k = 0; k < ITERATIONEN; k++) {
        for (int i = 0; i < NUM_THREADS; i++) {
            ids[i] = i;
            pthread_create(&threads[i], NULL, worker, &ids[i]);
        }
        for (int i = 0; i < NUM_THREADS; i++) {
            pthread_join(threads[i], NULL);   // wartet, bis alle fertig sind
        }

        double *tmp = src;   // Puffer tauschen
        src = dst;
        dst = tmp;
    }

    printf("parallele lösung:\n");
    print_grid(src);
    cleanup_program();

    // sequentielle lösung
    init_program();
    for (int k = 0; k < ITERATIONEN; k++) {
        seq_iteration(src, dst);   // alle inneren Zeilen
        double *tmp = src;                  // Puffer tauschen
        src = dst;
        dst = tmp;
    }
    printf("sequentielle lösung:\n");
    print_grid(src);
    cleanup_program();

    return 0;
}