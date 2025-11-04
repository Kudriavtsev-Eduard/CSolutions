#include "my_array.h"
#define INITIAL_CAPACITY 256

int initializeArray(Array *arr)
{
	int errorCode;
	arr->capacity = INITIAL_CAPACITY;
	arr->size = 0;
	arr->data = malloc(arr->capacity * sizeof(double));
	ALLOC_ERROR_CHECK(arr->data, failure)
	errorCode = SUCCESS;
failure:
	return errorCode;
}

int pushSequence(double *sequence, int length, Array *arr)
{
	int errorCode;
	if (arr->size + length > arr->capacity)
	{
		arr->capacity = arr->capacity * 2 > arr->size + length ? arr->capacity * 2 : arr->size + length;
		double *dataTMP = realloc(arr->data, (arr->capacity) * sizeof(double));
		ALLOC_ERROR_CHECK(dataTMP, failure)
		arr->data = dataTMP;
	}
	memcpy(arr->data + arr->size, sequence, length * sizeof(double));
	arr->size += length;
	errorCode = SUCCESS;
failure:
	return errorCode;
}
