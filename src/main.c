#include "plt/plt.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define SAMPLE_COUNT 100000
#define ROWS 12
#define COLS 40

int main (void) {
    float data[SAMPLE_COUNT];

    for (size_t i = 0; i < SAMPLE_COUNT; ++i) {
	float roll = (float)random() / RAND_MAX;
	data[i] = sqrtf(roll);
    }
    printf("\n");

    plt_hist(data, SAMPLE_COUNT, ROWS, COLS);

    return 0;
}
