#include <stdio.h>
#include <omp.h>
#include <math.h>
#include <mkl.h>
#include <mkl_vsl.h>

// 1. Задать в аргументах командной строки: thread_count, n - кол-во случайных чисел, S0 - начальная цена акции,
// K - цена исполнения опциона, T - срок выплаты (в годах), r - процентная ставка [0:1], sigma - ставка дивиденда
// 2. Аналитический расчёт C по формуле Блэка–Шоулса
// 3. Определить, сколько чисел будет обрабатывать один поток
// 4. Сгенерировать равномерно распределённое число
// 5. Перевести его в стандартное нормальное распределение
// 6. Посчитать сумму f_z(i) для каждого потока
// 7. Сделать формулу
// 8. Сравнить значения с аналитическим расчётом

double standart_normal_distribution(double x)
{
    return 0.5 * erfc(-x / sqrt(2.0));
} 

double calc_black_scholes(double S0, double K, double T, double r, double sigma)
{
    double d1 = (log(S0/K) + (r + sigma * sigma / 2.0) * T) / sigma * sqrt(T);
    double d2 = d1 - sigma * sqrt(T);
    double C = S0 * standart_normal_distribution(d1) - K * exp(-r * T) * standart_normal_distribution(d2);
    return C;
}

double calc_f_mcg59(int my_rank, long long blocks, long long tail, double S0, double K, double T, double r, double sigma)
{
    long long numbers = blocks + (my_rank < tail ? 1 : 0); // сколько чисел будет обрабатывать один поток конкретный
    long long start = blocks * my_rank + (my_rank < tail ? my_rank : tail);
    double *z = (double *)malloc(numbers * sizeof(double));
    
    VSLStreamStatePtr stream;
    vslNewStream(&stream, VSL_BRNG_MCG59, 12345);
    vslSkipAheadStream(stream, start);
    vdRngGaussian(VSL_RNG_METHOD_GAUSSIAN_ICDF, stream, (MKL_INT)numbers, z, 0.0, 1.0);

    double local_sum = 0.0;

    for (long long i = 0; i < numbers; i++)
    {
        double f_z = S0 * exp((r - sigma * sigma / 2.0) * T + sigma * sqrt(T) * z[i]);
        if (f_z > K)
        {
            local_sum += (f_z - K);
        }
    }

    free(z);
    vslDeleteStream(&stream);

    return local_sum;
}

double calc_f_sobol(int my_rank, long long blocks, long long tail, double S0, double K, double T, double r, double sigma)
{
    long long numbers = blocks + (my_rank < tail ? 1 : 0); // сколько чисел будет обрабатывать один поток конкретный
    long long start = blocks * my_rank + (my_rank < tail ? my_rank : tail);
    double *z = (double *)malloc(numbers * sizeof(double));
    
    VSLStreamStatePtr stream;
    vslNewStream(&stream, VSL_BRNG_SOBOL, 1);
    vslSkipAheadStream(stream, start);
    vdRngGaussian(VSL_RNG_METHOD_GAUSSIAN_ICDF, stream, (MKL_INT)numbers, z, 0.0, 1.0);

    double local_sum = 0.0;

    for (long long i = 0; i < numbers; i++)
    {
        double f_z = S0 * exp((r - sigma * sigma / 2.0) * T + sigma * sqrt(T) * z[i]);
        if (f_z > K)
        {
            local_sum += (f_z - K);
        }
    }

    free(z);
    vslDeleteStream(&stream);

    return local_sum;
}

double calc_C_estimate(double sum, double r, double T, long long n)
{
    double result = exp(-r*T) * (sum / (double)n);
    return result;
}

int main(int argc, char** argv)
{
    if (argc != 8)
    {
        printf("Error: wrong number of arguments\n");
        return 1;
    }

    long long thread_count = strtol(argv[1], NULL, 10);
    long long n = strtol(argv[2], NULL, 10);
    double S0 = atof(argv[3]);
    double K = atof(argv[4]);
    double T = atof(argv[5]);
    double r = atof(argv[6]);
    double sigma = atof(argv[7]);

    double C_black_sholes = calc_black_scholes(S0, K, T, r, sigma);
    //printf("C (Black-Sholes) = %.8f\n", C_black_sholes);

    long long blocks = n / thread_count;
    long long tail = n % thread_count;

    double total_sum_mcg59 = 0.0;
    double total_sum_sobol = 0.0;

    double t1 = omp_get_wtime();
    #pragma omp parallel num_threads(thread_count)
    {
        int my_rank = omp_get_thread_num();

        double thread_sum_mcg59 = calc_f_mcg59(my_rank, blocks, tail, S0, K, T, r, sigma);

        #pragma omp atomic
        total_sum_mcg59 += thread_sum_mcg59;
    }

    double C_mcg59 = calc_C_estimate(total_sum_mcg59, r, T, n);
    double time_mcg59 = omp_get_wtime() - t1;
    //printf("C (Monte-Carlo + MCG59) = %.8f\n", C_mcg59);
    double error_mcg59 = fabs(C_black_sholes - C_mcg59);
    //printf("|C-C_estimate| = %.8f\n", error_mcg59);
    //printf("Time = %.8f\n", time_mcg59);

    double t2 = omp_get_wtime();
    #pragma omp parallel num_threads(thread_count)
    {
        int my_rank = omp_get_thread_num();

        double thread_sum_sobol = calc_f_sobol(my_rank, blocks, tail, S0, K, T, r, sigma);

        #pragma omp atomic
        total_sum_sobol += thread_sum_sobol;
    }

    double C_sobol = calc_C_estimate(total_sum_sobol, r, T, n);
    double time_sobol = omp_get_wtime() - t2;
    //printf("C (Monte-Carlo + Sobol) = %.8f\n", C_sobol);
    double error_sobol = fabs(C_black_sholes - C_sobol);
    //printf("|C-C_estimate| = %.8f\n", error_sobol);
    //printf("Time = %.8f\n", time_sobol);
    printf("threads=%lld; n=%lld; S0=%.2f; K=%.2f; T=%.2f; r=%.2f; sigma=%.2f; "
       "C_bs=%.8f; C_mcg=%.8f; err_mcg=%.8f; time_mcg=%.6f; "
       "C_sobol=%.8f; err_sobol=%.8f; time_sobol=%.6f\n",
       thread_count, n, S0, K, T, r, sigma,
       C_black_sholes,
       C_mcg59, error_mcg59, time_mcg59,
       C_sobol, error_sobol, time_sobol);
}