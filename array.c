#include "array.h"

struct array* new_array () {
	struct array* new = malloc(sizeof(struct array));
	new->data = calloc(20, sizeof(char));
	new->size = 20;
	new->len = 0;

	return new;	
}

void delete_array (struct array* a) {
	free(a->data);
	free(a);
}

void array_push (struct array* a, char b) {
	if (a->len >= a->size) {
		size_t new_size = a->size * 2;
		char* new_data = calloc(new_size, sizeof(char));
		for (size_t i = 0; i < a->size; i++) {
			new_data[i] = a->data[i];
		}
		a->size = new_size;
		free(a->data);
		a->data = new_data;
	}
	a->data[a->len] = b;
	a->len++;
}

void array_push_list (struct array* a, const char* list, size_t size) {
	for (int i = 0; i < size; i++) {
		array_push(a, list[i]);
	}
}

void array_pop (struct array* a) {
	if (a->len > 0) {
		a->len--;
	}
}

