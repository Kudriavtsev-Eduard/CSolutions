#pragma once
#include "error_macros.h"
#include "return_codes.h"
#include <libavutil/avutil.h>

typedef struct
{
	double *data;
	int size;
	int capacity;
} Array;

int initializeArray(Array *arr);
int pushSequence(double *sequence, int length, Array *arr);
