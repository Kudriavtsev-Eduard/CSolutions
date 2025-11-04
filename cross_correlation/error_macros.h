#pragma once

#define ALLOC_ERROR_MESSAGE "Couldn't allocate any memory"

#define CHECK_ERROR(gotoOp)                                                                                            \
	if (errorCode != SUCCESS)                                                                                          \
	{                                                                                                                  \
		goto gotoOp;                                                                                                   \
	}
#define CHECK_ERROR_W_MESSAGE(condition, ret, gotoOp, message)                                                         \
	if (condition)                                                                                                     \
	{                                                                                                                  \
		fputs(message, stderr);                                                                                        \
		errorCode = ret;                                                                                               \
		goto gotoOp;                                                                                                   \
	}
#define CHECK_ERROR_CONTEXT(condition, stage, errorCode, ...)                                                          \
	if (condition)                                                                                                     \
	{                                                                                                                  \
		fprintf(stderr, __VA_ARGS__);                                                                                  \
		destroyContext(info, stage);                                                                                   \
		return errorCode;                                                                                              \
	}
#define ALLOC_ERROR_CHECK(array, gotoOp)                                                                               \
	CHECK_ERROR_W_MESSAGE((array) == NULL, ERROR_NOTENOUGH_MEMORY, gotoOp, ALLOC_ERROR_MESSAGE)
