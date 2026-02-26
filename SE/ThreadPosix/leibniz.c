#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

#define N_MAX 100000000
#define NT_MAX 32

long double sum = 0.0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// Structure pour définir la plage de calcul pour chaque thread
typedef struct {
    int a;
    int b;
} range_t;

// Fonction exécutée par chaque thread pour calculer une partie de la série de Leibniz
void *leibniz(void *arg) {
    range_t *range = (range_t *)arg;
    unsigned long long n;
    long double sign = (range->a % 2 == 0) ? 1.0 : -1.0;
    long double temp = 0.0;
    // Calcul de la partie de la série pour la plage définie [a; b[
    for (n = range->a; n < range->b; n++, sign = -sign)
        temp += sign / (2.0 * n + 1.0);

    /* protection à la concurrence */
    pthread_mutex_lock(&mutex);
    sum += temp;
    pthread_mutex_unlock(&mutex);
    return NULL;
}

void simple_sum() {
    unsigned long long n;
    long double sign = 1.0;
    for (n = 0; n < N_MAX; n++, sign = -sign)
        sum += sign / (2.0 * n + 1.0);
}

/* Fonction qui retourne le temps prit avec nt threads*/
double run_threaded(int nt) {
    int i;
    int step = N_MAX / nt;
    pthread_t tids[NT_MAX];
    range_t ranges[NT_MAX];
    struct timespec start, end;

    sum = 0.0;
    // initialisation des threads et mesure du temps
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (i = 0; i < nt; i++) {
        ranges[i].a = i * step;
        ranges[i].b = (i == nt - 1) ? N_MAX : (i + 1) * step;
        pthread_create(&tids[i], NULL, leibniz, &ranges[i]);
    }
    // lancement des threads
    for (i = 0; i < nt; i++) {
        pthread_join(tids[i], NULL);
    }
    // fin de l'exécution des threads et mesure du temps
    clock_gettime(CLOCK_MONOTONIC, &end);
    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

int main() {
    struct timespec start, end;
    double time_simple, time_threads;
    int nt;

    // Version simple (itérative)
    sum = 0.0;
    clock_gettime(CLOCK_MONOTONIC, &start);
    simple_sum();
    clock_gettime(CLOCK_MONOTONIC, &end);
    time_simple = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("=== Version simple ===\n");
    printf("estimate pi = %.20Lf\n", 4.0 * sum);
    printf("temps: %.6f secondes\n\n", time_simple);

    // Test avec différents nombres de threads
    printf("=== Benchmark multi-threads (2 à 16) ===\n");
    printf("%-10s %-15s %-10s\n", "Threads", "Temps (s)", "Speedup");
    printf("------------------------------------------\n");

    for (nt = 2; nt <= 16; nt++) {
        time_threads = run_threaded(nt);
        printf("%-10d %-15.6f %-10.2fx\n", nt, time_threads, time_simple / time_threads);
    }

    return 0;
}

/* Resultats obtenus sur mon PC portable:

=== Version simple ===
estimate pi = 3.14159264358979407840
temps: 1.304932 secondes

=== Benchmark multi-threads (2 à 16) ===
Threads    Temps (s)       Speedup
------------------------------------------
2          0.741473        1.76      x
3          0.457165        2.85      x
4          0.360064        3.62      x
5          0.299342        4.36      x
6          0.247757        5.27      x
7          0.218808        5.96      x
8          0.231411        5.64      x
9          0.254147        5.13      x
10         0.258767        5.04      x
11         0.243605        5.36      x
12         0.212974        6.13      x
13         0.210803        6.19      x
14         0.202047        6.46      x
15         0.215430        6.06      x
16         0.220409        5.92      x

On remarque que le gain de vitesse augmente jusqu'à 7 ou 8 threads, 
puis il se stabilise et même diminue légèrement au-delà.

La raison de cela est que mon processeur possède 8 cœurs logiques, ce qui explique pourquoi 
le gain de vitesse s'arrête à 7 ou 8 threads. Jusque-là, chaque thread 
a son propre "moteur" pour calculer. Au-delà, les threads doivent se partager 
les mêmes cœurs et s'attendre les uns les autres. Créer plus de threads 
que de cœurs réels n'apporte donc plus de puissance, mais rajoute de la
gestion inutile pour l'ordinateur.


Résultats obtenus sur mon PC de bureau:
*/