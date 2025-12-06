#include <stdio.h>
#include "interpreter.h"
#include "err.h"

void printmem (char arr[SIZE], char pointer) {
	for (int i = 0; i < SIZE; ++i) {
		if (i == pointer) {
			printf("\e[1;32m%i\e[0m ", arr[i]);
		} else {
			printf("%i ", arr[i]);
		}
	}
	printf("\n");
}

char execute_file (const char* filename, char flag) {
	FILE *fp;
	fp = fopen(filename, "rb");

	if (fp == NULL) {
		return NO_FILE;
	}

	char c;
	char bfmem[SIZE] = { 0 };
	unsigned char ptr = 0;
	char loop = 0;

	while ((c = fgetc(fp)) != EOF) {
		switch (c) {
			case '>':
				if (ptr >= SIZE - 1) { ptr = 0; } else { ++ptr; }
				break;
			case '<':
				if (ptr <= 0) { ptr = SIZE - 1; } else { --ptr; }
				break;
			case '+':
				++bfmem[ptr];
				break;
			case '-':
				--bfmem[ptr];
				break;
			case '[':
				break;
			case ']':
				if (bfmem[ptr]) {
					loop = 1;
					while (loop > 0) {
						fseek(fp, -2L, SEEK_CUR);
						c = fgetc(fp);
						if (c == '[') {
							loop--;
						} else if (c == ']') {
							loop++;
						}
					}
				}
				break;
			case '.':
				putchar(bfmem[ptr]);
				break;
			case ',':
				bfmem[ptr] = getchar();
				while (getchar() != '\n');
				break;
		}
	}

	if (flag) {
		printmem(bfmem, ptr);
	}

	return OK;
}

void eval (const char* string) {
	char c;
	char bfmem[SIZE] = { 0 };
	unsigned char ptr = 0;
	char loop = 0;

	for (size_t i = 0; i < MAX_INT_SIZE; i++) {
		switch (c = string[i]) {
			case '>':
				if (ptr >= SIZE - 1) { ptr = 0; } else { ++ptr; }
				break;
			case '<':
				if (ptr <= 0) { ptr = SIZE - 1; } else { --ptr; }
				break;
			case '+':
				++bfmem[ptr];
				break;
			case '-':
				--bfmem[ptr];
				break;
			case '[':
				break;
			case ']':
				if (bfmem[ptr]) {
					loop = 1;
					while (loop > 0) {
						c = string[--i];
						if (c == '[') {
							loop--;
						} else if (c == ']') {
							loop++;
						}
					}
				}
				break;
			case '.':
				putchar(bfmem[ptr]);
				break;
			case ',':
				bfmem[ptr] = getchar();
				while (getchar() != '\n');
				break;
		}
	}
	printmem(bfmem, ptr);
}
