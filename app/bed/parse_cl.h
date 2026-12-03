#ifndef PARSE_CL_H
#define PARSE_CL_H

int parse_cl(int argc,char **argv);
void parse_cl_help(void);
char* parse_cl_get_opt(char *opt);		/* options avec arg */
char* parse_cl_get_optn(char *opt,int n);	/* avec x arg */
int parse_cl_has_opt(char *opt);			/* options sans arg */
char *parse_cl_get_arg(int n);
void parse_cl_end(void);

#endif	/* PARSE_CL_H */
