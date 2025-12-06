#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <elf.h>
#include "err.h"
#include "compiler.h"
#include "array.h"
/*
	+	add [rsp+r10], X	->	0x42 0x80 0x04 0x14, 0x01
	-	sub [rsp+r10], X	->	0x42 0x80 0x2c 0x14, 0x01
	>	add r10, X		->	0x49 0x80 0xc2 0x01
	<	sub r10, X		->	0x49 0x83 0xea 0x01

*/

// COMPILE TO ELF
char compile_file (const char* filename, const char* output_name, char flag) {
	FILE *fp;
	fp = fopen(filename, "rb");

	if (fp == NULL) {
		return NO_FILE;
	}

	char c;
	char loops[100];
	char loop = 0;
	struct array* program = new_array();
	const char empty_offset[4] =
		{ 0xcc, 0xcc, 0xcc, 0xcc };
	// OPTI
	const char right_opti[] = {
		0x49, 0x83, 0xc2, 0x1
	};
	const char left_opti[] = {
		0x49, 0x83, 0xea, 0x1
	};
	const char plus_opti[] = {
		0x42, 0x80, 0x04, 0x14, 0x1
	};
	const char minus_opti[] = {
		0x42, 0x80, 0x2c, 0x14, 0x1
	};

	// UNOPTI
	const char right[] = {
		0x49, 0xff, 0xc2
	};
	const char left[] = {
		0x49, 0xff, 0xca
	};
	const char plus[] = {
		0x42, 0xfe, 0x4, 0x14
	};
	const char minus[] = {
		0x42, 0xfe, 0xc, 0x14
	};
	const char cmp[] = {
		0x42, 0x80, 0x3c, 0x14, 0
	};

	const char array_init[] = {
		0xb8, 0, 0, 0, 0,
		0x41, 0xba, 0, 0, 0, 0,
		0x48, 0x83, 0xf8, 0x64,	// 0x64 -> taille du tableau
		0x7d, 0x07,
		0x6a, 0,
		0x48, 0xff, 0xc0,
		0xeb, 0xf3
	};

	array_push_list(program, array_init, 24);
	char last_symbol = 0;
	while ((c = fgetc(fp)) != EOF) {
		char isize = 0;
		if (last_symbol == c && (c == '+' || c == '-' || c == '>' || c == '<')) {
			if (program->data[program->len - 1] < 0xff) {
				program->data[program->len - 1]++;
				continue;
			}
		}
		switch (c) {
			case '>':
				array_push_list(program, right_opti, 4);
				isize = 4;
				break;
			case '<':
				array_push_list(program, left_opti, 4);
				isize = 4;
				break;
			case '+':
				array_push_list(program, plus_opti, 5);
				isize = 5;
				break;
			case '-':
				array_push_list(program, minus_opti, 5);
				isize = 5;
				break;
			case '[':
				loop++;
				break;
			case ']':
				loop--;
				array_push_list(program, cmp, 5);
				array_push(program, 0x75);
				array_push(program, -loops[loop] - 7);
				isize = 7;
				break;
			case '.':
				array_push(program, 0xe8);
				array_push_list(program, empty_offset, 4);
				isize = 5;
				break;
			case ',':
				array_push(program, 0xe9);
				array_push_list(program, empty_offset, 4);
				isize = 5;
				break;
		}
		for (int i = 0; i < loop; i++) {
			loops[i] += isize;
		}
		last_symbol = c;
	}


	// delete & exit syscall
	char exit_syscall[] = {
		0xb8, 0, 0, 0, 0,
		0x48, 0x83, 0xf8, 0x64,
		0x7d, 0x7,
		0x66, 0x5b,
		0x48, 0xff, 0xc0,
		0xeb, 0xf3,

		0xb8, 0x3c, 0, 0, 0,
		0xbf, 0, 0, 0, 0,
		0xf, 0x5,
		0xc3
	};
	array_push_list(program, exit_syscall, 18 + 13);

	// read function
	const int read_adress = program->len * sizeof(char);
	char read_function[] = {
		0xb8, 0, 0, 0, 0,
		0xbf, 0, 0, 0, 0,
		0x48, 0x89, 0xe6,
		0x4c, 0x01, 0xd6,
		0x48, 0x83, 0xc6, 0x8,
		0xba, 0x01, 0, 0, 0,
		0x0f, 0x05,
		0xc3
	};
	array_push_list(program, read_function, 28);
	// write function
	const int write_adress = program->len * sizeof(char);
	char write_function[] = {
		0xb8, 0x1, 0, 0, 0,
		0xbf, 0x1, 0, 0, 0,
		0xba, 0x1, 0, 0, 0,
		0x48, 0x89, 0xe6,
		0x4c, 0x1, 0xd6,
		0x48, 0x83, 0xc6, 0x8,
		0xf, 0x5,
		0xc3
	};
	array_push_list(program, write_function, 28);

	for (size_t i = 0; i < program->len; i++) {
		if (program->data[i] == (char)0xe8 && program->data[i + 1] == (char)0xcc) {
			const int offset = write_adress - i - 5;
//			printf("offset %hhx\n", offset);
			program->data[i + 1] = (char)(offset & 0xff);
			program->data[i + 2] = (char)((offset & 0xff00) >> 8);
			program->data[i + 3] = (char)((offset & 0xff0000) >> 16);
			program->data[i + 4] = (char)((offset & 0xff000000) >> 24);
		}
		if (program->data[i] == (char)0xe9 && program->data[i + 1] == (char)0xcc) {
			const int offset = read_adress - i - 5;
//			printf("offset %hhx\n", offset);
			program->data[i] = 0xe8;
			program->data[i + 1] = (char)(offset & 0xff);
			program->data[i + 2] = (char)((offset & 0xff00) >> 8);
			program->data[i + 3] = (char)((offset & 0xff0000) >> 16);
			program->data[i + 4] = (char)((offset & 0xff000000) >> 24);	
		}
	}

	Elf64_Ehdr elfHeader = {
		.e_ident = {
			ELFMAG0, ELFMAG1, ELFMAG2,
			ELFMAG3,  // Magic number identifying ELF file format
			ELFCLASS64, ELFDATA2LSB,
			EV_CURRENT,  // ELF class, data encoding, and version
			ELFOSABI_NONE, 0, 0, 0, 0, 0, 0,
			0  // OS-specific identification (none in this case)
		},
		.e_type = ET_EXEC,        // Executable file type
		.e_machine = EM_X86_64,   // Target machine architecture
		.e_version = EV_CURRENT,  // ELF version
		.e_entry = 0x400000 + sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr),
		.e_phoff = sizeof(Elf64_Ehdr),  // Offset of the program header table
		.e_shoff = 0,  // Offset of the section header table (none in this case)
		.e_flags = 0,  // Processor-specific flags
		.e_ehsize = sizeof(Elf64_Ehdr),     // Size of ELF header
		.e_phentsize = sizeof(Elf64_Phdr),  // Size of program header entry
		.e_phnum = 1,                       // Number of program header entries
		.e_shentsize = 0,  // Size of section header entry (none in this case)
		.e_shnum = 0,      // Number of section header entries (none in this case)
		.e_shstrndx = 0  // Index of section header entry for section name strings
	};

	// Program header
	Elf64_Phdr programHeader = {
		.p_type = PT_LOAD,  // Type of the program header entry (loadable segment)
		.p_flags = PF_R | PF_X,  // Segment flags (readable and executable)
		.p_offset = 0,           // Offset of the segment in the file
		.p_vaddr = 0x400000,
		.p_paddr = 0,
		.p_filesz = sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr) + (program->len * sizeof(char)),
		.p_memsz = sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr) + (program->len * sizeof(char)),
		.p_align = 1
	};

	int fd = open(output_name, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR | S_IXUSR);
	if (fd == -1) {
		perror("open");
		exit(1);
	}

	// Write ELF header to the file
	ssize_t written = write(fd, &elfHeader, sizeof(Elf64_Ehdr));
	if (written == -1) {
		perror("write");
		close(fd);
		exit(1);
	}

	// Write program header to the file
	written = write(fd, &programHeader, sizeof(Elf64_Phdr));
	if (written == -1) {
		perror("write");
		close(fd);
		exit(1);
	}

	// Write program code to the file
	written = write(fd, program->data, program->len * sizeof(char));
	if (written == -1) {
		perror("write");
		close(fd);
		exit(1);
	}

	printf("program size : %x bytes\n", program->len * sizeof(char));
	close(fd);
	delete_array(program);
	return OK;
}
