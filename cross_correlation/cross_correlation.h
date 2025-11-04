#pragma once
#include "my_array.h"

#include <fftw3.h>
int crossCorrelation(Array *data1, Array *data2, int *result);
