#pragma once

#include "my_array.h"
#include "return_codes.h"
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libswresample/swresample.h>
typedef struct
{
	AVFormatContext *formatContext;
	AVCodecContext *codecContext;
} AudioContext;

int getRawData(AudioContext *info, SwrContext *swrContext, Array *data1, Array *data2, int sampleRate);
void destroyContext(AudioContext *info, int stage);
int initializeContext(const char *url, AudioContext *info);
int initializeResampler(AudioContext *info, SwrContext **swrContext, int desiredSampleRate);
