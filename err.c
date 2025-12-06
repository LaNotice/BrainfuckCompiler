#include <stdio.h>
#include "err.h"

void error_msg (char e) {
	switch (e) {
		case NO_FILE:
			printf("file not found\n");
			break;
	}
}
