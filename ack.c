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

int evaluate_token(String token)
{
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

	fread(content.data, sizeof(char), size, fp);

	fclose(fp);

	Tokens tokens = {0};

	while (content.count > 1) {
		String token = tokenize_by_space(&content);
		da_append(&tokens, token);
	}

	for (int64_t i = 0; i < tokens.count; i += 1) {
		evaluate_token(tokens.items[i]);
	}

	return 0;
}
