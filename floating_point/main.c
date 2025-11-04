#include "return_codes.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct
{
	uint8_t sign;
	int16_t exponent;
	uint32_t fraction;
} myfloat;

typedef struct
{
	uint8_t fraction_size;
	uint8_t exponent_size;
	int8_t max_exponent;
	int8_t min_exponent;
} floating_measurments;
static const floating_measurments bit32 = { 23, 8, 127, -126 }, bit16 = { 10, 5, 15, -14 };

typedef enum
{
	TOWARDS_ZERO,
	TIES_TO_EVEN,
	TOWARDS_POS,
	TOWARDS_NEG
} rounding_mode;

typedef enum
{
	ADD = '+',
	SUBTRACT = '-',
	MULTIPLY = '*',
	DIVIDE = '/'
} operations;

static myfloat default_nan(floating_measurments sizes)
{
	return (myfloat){ 0, sizes.max_exponent + 1, (1 << sizes.fraction_size) + 1 };
}

static myfloat get_infinity(floating_measurments sizes, uint8_t sign)
{
	return (myfloat){ sign, sizes.max_exponent + 1, 1 << sizes.fraction_size };
}

static myfloat get_zero(floating_measurments sizes, uint8_t sign)
{
	return (myfloat){ sign, sizes.min_exponent, 0 };
}

static bool is_zero(floating_measurments sizes, myfloat value)
{
	return value.exponent == sizes.min_exponent && value.fraction == 0;
}

static bool is_nan(floating_measurments sizes, myfloat f)
{
	return f.exponent == (sizes.max_exponent + 1) && f.fraction != 0 && f.fraction != (1 << sizes.fraction_size);
}

static int32_t max(int32_t a, int32_t b)
{
	return a > b ? a : b;
}

static int32_t min(int32_t a, int32_t b)
{
	return a < b ? a : b;
}

static int64_t get_operatable_fraction(int64_t fraction, uint8_t sign)
{
	return sign ? -fraction : fraction;
}

static myfloat
	rounding_body(floating_measurments sizes, uint8_t resulting_sign, int16_t resulting_exponent, uint64_t resulting_fraction, uint8_t shift, bool add_checker, bool infinity)
{
	uint64_t shift_checker = (uint64_t)1 << shift;
	if (add_checker)
	{
		resulting_fraction += shift_checker;
	}
	resulting_fraction >>= min(shift, 63);
	if ((resulting_fraction >> sizes.fraction_size) > 1)
	{
		resulting_fraction /= 2;
		resulting_exponent++;
	}
	if (resulting_exponent >= (sizes.max_exponent + 1))
	{
		if (infinity)
		{
			return get_infinity(sizes, resulting_sign);
		}
		else
		{
			return (myfloat){ resulting_sign, sizes.max_exponent, (1 << (sizes.fraction_size + 1)) - 1 };
		}
	}
	return (myfloat){ resulting_sign, resulting_exponent, resulting_fraction };
}

static myfloat rounding(
	floating_measurments sizes,
	uint8_t resulting_sign,
	int16_t resulting_exponent,
	uint64_t resulting_fraction,
	rounding_mode round,
	uint8_t shift,
	bool half,
	bool exists_less_half,
	bool ties_even_condition)
{
	bool round_up = false, infinity = false;
	switch (round)
	{
	case TIES_TO_EVEN:
		round_up = ties_even_condition;
		infinity = true;
		break;
	case TOWARDS_POS:
		round_up = !resulting_sign && (exists_less_half || half);
		infinity = !resulting_sign;
		break;
	case TOWARDS_NEG:
		round_up = resulting_sign && (exists_less_half || half);
		infinity = resulting_sign;
		break;
	case TOWARDS_ZERO:
		round_up = false;
		infinity = false;
	}
	return rounding_body(sizes, resulting_sign, resulting_exponent, resulting_fraction, shift, round_up, infinity);
}

static myfloat
	normalize(floating_measurments sizes, uint8_t resulting_sign, int16_t resulting_exponent, uint64_t resulting_fraction, rounding_mode round, uint64_t remainder, uint64_t operand2)
{
	uint32_t checker = 1 << sizes.fraction_size;
	while ((resulting_fraction < checker) && resulting_exponent > sizes.min_exponent)
	{
		resulting_fraction *= 2;
		remainder *= 2;
		if (remainder >= operand2)
		{
			resulting_fraction++;
			remainder -= operand2;
		}
		resulting_exponent--;
	}
	uint64_t over_bound_fraction = resulting_fraction >> (sizes.fraction_size + 1);
	uint8_t count = 0;
	while (over_bound_fraction)
	{
		count++;
		over_bound_fraction /= 2;
	}
	count += max(0, sizes.min_exponent - resulting_exponent - count);
	resulting_exponent += count;
	uint64_t shift_checker = (uint64_t)1 << count;
	bool half, exists_less_half;
	if (count)
	{
		half = (shift_checker >> 1) & resulting_fraction;
		exists_less_half = (((shift_checker >> 1) - 1) & resulting_fraction) || (remainder != 0);
	}
	else
	{
		remainder *= 2;
		half = remainder >= operand2;
		if (half)
		{
			remainder -= operand2;
		}
		exists_less_half = remainder != 0;
	}
	bool ties_even_condition = half && (exists_less_half || (resulting_fraction & shift_checker));
	return rounding(sizes, resulting_sign, resulting_exponent, resulting_fraction, round, count, half, exists_less_half, ties_even_condition);
}

static void swap_fractions(myfloat *var1, myfloat *var2)
{
	if (var1->exponent < var2->exponent)
	{
		myfloat tmp = *var1;
		*var1 = *var2;
		*var2 = tmp;
	}
}

static myfloat add(floating_measurments sizes, myfloat var1, myfloat var2, rounding_mode round)
{
	if (is_nan(sizes, var1) || is_nan(sizes, var2))
	{
		return default_nan(sizes);
	}
	swap_fractions(&var1, &var2);

	if (var1.exponent == (sizes.max_exponent + 1))
	{
		if (var2.exponent != (sizes.max_exponent + 1) || var1.sign == var2.sign)
		{
			return get_infinity(sizes, var1.sign);
		}
		return default_nan(sizes);
	}

	uint32_t dexp = var1.exponent - var2.exponent;
	dexp = min(dexp, sizes.fraction_size + 3);
	int16_t resulting_exponent = var1.exponent - dexp;

	int64_t resulting_fraction =
		(get_operatable_fraction(((int64_t)var1.fraction) << dexp, var1.sign) + (get_operatable_fraction(var2.fraction, var2.sign)));

	uint8_t resulting_sign;

	if (resulting_fraction < 0)
	{
		resulting_sign = 1;
		resulting_fraction *= -1;
	}
	else
	{
		resulting_sign = 0;
	}

	myfloat result = normalize(sizes, resulting_sign, resulting_exponent, resulting_fraction, round, 0, 1);
	if (is_zero(sizes, result))
	{
		if (round == TOWARDS_NEG)
		{
			result.sign = var1.sign | var2.sign;
		}
		else
		{
			result.sign = var1.sign & var2.sign;
		}
	}
	return result;
}

static myfloat subtract(floating_measurments sizes, myfloat var1, myfloat var2, rounding_mode round)
{
	var2.sign = 1 ^ var2.sign;
	return add(sizes, var1, var2, round);
}

static myfloat multiply(floating_measurments sizes, myfloat var1, myfloat var2, rounding_mode round)
{
	if (is_nan(sizes, var1) || is_nan(sizes, var2))
	{
		return default_nan(sizes);
	}
	swap_fractions(&var1, &var2);
	if (var1.exponent == (sizes.max_exponent + 1))
	{
		if (is_zero(sizes, var2))
		{
			return default_nan(sizes);
		}
		else
		{
			return get_infinity(sizes, var1.sign ^ var2.sign);
		}
	}
	return normalize(sizes, var1.sign ^ var2.sign, var1.exponent + var2.exponent - sizes.fraction_size, (uint64_t)var1.fraction * var2.fraction, round, 0, 1);
}

static myfloat divide(floating_measurments sizes, myfloat var1, myfloat var2, rounding_mode round)
{
	if (is_nan(sizes, var1) || is_nan(sizes, var2))
	{
		return default_nan(sizes);
	}
	if (var1.exponent == (sizes.max_exponent + 1))
	{
		if (var2.exponent == (sizes.max_exponent + 1))
		{
			return default_nan(sizes);
		}
		else
		{
			return get_infinity(sizes, var1.sign ^ var2.sign);
		}
	}
	if (var2.exponent == (sizes.max_exponent + 1))
	{
		return get_zero(sizes, var1.sign ^ var2.sign);
	}
	if (is_zero(sizes, var2))
	{
		if (is_zero(sizes, var1))
		{
			return default_nan(sizes);
		}
		else
		{
			return get_infinity(sizes, var1.sign ^ var2.sign);
		}
	}
	uint64_t fract1 = var1.fraction;
	uint8_t shift = 17;
	fract1 <<= sizes.fraction_size + shift;
	uint64_t fract2 = var2.fraction;
	uint64_t resulting_fraction = fract1 / fract2;
	uint64_t remainder = fract1 % fract2;
	int16_t resulting_exponent = var1.exponent - var2.exponent - shift;
	return normalize(sizes, var1.sign ^ var2.sign, resulting_exponent, resulting_fraction, round, remainder, fract2);
}

static myfloat read_from_uint32(floating_measurments sizes, uint32_t input_data)
{
	myfloat new_float;
	new_float.sign = input_data >> (sizes.fraction_size + sizes.exponent_size);
	new_float.exponent = ((input_data >> sizes.fraction_size) & ((1 << sizes.exponent_size) - 1)) - sizes.max_exponent;
	new_float.fraction = input_data & ((1 << sizes.fraction_size) - 1);
	if (new_float.exponent == sizes.min_exponent - 1)
	{
		new_float.exponent = sizes.min_exponent;
	}
	else
	{
		new_float.fraction += (1 << sizes.fraction_size);
	}
	return new_float;
}

static void print_to_console(floating_measurments sizes, myfloat var)
{
	uint8_t count_digits = sizes.fraction_size / 4 + (sizes.fraction_size % 4 != 0);
	uint32_t checker = 1 << sizes.fraction_size;
	if (is_nan(sizes, var))
	{
		printf("nan");
		return;
	}
	if (var.sign)
	{
		printf("-");
	}
	if (var.exponent == sizes.max_exponent + 1)
	{
		printf("inf");
		return;
	}
	if (is_zero(sizes, var))
	{
		printf("0x0.%0*xp+0", count_digits, 0);
		return;
	}
	while ((var.fraction < checker))
	{
		var.fraction *= 2;
		var.exponent--;
	}
	uint8_t shift = (4 - sizes.fraction_size % 4) % 4;
	printf("0x1.%0*xp%+i", count_digits, ((var.fraction) & (checker - 1)) << shift, var.exponent);
}

int main(int argc, char **argv)
{
	if (argc != 4 && argc != 6)
	{
		fprintf(stderr, "Incorrect arguments amount.\nExpected: 3 or 5.\nFound: %d\n", argc - 1);
		return ERROR_ARGUMENTS_INVALID;
	}
	char size;
	if (sscanf(argv[1], "%c", &size) != 1 || size != 'f' && size != 'h')
	{
		fprintf(stderr, "Incorrect floating format.\nExpected: \"f\" for single precision, \"h\" for half precision.\nFound: %s", argv[1]);
		return ERROR_ARGUMENTS_INVALID;
	}
	uint8_t rounding;
	if (sscanf(argv[2], "%hhd", &rounding) != 1 || rounding >= 4)
	{
		fprintf(stderr, "Incorrect rounding.\n Expected: digits 0..3.\nFound: %s", argv[2]);
		return ERROR_ARGUMENTS_INVALID;
	}
	floating_measurments sizes = size == 'f' ? bit32 : bit16;
	uint32_t input_data;
	if (sscanf(argv[3], "%X", &input_data) != 1)
	{
		fprintf(stderr, "Incorrect number.\n Expected: hexadecimal.\nFound: %s", argv[3]);
		return ERROR_ARGUMENTS_INVALID;
	}
	myfloat data1 = read_from_uint32(sizes, input_data);
	if (argc == 4)
	{
		print_to_console(sizes, data1);
	}
	else if (argc == 6)
	{
		char operation;
		if (sscanf(argv[4], "%c", &operation) != 1)
		{
			fprintf(stderr, "Incorrect operation.\nExpected: \"+\", \"-\", \"*\", \"/\"\nFound: %s", argv[4]);
			return ERROR_ARGUMENTS_INVALID;
		}
		if (sscanf(argv[5], "%X", &input_data) != 1)
		{
			fprintf(stderr, "Incorrect number.\n Expected: hexadecimal.\nFound: %s", argv[5]);
			return ERROR_ARGUMENTS_INVALID;
		}
		myfloat data2 = read_from_uint32(sizes, input_data);
		switch (operation)
		{
		case ADD:
			print_to_console(sizes, add(sizes, data1, data2, rounding));
			break;
		case SUBTRACT:
			print_to_console(sizes, subtract(sizes, data1, data2, rounding));
			break;
		case MULTIPLY:
			print_to_console(sizes, multiply(sizes, data1, data2, rounding));
			break;
		case DIVIDE:
			print_to_console(sizes, divide(sizes, data1, data2, rounding));
			break;
		default:
			fprintf(stderr, "Incorrect operation.\nExpected: \"+\", \"-\", \"*\", \"/\"\nFound: %c", operation);
			return ERROR_ARGUMENTS_INVALID;
		}
	}
	return SUCCESS;
}
