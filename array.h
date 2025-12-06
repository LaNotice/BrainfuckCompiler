#include <stdlib.h>
#include <stddef.h>

struct array {
	char* data;
	size_t len;
	size_t size;
};

struct array* new_array ();
void delete_array (struct array* a);
void array_push_list (struct array* a, const char* list, size_t size);
void array_push (struct array* a, char b);
void array_pop (struct array* a);

