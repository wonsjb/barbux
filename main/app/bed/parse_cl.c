#include "string.h"
#include <file.h>
#include <stdio.h>

#include "bed.h"

typedef struct cl_t *cl;
typedef struct opt_t *opt;
typedef struct arg_t *arg;

void free_cl(cl c);
int add_cl(cl *c,char *nom,char **argv,int n);
void free_arg(arg a);
int add_arg(arg *a,const char *argv);

struct opt_t
{
	char *nom;
	char *nom2;
	char *opt;
	int narg;
	int ut;
};

struct arg_t
{
	char *arg;
	arg suiv;
};

struct cl_t
{
	char *nom;
	char **arg;
	int narg;
	cl prec;
	cl suiv;
};

struct opt_t options[] = {
	{"-h",		"--help",	"help",	0,	0,},
	{NULL,		NULL,		NULL,	-1,	0,},
};

cl command_line=NULL;
arg args=NULL;

int parse_cl(int argc,char **argv)
{
	char *cur;
	opt ccur;
	int i,n;
	if (command_line!=NULL) free_cl(command_line);
	if (args!=NULL) free_arg(args);
	for(n=1,cur=argv[n++];argc>=n;cur=argv[n++]) {
		for(i=0,ccur=options+(i++);ccur->nom!=NULL;ccur=options+(i++))
			if (!strcmp(ccur->nom,cur) ||!strcmp(ccur->nom2,cur)) break;
		if (ccur->nom!=NULL) {
			if (ccur->ut!=0 || (n+=ccur->narg)>=argc) {
				free_cl(command_line);
				return 0;
			}
			ccur->ut=1;
			if (!add_cl(&command_line,ccur->opt,&cur,ccur->narg)) {
				free_cl(command_line);
				free_arg(args);
				return 0;
			}
		} else { /* options inexistatne || argument */
			if (!add_arg(&args,cur)) {
				free_cl(command_line);
				free_arg(args);
				return 0;
			}
		}
	}
	return 1;
}

void parse_cl_help(void)
{
	write(2,"Not available\n",14);
}

char* parse_cl_get_opt(char *opt)
{
	cl c;
	for(c=command_line;c->suiv!=NULL;c=c->suiv)
		if (!strcmp(c->nom,opt))
			if (c->narg>0) return c->arg[0];
	return NULL;
}

char* parse_cl_get_optn(char *opt,int n)
{
	cl c;
	if(!command_line) return NULL;
	for(c=command_line;c->suiv!=NULL;c=c->suiv)
		if (!strcmp(c->nom,opt))
			if (c->narg>=n) return c->arg[n];
	return NULL;
}

int parse_cl_has_opt(char *opt)
{
	cl c;
	if(!command_line) return 0;
	for(c=command_line;c->suiv!=NULL;c=c->suiv)
		if (!strcmp(c->nom,opt)) return 1;
	return 0;
}

char *parse_cl_get_arg(int n)
{
	arg a;
	int i;
	if(!args) return NULL;
	for(a=args,i=1;a->suiv!=NULL && i<n;a=a->suiv,i++);
	if (i!=n) return NULL;
	return a->arg;
}

void parse_cl_end(void)
{
	free_cl(command_line);
	free_arg(args);
}

void free_cl(cl c)
{
	char **b;
	int i;
	if (!c) return;
	free_cl(c->prec);
	free_cl(c->suiv);
	bed_free(c->nom);
	for(i=0,b=c->arg;i<c->narg;b++,i++) bed_free(*b);
	bed_free(c->arg);
	bed_free(c);
}

void free_arg(arg a)
{
	if (!a) return;
	free_arg(a->suiv);
	bed_free(a->arg);
	bed_free(a);
}

int add_cl(cl *c,char *nom,char **argv,int n)
{
	int len,i;
	cl tmp,tmp2;
	tmp=(cl)bed_malloc(sizeof(struct cl_t));
	tmp->narg=n;
	len=strlen(nom);
	tmp->nom=(char*)bed_malloc((len+1)*sizeof(char));
	if(len) strncpy(tmp->nom,nom,len);
	tmp->nom[len]='\0';
	tmp->arg=(char**)bed_malloc(n*sizeof(char*));
	if (len!=0) {
		for(i=0;i<n;i++) {
			len=strlen(argv[i+1]);
			tmp->arg[i]=(char*)bed_malloc((len+1)*sizeof(char));
			strncpy(tmp->arg[i],argv[i+1],len);
			tmp->arg[i]='\0';
		}
	} else {
		len=strlen(argv[0]);
		tmp->arg[0]=(char*)bed_malloc((len+1)*sizeof(char));
		strncpy(tmp->arg[0],argv[0],len);
		tmp->arg[0]='\0';
	}
	tmp->suiv=NULL;
	if (*c) {
		for(tmp2=*c;tmp2->suiv!=NULL;tmp2=tmp2->suiv);
		tmp2->suiv=tmp;
	} else {
		*c=tmp;
		tmp->suiv=NULL;
	}
	return 1;
}

int add_arg(arg *a,const char *argv)
{
	int len;
	arg tmp,t;
	tmp=(arg)bed_malloc(sizeof(struct arg_t));
	if (*a) {
		for(t=*a;t->suiv!=NULL;t=t->suiv);
		t->suiv=tmp;
	} else {
		*a=tmp;
	}
	tmp->suiv=NULL;
	len=strlen(argv);
	tmp->arg=(char*)bed_malloc(sizeof(char)*(len+1));
	strncpy(tmp->arg,argv,len);
	tmp->arg[len]='\0';
	return 1;
}
