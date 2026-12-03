/* $Id: mk_bsyms.c,v 1.3 2006/10/17 19:56:22 rmp91 Exp $ */

/*
 * mk_bsyms.c
 *
 * Generate the barbux symbol table, used as a kernel module
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>

#include "../../kernel/include/list.h"
#include "../../kernel/include/module.h"
#include "../../kernel/include/syms.h"

#define TARGET_ADDR_SIZE 4


static size_t parse_line(struct list_head *, char *);
static void write_symtable(int, struct list_head *, size_t);
static const char *get_prog_name (const char *);
static char *strip_eol (char *);
static void usage (const char *);
int main(int, char **);

static void usage (const char *prog)
{
	fprintf (stderr, "Usage: %s in_file out_file\n", prog);
}

int main (int argc, char **argv)
{
	FILE *fd_in;
	int fd_out;
	char buf[512];
	int line;
	struct list_head list;
	size_t sz, val;
	
	if (argc != 3) {
		usage(get_prog_name(argv[0]));
		return -1;
	}
	
	fd_in = fopen(argv[1], "r");
	if (fd_in == NULL) {
		perror("fopen()");
		return -1;
	}

	fd_out = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 00644);
	if (fd_out < 0) {
		perror("open()");
		fclose(fd_in);
		return -1;
	}

	memset(buf, 0, 512);
	LIST_INIT(&list);
	line = 0;
	sz = 0;

	while (fgets(buf, 511, fd_in))
	{
		line++;
		val = parse_line(&list, strip_eol(buf));
		if (val <= 0)
		{
			fprintf(stderr, "Parse error at line %d\n", line);
			fclose(fd_in);
			close(fd_out);
			return -1;
		}
		sz += val;
		memset(buf, 0, 512);
	}

	fclose(fd_in);

	write_symtable(fd_out, &list, sz);

	close(fd_out);

	return 0;
}

static size_t parse_line(struct list_head *l, char *s)
{
	struct symbol *sym;
	char *ret;
	size_t sz = 0;
	char c;
	
	sym = (struct symbol *) malloc(sizeof(struct symbol));

	/* Chars 0-7: symbol addr in ASCII hex string */
	c = s[8];
	s[8] = 0;
	sym->addr = (void *) strtoul(s, &ret, 16);
	
	if (*ret) {
		fprintf(stderr, "parse_line(): invalid address %s\n", s);
		goto error;
	}

	/* Char 9: symbol type */
	s = &s[9];
	if (c != ' ') {
		fprintf(stderr, "parse_line(): invalid 1st separator '%c'\n", c);
		goto error;
	}
	if (!isalpha((int) *s) && *s != '?') {
		fprintf(stderr, "parse_line(): invalid type '%c'\n", *s);
		goto error;
	}
	sym->type = *s++;

	/* Char 11+: symbol address */
	if (*s != ' ') {
		fprintf(stderr, "parse_line(): invalid 2nd separator '%c'\n", *s);
		goto error;
	}
	s++;
	if (*s == 0) {
		fprintf(stderr, "parse_line(): empty function name!\n");
		goto error;
	}
	sz = strlen(s) + 1;
	sym->name = (const char *) malloc(sz);
	strcpy((char *) sym->name, s);

	LIST_INSERT_TAIL(l, &sym->link);

	/* Calculate symbol entry size and pad if needed */
	sz += TARGET_ADDR_SIZE + 1;
	if (sz % TARGET_ADDR_SIZE)
		sz += TARGET_ADDR_SIZE - (sz % TARGET_ADDR_SIZE);

	return sz;

error:
	free(sym);
	return 0;
}


static void write_symtable(int fd, struct list_head *l, size_t sz)
{
	struct bmodule_header bh;
	struct symbol *s;
	struct list_head *e;
	int pad;
	char zero = 0;

	/* Write header */
	bh.magic = BMODULE_MAGIC;
	bh.model = BM_SYMTABLE_MAGIC;
	bh.size = (uint32_t) sz;
	bh.cksum = - (bh.magic + bh.model + bh.size);

	write(fd, &bh, sizeof(struct bmodule_header));

	/* Write the symbols */
	LIST_FOREACH(l, e)
	{
		uint32_t addr32;
		s = (struct symbol *) e;
		addr32 = (uint32_t)(uintptr_t) s->addr;

		pad = write(fd, &addr32, TARGET_ADDR_SIZE);
		pad += write(fd, &s->type, 1);
		pad += write(fd, s->name, strlen(s->name) + 1);
		while (pad % TARGET_ADDR_SIZE) {
			write(fd, &zero, 1);
			pad++;
		}
	}
}

static char *strip_eol (char *s)
{
	char *str = s;

	while (*str && *str != '\n' && *str != '\r') str++;
	*str = 0;
	
	return s;
}

static const char *get_prog_name (const char *path)
{
	const char *p = path;

	while (*p) p++;

	while (p > path && *p != '/') p--;

	if (*p == '/')
		p++;
	return p;
}
