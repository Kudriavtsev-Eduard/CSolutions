#include "cross_correlation.h"
int fourierTransform(Array *input, fftw_complex *output, int size)
{
	int errorCode;
	int padding = size - input->size;
	double *dataTMP = realloc(input->data, size * sizeof(double));
	ALLOC_ERROR_CHECK(dataTMP, failure);
	input->data = dataTMP;
	memset(input->data + input->size, 0, padding * sizeof(double));
	input->size += padding;
	fftw_plan plan = fftw_plan_dft_r2c_1d(size, input->data, output, FFTW_ESTIMATE | FFTW_DESTROY_INPUT);
	fftw_execute(plan);
	fftw_destroy_plan(plan);
	errorCode = SUCCESS;
failure:
	return errorCode;
}

void reverseFourierTransform(fftw_complex *input, double *output, int size)
{
	fftw_plan plan = fftw_plan_dft_c2r_1d(size, input, output, FFTW_ESTIMATE | FFTW_DESTROY_INPUT);
	fftw_execute(plan);
	fftw_destroy_plan(plan);
}

int crossCorrelation(Array *data1, Array *data2, int *result)
{
	*result = 0;
	int errorCode;
	int size = data1->size > data2->size ? data1->size : data2->size;
	fftw_complex *transfer1 = fftw_alloc_complex(size);
	ALLOC_ERROR_CHECK(transfer1, stage1)
	fftw_complex *transfer2 = fftw_alloc_complex(size);
	ALLOC_ERROR_CHECK(transfer2, stage2)
	errorCode = fourierTransform(data1, transfer1, size);
	CHECK_ERROR(stage3)
	errorCode = fourierTransform(data2, transfer2, size);
	CHECK_ERROR(stage3)
	fftw_complex *product = fftw_alloc_complex(size);
	ALLOC_ERROR_CHECK(product, stage3)
	for (int i = 0; i < size; i++)
	{
		product[i][0] = transfer1[i][0] * transfer2[i][0] + transfer1[i][1] * transfer2[i][1];
		product[i][1] = -transfer1[i][0] * transfer2[i][1] + transfer1[i][1] * transfer2[i][0];
	}
	int maxIndex = 0;
	double *resultingData = fftw_alloc_real(size);
	ALLOC_ERROR_CHECK(resultingData, stage4)
	reverseFourierTransform(product, resultingData, size);
	for (int i = 0; i < size; i++)
	{
		if (fabs(resultingData[i]) > fabs(resultingData[maxIndex]))
		{
			maxIndex = i;
		}
	}
	if (maxIndex < size - maxIndex)
	{
		*result = maxIndex;
	}
	else
	{
		*result = maxIndex - size;
	}
	errorCode = SUCCESS;
	fftw_free(resultingData);
stage4:
	fftw_free(product);
stage3:
	fftw_free(transfer1);
stage2:
	fftw_free(transfer2);
stage1:
	return errorCode;
}
