#include <stdio.h>
#include <omp.h>
#include <time.h>
#include <stdlib.h>
#include <stdint.h>

// структура для точек
typedef struct {
    double x;
    double y;
} Points;

// структура для многоугольника 
typedef struct {
    Points *vertexes;
    long long count;
} Hull;

// структура для касательных
typedef struct {
    long long left;
    long long right;
} Tangent;

// для генерации входящих точек числами от 1 до 10
double random_generator(void){
    return 1.0 + ((double)rand() / (double)RAND_MAX) * 9.0;
}

// понадобится для сортировки чисел в qsort
int compare(const void *_a, const void *_b){
    Points *a = (Points *) _a;
    Points *b = (Points *) _b;
    if (b->x < a->x) return 1; // сравнение иксов точек
    if (b->x > a->x) return -1;
    return 0;
}

// определяет где находится точка c относительно прямой ab
// orientation > 0: c слева/сверху
// orientation = 0 : a b c лежат на одной прямой
// orientation < 0: с справа/снизу
long double orientation(Points a, Points b, Points c){
    return ((long double)b.x - a.x) * ((long double)c.y - a.y) - ((long double)b.y - a.y) * ((long double)c.x - a.x);
}

// поиск самой правой вершины оболочки
long long rightmost_index(Hull hull){
    long long index = 0;
    for (long long i = 1; i < hull.count; i++){
        if (compare(&hull.vertexes[i], &hull.vertexes[index]) > 0){
            index = i;
        }
    }

    return index;
}

// поиск касательных
Tangent find_tangent(Hull left, Hull right, int top){
    long long l = rightmost_index(left); // крайняя правая в левом подмножестве - старт
    long long right_end = rightmost_index(right); // крайняя правая в правом подмножестве
    long long r = 0;

    int side;
    if (top == 0){
        side = -1; // низ
    } 
    else{
        side = 1; // верх
    }

    int changed = 1;

    // поиск касательных для двух оболочек, пока сдвигаем касательную
    while (changed){
        changed = 0;

        if (l != 0){
            long long next;

            if (top){
                next = (l + 1) % left.count;
            }
            else{
                next = (l - 1 + left.count) % left.count;
            }

            if (side * orientation(left.vertexes[l], right.vertexes[r], left.vertexes[next]) >= 0){
                l = next;
                changed = 1;
            }
        }

        if (r != right_end){
            long long next;

            if (top){
                next = (r - 1 + right.count) % right.count;
            }
            else{
                next = (r + 1) % right.count;
            }

            if (side * orientation(left.vertexes[l], right.vertexes[r], right.vertexes[next]) >= 0){
                r = next;
                changed = 1;
            }
        }
    }

    Tangent result = {l, r};
    return result;
}


Hull merge_hulls(Hull left, Hull right){
    Hull result = {NULL, 0};

    // верхняя и нижняя касательные, получаем индексы
    Tangent top = find_tangent(left, right, 1);
    Tangent bottom = find_tangent(left, right, 0);

    long long total = left.count + right.count; // всех точек оболочки для левого и правого подмножеств
    result.vertexes = malloc(total * sizeof(Points));

    long long k = 0;
    long long i = 0;

    // проходимся по левой дуге от 0 до bottom.left
    while (1){
        result.vertexes[k++] = left.vertexes[i];

        if (i == bottom.left){
            break;
        }

        i = (i + 1) % left.count;
    }

    i = bottom.right;
    // проходимся по правой дуге от bottom.right до top.right
    while (1){
        result.vertexes[k++] = right.vertexes[i];

        if (i == top.right){
            break;
        }

        i = (i + 1) % right.count;
    }

    i = top.left;
    // проходимся по левой дуге от top.left до 0
    while (i != 0){
        result.vertexes[k++] = left.vertexes[i];
        i = (i + 1) % left.count;
    }

    result.count = k;
    free(left.vertexes);
    free(right.vertexes);
    return result;
}


Hull preparata_hong(Points *vertexes, long long left, long long right){
    long long n = right - left;

    Hull empty = {NULL, 0};

    // случай если количество точек 1 или 2
    if (n <= 2){
        Hull result;
        result.vertexes = malloc(n * sizeof(Points));
        for (long long i = 0; i < n; i ++){
            result.vertexes[i] = vertexes[left + i];
        }
        result.count = n;
        return result;
    }

    long long middle = left + n / 2;

    Hull leftHull = {NULL, 0};
    Hull rightHull = {NULL, 0};

    #pragma omp task shared(leftHull) if (n > 1000)
    {
        leftHull = preparata_hong(vertexes, left, middle);
    }

    #pragma omp task shared(rightHull) if (n > 1000)
    {
        rightHull = preparata_hong(vertexes, middle, right);
    }

    #pragma omp taskwait

    return merge_hulls(leftHull, rightHull);
}


int main(int argc, char** argv){
    if (argc != 3)
    {
        printf("Error: wrong number of arguments\n");
        return 1;
    }

    // входные точки и потоки
    long long n = strtol(argv[1], NULL, 10);
    int thread_count = strtol(argv[2], NULL, 10);

    omp_set_dynamic(0);
    // omp_set_num_threads(thread_count);

    // массив для хранения точек
    Points *arr = malloc(n * sizeof(Points));

    // генерация координат с рандомными числами
    srand(time(NULL));
    for (int i = 0; i < n; i++){
        arr[i].x = random_generator();
        arr[i].y = random_generator();
    }

    qsort(arr, n, sizeof(arr[0]), compare);

    // вывод отсортированных точек в файл
    FILE *f = fopen("output.txt", "w");
    for (int i = 0; i < n; i++){
        fprintf(f, "%f %f\n", arr[i].x, arr[i].y);
    }

    fclose(f);
    
    // построение многоугольника
    Hull result = {NULL, 0};

    // замеры времени работы
    double start_time = omp_get_wtime();
    #pragma omp parallel num_threads(thread_count) default(none) shared(arr, n, result)
    {
        #pragma omp single
        {
            result = preparata_hong(arr, 0, n);
        }
    }
    double end_time = omp_get_wtime();
    printf("%lld,", n);
    printf("%d,", thread_count);
    printf("%f\n", end_time - start_time);

    // запись точек в файл многоугольника 
    FILE *hull_output = fopen("hull.txt", "w");
    for (long long i = 0; i < result.count; i++){
        fprintf(hull_output, "%.10f %.10f\n", result.vertexes[i].x, result.vertexes[i].y);
    }
    fclose(hull_output);

    free(arr);
    free(result.vertexes);

    return 0;
}