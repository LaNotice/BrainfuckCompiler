#include <stdio.h>
#include <string.h>
#include "interpreter.h"
#include "compiler.h"
#include "err.h"

int main (int argc, char *argv[]) {

	char err = OK;
	unsigned char filename_index = 1;
	char flag = 0;

	if (argc == 1) {
		char c;
		printf("the repl input can't be more than 200 characters, for more either interpret from a file or hack this program to change the maximum value.\n");
		while (1) {
			char input[MAX_INT_SIZE] = { 0 };
			// REPL mode
			printf(">>> ");
			fgets(input, MAX_INT_SIZE, stdin);
			eval(input);
			if (strchr(input, '\n') == NULL) {
				while ((c = getc(stdin)) != '\n' && c != EOF);
			}
		}
	}

	char* output = "a.out";
	for (int i = 1; i < argc; i++) {
		if (argv[i][0] == '-') {
			switch (argv[i][1]) {
				case 'd':
					flag |= 1; // debug flag
					break;
				case 'h':
					printf("Usage : bfi -[cdho] [filename] [output]\n-d : debug mode, print memory information on file interpretation\n-h : help, print this\n");
					flag |= 2;
					break;
				case 'c':
					flag |= 4; // compilation flag
					break;
				case 'o':
					output = argv[i + 1];
					flag |= 8; // output filename set
					break;
			}
		} else if (!(flag & 8)) {
			filename_index = (char)i;
		}
	}

	if (flag & 2) {
		return 0;
	}  else if (flag & 4) {
		err = compile_file(argv[filename_index], output, flag);
	} else {
		err = execute_file(argv[filename_index], flag & 1);
	}

	if (err != OK) {
		printf("execution error : ");
		error_msg(err);
	}

	return 0;
}
