#include "cross_correlation.h"
#include "decoding.h"
#include "error_macros.h"
#include "my_array.h"
#include "return_codes.h"

#include <stdio.h>

int main(int argc, char *argv[])
{
	if (argc != 2 && argc != 3)
	{
		fprintf(stderr, "Incorrect arguments amount.\nExpected: 1 or 2\nFound: %i", argc - 1);
		return ERROR_ARGUMENTS_INVALID;
	}
	av_log_set_level(AV_LOG_QUIET);
	int errorCode;
	Array data1, data2;
	errorCode = initializeArray(&data1);
	CHECK_ERROR(stage1)
	errorCode = initializeArray(&data2);
	CHECK_ERROR(stage2)
	AudioContext info1, info2;
	errorCode = initializeContext(argv[1], &info1);
	CHECK_ERROR(stage3)
	int sampleRate = info1.codecContext->sample_rate;
	SwrContext *swrContext1, *swrContext2;
	if (argc == 3)
	{
		errorCode = initializeContext(argv[2], &info2);
		CHECK_ERROR(stage4)
		int sampleRate1 = sampleRate, sampleRate2 = info2.codecContext->sample_rate;
		sampleRate = sampleRate1 > sampleRate2 ? sampleRate1 : sampleRate2;
		errorCode = initializeResampler(&info1, &swrContext1, sampleRate);
		CHECK_ERROR(stage5)
		errorCode = initializeResampler(&info2, &swrContext2, sampleRate);
		CHECK_ERROR(stage6)
		errorCode = getRawData(&info1, swrContext1, &data1, NULL, sampleRate);
		CHECK_ERROR(stage7)
		errorCode = getRawData(&info2, swrContext2, &data2, NULL, sampleRate);
		CHECK_ERROR(stage7)
	}
	else
	{
		errorCode = initializeResampler(&info1, &swrContext1, sampleRate);
		CHECK_ERROR(stage4)
		errorCode = getRawData(&info1, swrContext1, &data1, &data2, sampleRate);
		CHECK_ERROR(stage6)
	}
	int result;
	errorCode = crossCorrelation(&data1, &data2, &result);
	CHECK_ERROR(stage7)
	printf("delta: %i samples\nsample rate: %i Hz\ndelta time: %lli ms\n", result, sampleRate, (int64_t)result * 1000 / sampleRate);
	errorCode = SUCCESS;
stage7:
	if (argc == 3)
	{
		swr_free(&swrContext2);
	}
stage6:
	swr_free(&swrContext1);
stage5:
	if (argc == 3)
	{
		destroyContext(&info2, 6);
	}
stage4:
	destroyContext(&info1, 6);
stage3:
	free(data2.data);
stage2:
	free(data1.data);
stage1:
	return errorCode;
}
