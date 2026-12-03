#ifndef FILE_H
#define FILE_H

typedef struct line *line;
typedef struct bed_file_t *bed_file;

#define MAX_LINE_LENGTH	1024

#define DEB 	0
#define CUR 	1
#define END 	2

#define EXEC 	1
#define WRITE 	2
#define READ 	4

/* ouvre un fichier en le copiant dans un repertoire temporaire pour nous simplifier la vie */
bed_file open_file(const char *path);
/* syncronise le fichier editer avec son original */
//int sync_file(bed_file f);
/* ecrit le fichier edite ailleurs, cet autre fichier devient le fchier courant */
//int copy_file(bed_file f,const char *path);
/* efface le fichier temp et libere la struct */
int close_file(bed_file f);
//int read_file(bed_file f,char *buf,int nb);
//int write_file(bed_file f,char *buf,int nb);
//int seek(bed_file f,int off,int pos);
//int get_lines_file(bed_file f);
//int get_cur_line_file(bed_file f);
//int goto_line_file(bed_file f,int n);

const char *get_name(bed_file b);
int get_nbli(bed_file b);
int get_li(bed_file b);
int get_nbca(bed_file b);
int get_ca(bed_file b);
line get_line(bed_file b,int n);
int get_len(line l);
int get_pos(line l);
const char *get_txt(line l);
char **get_txt2(line l);
int aff_file(bed_file b);
int jump(bed_file b,int n);
int is_modified(bed_file b);
int write_file(bed_file b);
int set_search(bed_file b,char *s,int len);
int find_next(bed_file b);
int file_goto(bed_file b,int n);

#endif 	/* FILE_H */
