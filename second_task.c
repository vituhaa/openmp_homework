#include <stdio.h>
#include <math.h>
#include <omp.h>
#include <time.h>
#include <stdlib.h>

int main(int argc, char** argv){
    if (argc != 3)
    {
        printf("Error: wrong number of arguments\n");
        return 1;
    }
    int n = strtol(argv[1], NULL, 10);
    int thread_count = strtol(argv[2], NULL, 10);

    int blocks = n / thread_count;
    int tail = n % thread_count;

    srand(time(NULL));

    // прагмы параллельные
    // у каждого потока свой локальный счётчик будет объявлен
    // функция будет знать про этот счётчик
    int all_circle_points = 0;
    
    #pragma omp parallel num_threads(thread_count)
    {
        int my_rank = omp_get_thread_num();

        int thread_circle_points = routine(my_rank, blocks, tail);

        #pragma omp atomic
        all_circle_points += thread_circle_points;
    }
    double pi = 4.0 * (double)all_circle_points / (double)n;
    printf("%f\n", pi);
    return 0;
}