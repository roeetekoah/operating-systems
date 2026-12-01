#include "measurement.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>
#include <errno.h>

using array_element_t = uint64_t;
constexpr int DEC_BASE = 10;
constexpr int MAX_SIZE_ARG = 1;
constexpr int FACTOR_ARG = 2;
constexpr int REPEAT_ARG = 3;
constexpr uint64_t INITIAL_SZ_IN_BYTES = 100;
constexpr char OUTPUT_FMT[] = "%lu,%f,%f\n";

int str_to_uint64(char* str, uint64_t *buf) {
    char *endptr;

    errno = 0;  // Reset errno to 0 before the call

    if(!isdigit(static_cast<unsigned char>(str[0]))) {
        fprintf(stderr, "Expected an unsigned decimal integer\n");
        return 1;
    }
    unsigned long long ull_val = strtoull(str, &endptr, DEC_BASE);
    uint64_t value = (uint64_t) ull_val;

    if (endptr == str) {
        // No valid conversion could be performed
        fprintf(stderr, "No digits were found.\n");
        return 1;
    }
    if (errno == ERANGE) {
        fprintf(stderr, "Integer out of range.\n");
        return 1;
    }
    if (*endptr != '\0') {
        fprintf(stderr, "Additional characters after number: %s\n", endptr);
        return 1;
    }

    *buf = value;
    return 0;
}

int str_to_double(char* str, double *buf) {
    char *endptr;

    errno = 0;  // Reset errno to 0 before the call

    double value = strtod(str, &endptr);

    if (endptr == str) {
        // No valid conversion could be performed
        fprintf(stderr, "No digits were found.\n");
        return 1;
    }
    if (errno == ERANGE || !isfinite(value)) {
        fprintf(stderr, "Expected a finite factor.\n");
        return 1;
    }
    if (*endptr != '\0') {
        fprintf(stderr, "Additional characters after number: %s\n", endptr);
        return 1;
    }

    *buf = value;
    return 0;
}

int perform_experiment(uint64_t max_size, double factor, uint64_t repeat, uint64_t zero) {

    array_element_t *arr;

    uint64_t curr_sz = INITIAL_SZ_IN_BYTES, num_elements;

    while(curr_sz <= max_size) {
        arr = (array_element_t *)malloc(curr_sz);
        if(arr == NULL) {
            fprintf(stderr, "Failed to allocate array of size: %lu", curr_sz);
            return -1;
        }

        num_elements = (curr_sz / sizeof(array_element_t));
        for(uint64_t i = 0; i < num_elements; i++) {
            arr[i] = rand();
        }

        const double random = access_cost<true>(repeat, arr, num_elements, zero);
        const double sequential = access_cost<false>(repeat, arr, num_elements, zero);

        printf(OUTPUT_FMT, curr_sz,
               random, sequential);

        free(arr);

        const long double next = roundl(static_cast<long double>(curr_sz) * factor);
        if (curr_sz == max_size || next > max_size) break;
        curr_sz = next <= curr_sz ? curr_sz + 1 : static_cast<uint64_t>(next);
    }

    return 0;
}

int main(int argc, char* argv[])
{
    uint64_t max_size, repeat;
    double factor;
    // Keep the zero mask opaque so the compiler retains both access loops.
    uint64_t zero = 0;
    asm volatile("" : "+r"(zero));

    if(argc != 4) {
        fprintf(stderr, "Usage: ./memory_latency max_size factor repeat\n");
        return -1;
    }

    if(str_to_uint64(argv[MAX_SIZE_ARG], &max_size)
        || str_to_double(argv[FACTOR_ARG], &factor)
        || str_to_uint64(argv[REPEAT_ARG], &repeat)) {
        fprintf(stderr, "One of the supplied arguments is not valid \n");
        return -1;
    }

    if(max_size < 100 || factor <= 1 || repeat < 1) {
        fprintf(stderr, "One of the arguments is out of range\n");
        return -1;
    }

    if(perform_experiment(max_size, factor, repeat, zero)) {
        fprintf(stderr, "Experiment failed\n");
        return -1;
    }

    return 0;
}
