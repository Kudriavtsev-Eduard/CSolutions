#include "decoding.h"

int getRawData(AudioContext *info, SwrContext *swrContext, Array *data1, Array *data2, int sampleRate)
{
	int errorCode;
	CHECK_ERROR_W_MESSAGE(data2 != NULL && info->codecContext->ch_layout.nb_channels != 2, ERROR_FORMAT_INVALID, stage1, "Media is not stereo.")
	AVPacket *packet = av_packet_alloc();
	ALLOC_ERROR_CHECK(packet, stage1)
	AVFrame *frame = av_frame_alloc();
	ALLOC_ERROR_CHECK(frame, stage2)
	uint8_t *resampledData[8];
	while (!av_read_frame(info->formatContext, packet))
	{
		int returnValue = avcodec_send_packet(info->codecContext, packet);
		CHECK_ERROR_W_MESSAGE(((returnValue < 0) && (returnValue != AVERROR(EAGAIN))), ERROR_UNKNOWN, stage3, "Decoding error occurred")
		if (returnValue == AVERROR(EAGAIN))
		{
			continue;
		}
		while (avcodec_receive_frame(info->codecContext, frame) >= 0)
		{
			int outSamples =
				(int)av_rescale_rnd(swr_get_delay(swrContext, sampleRate) + frame->nb_samples, info->codecContext->sample_rate, sampleRate, AV_ROUND_UP);
			returnValue = av_samples_alloc(resampledData, NULL, info->codecContext->ch_layout.nb_channels, outSamples, AV_SAMPLE_FMT_DBLP, 0);
			CHECK_ERROR_W_MESSAGE(returnValue < 0, ERROR_NOTENOUGH_MEMORY, stage3, ALLOC_ERROR_MESSAGE)
			swr_convert(swrContext, resampledData, outSamples, (const uint8_t **)frame->data, frame->nb_samples);
			double *doubleData1 = (double *)resampledData[0];
			double *doubleData2 = (double *)resampledData[1];
			errorCode = pushSequence(doubleData1, outSamples, data1);
			CHECK_ERROR(stage3)
			if (data2 != NULL)
			{
				errorCode = pushSequence(doubleData2, outSamples, data2);
				CHECK_ERROR(stage3)
			}
			av_frame_unref(frame);
			av_freep(resampledData);
		}
		av_packet_unref(packet);
	}
	errorCode = SUCCESS;
stage3:
	av_freep(resampledData);
	av_frame_free(&frame);
stage2:
	av_packet_free(&packet);
stage1:
	return errorCode;
}

void destroyContext(AudioContext *info, int stage)
{
	switch (stage)
	{
	case 5:
		avcodec_close(info->codecContext);
	case 4:
		avcodec_free_context(&(info->codecContext));
	case 3:
		avformat_close_input(&(info->formatContext));
	case 2:
		avformat_free_context(info->formatContext);
	case 1:
	default:
		return;
	}
}

int initializeContext(const char *url, AudioContext *info)
{
	info->formatContext = avformat_alloc_context();
	CHECK_ERROR_CONTEXT(info->formatContext == NULL, 1, ERROR_NOTENOUGH_MEMORY, ALLOC_ERROR_MESSAGE)
	int returnValue = avformat_open_input(&(info->formatContext), url, NULL, NULL);
	CHECK_ERROR_CONTEXT(returnValue < 0, 2, ERROR_CANNOT_OPEN_FILE, "Couldn't open file: %s\n", url)
	returnValue = avformat_find_stream_info(info->formatContext, NULL);
	CHECK_ERROR_CONTEXT(returnValue < 0, 3, ERROR_DATA_INVALID, "Couldn't find stream info for file %s\n", url)

	int index = av_find_best_stream(info->formatContext, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
	CHECK_ERROR_CONTEXT(index < 0, 3, ERROR_FORMAT_INVALID, "No audio stream in file %s\n", url)

	const AVCodec *decoder = avcodec_find_decoder(info->formatContext->streams[index]->codecpar->codec_id);
	CHECK_ERROR_CONTEXT(decoder == NULL, 3, ERROR_DATA_INVALID, "No valid decoder for file: %s\n", url)

	info->codecContext = avcodec_alloc_context3(decoder);
	CHECK_ERROR_CONTEXT(info->codecContext == NULL, 3, ERROR_NOTENOUGH_MEMORY, ALLOC_ERROR_MESSAGE)
	avcodec_parameters_to_context(info->codecContext, info->formatContext->streams[index]->codecpar);

	returnValue = avcodec_open2(info->codecContext, decoder, NULL);
	CHECK_ERROR_CONTEXT(returnValue < 0, 4, ERROR_UNKNOWN, "Cannot open decoder for file %s\n", url)
	return SUCCESS;
}

int initializeResampler(AudioContext *info, SwrContext **swrContext, int desiredSampleRate)
{
	int errorCode;
	*swrContext = swr_alloc();
	ALLOC_ERROR_CHECK(*swrContext, failure)
	swr_alloc_set_opts2(
		swrContext,
		&info->codecContext->ch_layout,
		AV_SAMPLE_FMT_DBLP,
		desiredSampleRate,
		&info->codecContext->ch_layout,
		info->codecContext->sample_fmt,
		info->codecContext->sample_rate,
		0,
		NULL);
	int returnValue = swr_init(*swrContext);
	CHECK_ERROR_W_MESSAGE(returnValue < 0, ERROR_UNKNOWN, failure, "Error occurred while initializing the resampler\n")
	errorCode = SUCCESS;
failure:
	return errorCode;
}
