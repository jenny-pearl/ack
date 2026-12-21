#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>

#define da_append(da, item)\
	do {\
		if ((da)->count >= (da)->capacity) {\
			if ((da)->capacity == 0) (da)->capacity = 8;\
			(da)->capacity *= 2;\
			(da)->items = realloc((da)->items, (da)->capacity * sizeof((item)));\
		}\
		(da)->items[(da)->count] = (item);\
		(da)->count += 1;\
	} while (0)

#define SLIT(x) ((String){.data = (x), .count = strlen((x))})

typedef enum {
	OK,
	UNKNOWN_TOKEN,
} Error;

typedef struct {
	char *data;
	int64_t count;
} String;

typedef struct {
	String *items;
	int64_t count;
	int64_t capacity;
} Tokens;

String tokenize_by_space(String *one)
{
	int64_t i = 0;
	while (isspace(one->data[i]) && i < one->count) i += 1;

	one->data += i;
	one->count -= i;

	String token = {
		.data = one->data,
		.count = 0,
	};

	i = 0;
	while (!isspace(one->data[i]) && i < one->count) i += 1;

	one->data += i;
	one->count -= i;

	token.count = i;

	return token;
}

int string_equal(String one, String two)
{
	if (one.count != two.count) return 0;

	for (int64_t i = 0; i < one.count; i += 1) {
		if (one.data[i] != two.data[i]) return 0;
	}

	return 1;
}

int is_valid_integer(String token)
{
	if (token.count <= 0 || token.count >= 22) {
		return 0;
	}

	if (token.data[0] == '-') {
		token.data += 1;
		token.count -= 1;

		if (token.count == 0) return 0;
	}

	for (int64_t i = 0; i < token.count; i += 1) {
		if (!isdigit(token.data[i])) return 0;
	}

	return 1;
}

int64_t parse_integer(String token)
{
	int64_t sign = 1;
	int64_t number = 0;

	if (token.data[0] == '-') {
		sign = -1;
		token.data += 1;
		token.count -= 1;
	}

	for (int64_t i = 0; i < token.count; i += 1) {
		number *= 10;
		number += token.data[i] - '0';
	}

	return number * sign;
}

int evaluate_token(String token)
{
	if (string_equal(token, SLIT("+"))) {
		printf("# ADDITION\n"
			"\tpop ebx\n"
			"\tadd eax, ebx\n"); // ADDITION
	} else if (string_equal(token, SLIT("-"))) {
		printf("# SUBTRACTION\n"
			"\tpop ebx\n" // 10 5 -
			"\tsub ebx, eax\n"
			"\tmov eax, ebx\n"); // SUBTRACTION
	} else if (string_equal(token, SLIT("/"))) {
		printf("# DIVISION\n"
			"\tpop ebx\n"
			"\tdiv ebx, eax\n"
			"\tmov eax, ebx\n"); // DIVISION // 10 5 /
	} else if (string_equal(token, SLIT("*"))) {
		printf("# MULTIPLICATION\n"
			"\tpop ebx\n"
			"\timul eax, ebx\n"); // MULTIPLICATION
	} else if (string_equal(token, SLIT("dup"))) {
		printf("# DUPLICATE\n"
			"\tpush eax\n"); // DUPLICATE
	} else if (string_equal(token, SLIT("over"))) {
		printf("# OVER\n"
			"\tpop ebx\n"
			"\tpush ebx\n"
			"\tpush eax\n"
			"\tmov eax, ebx\n"); // OVER
	} else if (string_equal(token, SLIT("nip"))) {
		printf("# NIP\n"
			"\tpop ebx\n"); // NIP
	} else if (string_equal(token, SLIT("swap"))) {
		printf("# SWAP\n"
			"\tpop ebx\n"
			"\tpush eax\n"
			"\tmov eax, ebx\n"); // SWAP
	} else if (string_equal(token, SLIT("exit"))) {
		printf("# EXIT\n"
			"\tmov ebx, eax\n"
			"\tmov eax, 1\n"
			"\tint 0x80\n");
	} else if (is_valid_integer(token)) {
		int64_t number = parse_integer(token);
		printf("# PUSH\n"
			"\tpush eax\n"
			"\tmov eax, %ld\n", number); // PUSH {number}
	} else {
		printf(":: Unknown token : %.*s\n", (int)token.count, token.data);
		return 1;
	}

	return 0;
}

const char *filename = "source.ack";

int main(void)
{
	FILE *fp = fopen(filename, "rb");

	if (fp == 0) {
		perror("fopen");
		exit(-errno);
	}

	fseek(fp, 0, SEEK_END);
	int64_t size = ftell(fp);
	fseek(fp, 0, SEEK_SET);

	String content = {
		.data = malloc(sizeof(char) * size),
		.count = size,
	};

	size_t count = fread(content.data, sizeof(char), size, fp);

	if (count < sizeof(char)) {
		perror("fread");
		exit(-errno);
	}

	fclose(fp);

	Tokens tokens = {0};

	while (content.count > 1) {
		String token = tokenize_by_space(&content);
		da_append(&tokens, token);
	}

	printf(".globl _start\n");
	printf(".align 2\n");
	printf(".intel_syntax noprefix\n");

	printf("_start:\n");

	for (int64_t i = 0; i < tokens.count; i += 1) {
		int error = evaluate_token(tokens.items[i]);

		if (error) {
			printf("Error at index %ld\n", i);
			exit(1);
		}
	}

	return 0;
}
