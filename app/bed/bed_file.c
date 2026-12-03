#include <file.h>
#include "string.h"
#include <mem.h>

#include <bcurses.h>

#include "bed.h"

#define MODIFIED	1

struct line {
	int	pos,len;
	char	*s;
};

struct bed_file_t {
	char	*name;		// nom
	int	off,len;	// offset / taille en octets (sert a rien)
	int	cur,nbli;	// ligne courant / nb total
	line	*li;		// tableau de lignes
	int	flag;		// tjr util
	char	*search;	// chaine actuellement recherchee
};

bed_file open_file(const char *path)
{
	int fd;
	bed_file b;
	char buf[MAX_LINE_LENGTH+1],*buf2;
	int i,n;
	if (!path ||!*path)
		return NULL;
	fd=open((char*)path,O_RDONLY);
	if (fd<-1)
		return NULL;
#define SEEK_SET 0
	seek(fd,0,SEEK_SET);
	b=(bed_file)bed_malloc(sizeof(struct bed_file_t));
	b->name=(char*)bed_malloc((1+(n=strlen(path)))*sizeof(char));
	strncpy(b->name,path,n);
	b->name[n]='\0';
	b->cur=b->nbli=0;
	b->off=b->len=0;
	memset(buf,0,sizeof(buf));
	i=0;
	n=MAX_LINE_LENGTH;
	while((n=read(fd,buf+i,n))) {
		b->len+=n;
		buf[i+n]='\0';
		for(buf2=buf;buf2[i]!='\0';) {
			if (buf2[i++]!='\n')
				continue;
			if (b->cur>=b->nbli)
				b->li=(line*)bed_realloc(b->li,(b->nbli+=1024)*sizeof(line));
			b->li[b->cur]=(line)bed_malloc(sizeof(struct line));
			b->li[b->cur]->pos=0;
			b->li[b->cur]->len=--i;
			b->li[b->cur]->s=(char*)bed_malloc((i+1)*sizeof(char));
			strncpy(b->li[b->cur]->s,buf2,i);
			b->li[b->cur]->s[i]='\0';
			b->cur++;
			n-=++i;
			buf2+=i;
			i=0;
		}
		if (buf==buf2)
			bed_panic("open_file","ligne %d trop longue (max:%d)",b->cur+1,MAX_LINE_LENGTH);
		if (i)
			memmove(buf,buf2,i);
		n=MAX_LINE_LENGTH-i;
//		memset(buf+i,0,n);
	}
	close(fd);
	b->nbli=b->cur;
	b->cur=0;
	b->li=(line*)bed_realloc(b->li,b->nbli*sizeof(line));
	b->search=NULL;
	return b;
}

int close_file(bed_file f)
{
	int i;
	if (!f)
		return -1;
	bed_free(f->name);
	for(i=0;i<f->nbli;i++)
		bed_free(f->li[i]);
	bed_free(f->li);
	if (f->search)
		bed_free(f->search);
	bed_free(f);
	return 0;
}

int get_nbli(bed_file b)
{
	if (!b)
		return -1;
	return b->nbli;
}

int get_li(bed_file b)
{
	if (!b)
		return -1;
	return b->cur+1;
}

int get_nbca(bed_file b)
{
	if (!b)
		return -1;
	return b->len;
}

int get_ca(bed_file b)
{
	if (!b)
		return -1;
	return b->off;
}

line get_line(bed_file b,int n)
{
	if (!b)
		return NULL;
	if (n>0 && n<=b->nbli)
		return b->li[n-1];
	return NULL;
}

int get_len(line l)
{
	if (!l)
		return -1;
	return l->len;
}

int get_pos(line l)
{
	if (!l)
		return -1;
	return l->pos;
}

const char *get_txt(line l)
{
	if (!l)
		return NULL;
	return (const char *)l->s;
}

char **get_txt2(line l)
{
	if (!l)
		return NULL;
	return &(l->s);
}

int aff_file(bed_file b)
{
	int i,i2,j,n;
	char *s=NULL,*t,*u;
	int tab;
	if (!b)
		return 0;
	n=min(LINES-2,b->nbli-b->cur);
	for(i=i2=0;i<n;i++,i2++) {
		mvaddnstr(i,0,(s=b->li[i2+b->cur]->s),80);
		if (b->search)
			for(tab=0,u=t=s;t!=(NULL+1) && ((int)(t-s))<80;u=++t)
				if ((t=strstr(t,b->search)) && ((int)(t-s))<80){
					for(;u && (u=strstr(u,"\t"))<t && u;u++,tab++);
					mvchgat(i,(int)(t-s)+7*tab,strlen(b->search),A_BOLD,3,NULL);
				}
		if (b->li[i+b->cur]->len>80)
			for(j=80;i<LINES-2 && j<b->li[i2+b->cur]->len;j+=79) {
				mvaddch(++i,0,ACS_RARROW);
				mvchgat(i,0,1,A_ALTCHARSET,2,NULL);
				mvaddnstr(i,1,(s=b->li[i2+b->cur]->s+j),79);
				if (b->search)
					for(tab=0,u=t=s;t!=(NULL+1) && ((int)(t-s))<79;u=++t)
						if ((t=strstr(t,b->search)) && ((int)(t-s))<79) {
							for(;u && (u=strstr(u,"\t"))<t && u;u++,tab++);
							mvchgat(i,(int)(t-s),strlen(b->search)+7*tab,A_BOLD,3,NULL);
						}
			}
	}
	for(;i<LINES-2;i++) {
		mvaddch(i,0,'>');
		mvchgat(i,0,1,A_NORMAL,2,NULL);
	}
	refresh();
	if (b->cur>=b->nbli) {
		move(0,0);
		return 0;
	}
	for(tab=0,u=b->li[b->cur]->s,t=u+b->li[b->cur]->pos;
			u && (u=strstr(u,"\t"))<t && u;u++,tab++);
	move(0,b->li[b->cur]->pos+7*tab);
	return b->li[b->cur]->pos+7*tab;
}

const char *get_name(bed_file b)
{
	if (!b)
		return NULL;
	return (const char*)b->name;
}

int jump(bed_file b,int n)
{
	int i;
	if (!b)
		return -1;
	i=max(0,min(b->cur+n,b->nbli));
	return (1+(b->cur=i));
}

int is_modified(bed_file b)
{
	if (!b)
		return -1;
	return b->flag & MODIFIED;
}

int write_file(bed_file b)
{
	int i,fd;
	if (!b)
		return -1;
	fd=open(b->name,O_WRONLY);
	if (fd<0)
		return -1;
	for(i=0;i<b->nbli;i++)
		write(fd,b->li[i]->s,b->li[i]->len);
	close(fd);
	return i;
}

int set_search(bed_file b,char *s,int len)
{
	if (!b)
		return -1;
	b->search=(char*)bed_malloc((len+1)*sizeof(char));
	strncpy(b->search,s,len);
	b->search[len]='\0';
	return 0;
}

int find_next(bed_file b)
{
	char *s;
	int i;
	if (!b)
		return -1;
	if (!b->search)
		return -1;
	i=b->cur;
	if (i>=b->nbli)
		return 0;
	if ((s=strstr(b->li[b->cur]->s+b->li[b->cur]->pos+1,b->search))) {
		b->li[b->cur]->pos=(int)(s-b->li[b->cur]->s);
		return 1;
	}
	for(b->cur++;b->cur<b->nbli;b->cur++)
		if ((s=strstr(b->li[b->cur]->s,b->search))) {
			b->li[b->cur]->pos=s-b->li[b->cur]->s;
			return 1;
		}
	b->cur=i;
	return 0;
}

int find_prev(bed_file b)
{
	char *s;
	int i;
	if (!b)
		return -1;
	if (!b->search)
		return -1;
	i=b->cur;
	if (i<0)
		return 0;
/**/	if ((s=strstr(b->li[b->cur]->s+b->li[b->cur]->pos+1,b->search))) {
		b->li[b->cur]->pos=(int)(s-b->li[b->cur]->s);
		return 1;
	}
	for(b->cur--;b->cur<b->nbli;b->cur--)
/**/		if ((s=strstr(b->li[b->cur]->s,b->search))) {
			b->li[b->cur]->pos=s-b->li[b->cur]->s;
			return 1;
		}
	b->cur=i;
	return 0;
}
int file_goto(bed_file b,int n)
{
	int i;
	if (!b)
		return -1;
	i=max(0,min(n,b->nbli));
	return (1+(b->cur=i));
}

