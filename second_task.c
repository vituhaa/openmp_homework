#include <stdio.h>
#include <omp.h>
#include <time.h>
#include <stdlib.h>
#include <stdint.h>

#define TASK_THRESHOLD 4096

typedef struct {
    double x;
    double y;
} Points;

typedef struct {
    Points *vertexes;
    long long count;
} Hull;

typedef struct {
    long long left;
    long long right;
} Tangent;

// для генерации входящих точек
double random_generator(void){
    return 1.0 + ((double)rand() / (double)RAND_MAX) * 9.0;
}

int compare(const void *_a, const void *_b){
    Points *a = (Points *) _a;
    Points *b = (Points *) _b;
    if (b->x < a->x) return 1;
    if (b->x > a->x) return -1;
    return 0;
}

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

Tangent find_tangent(Hull left, Hull right, int top){
    long long l = rightmost_index(left);
    long long r = 0;

    long long right_end = rightmost_index(right);

    int side = top ? 1 : -1;
    int changed = 1;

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

    Tangent top = find_tangent(left, right, 1);
    Tangent bottom = find_tangent(left, right, 0);

    long long total = left.count + right.count;

    result.vertexes = malloc(total * sizeof(Points));

    long long k = 0;
    long long i = 0;

    while (1){
        result.vertexes[k++] = left.vertexes[i];

        if (i == bottom.left){
            break;
        }

        i = (i + 1) % left.count;
    }

    i = bottom.right;
    while (1){
        result.vertexes[k++] = right.vertexes[i];

        if (i == top.right){
            break;
        }

        i = (i + 1) % right.count;
    }

    i = top.left;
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

    #pragma omp task shared(leftHull) firstprivate(vertexes, left, middle)
    {
        leftHull = preparata_hong(vertexes, left, middle);
    }

    rightHull = preparata_hong(vertexes, middle, right);

    #pragma omp taskwait

    return merge_hulls(leftHull, rightHull);
}

int main(int argc, char** argv){
    if (argc != 2)
    {
        printf("Error: wrong number of arguments\n");
        return 1;
    }

    long long n = strtol(argv[1], NULL, 10);

    srand(time(NULL));

    Points *arr = malloc(n * sizeof(Points));

    for (int i = 0; i < n; i++){
        arr[i].x = random_generator();
        arr[i].y = random_generator();
    }

    printf("Points:\n");
    for (int i = 0; i < n; i++){
        printf("%f %f\n", arr[i].x, arr[i].y);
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

    double start_time = omp_get_wtime();

    #pragma omp parallel
    {
        #pragma omp single
        {
            result = preparata_hong(arr, 0, n);
        }
    }

    double end_time = omp_get_wtime();

    FILE *hull_output = fopen("hull.txt", "w");

    if (hull_output != NULL){
        for (long long i = 0; i < result.count; i++){
            fprintf(hull_output, "%.10f %.10f\n",
                result.vertexes[i].x,
                result.vertexes[i].y);
        }
        fclose(hull_output);
    }

    fprintf(stderr, "\nPoints: %lld\n", n);
    fprintf(stderr, "Hull vertices: %lld\n", result.count);
    fprintf(stderr, "Time: %.6f seconds\n", end_time - start_time);

    free(arr);
    free(result.vertexes);

    return 0;
}
