#include <stdio.h>
#include <omp.h>
#include <time.h>
#include <stdlib.h>

typedef struct {
    double x;
    double y;
} Coords;

double random_generator(void){
    return 1.0 + ((double)rand() / (double)RAND_MAX) * 9.0;
}

int compare(const void *_a, const void *_b){
    Coords *a = (Coords *) _a;
    Coords *b = (Coords *) _b;
    if (b->x < a->x) return 1;
    if (b->x > a->x) return -1;
    return 0;
}

int main(int argc, char** argv){
    if (argc != 3)
    {
        printf("Error: wrong number of arguments\n");
        return 1;
    }

    long long n = strtol(argv[1], NULL, 10);
    int thread_count = strtol(argv[2], NULL, 10);

    int blocks = n / thread_count;
    int tail = n % thread_count;

    srand(time(NULL));

    Coords arr[n];

    for (int i = 0; i < n; i++){
        arr[i].x = random_generator();
        arr[i].y = random_generator();
    }

    printf("Coords:\n");
    for (int i = 0; i < n; i++){
        printf("%f %f\n", arr[i].x, arr[i].y);
    }

    qsort(arr, n, sizeof(arr[0]), compare);

    // printf("\nSorted coords:\n");
    // for (int i = 0; i < n; i++){
    //     printf("%f %f\n", arr[i].x, arr[i].y);
    // }

    // вывод точек в файл
    FILE *f = fopen("output.txt", "w");
    if (f == NULL){
        printf("Ошибка открытия файла \n");
    }

    for (int i = 0; i < n; i++){
        fprintf(f, "%f %f\n", arr[i].x, arr[i].y);
    }

    fclose(f);
    //
    return 0;
}