#include<stdio.h>

char deps[200][2][200]

int version1;
int version2;
int version3;

int genereconf()
{


    return 0;
}

int generedeps()
{

    char name[200];
    char val;
    FILE * f = fopen(".config","r");

    FILE * main = fopen("main.c","w");

    fscanf(f,"version %d %d %d",&version1,&version2,&version3);

    fprintf(main,"#define BARBUX_BANNER \"\\033\\006Barbux\\033\\007 version \\033\\005%d.%d.%d\\033\\007 en cours de chargement...\\n\"",version1,version2,version3);
    
    

    while(fscanf(f,"%s %c",name, &val)>0)
    {
	
    }

    FILE * deps = fopen("Makefile.deps","w");
    
    fprintf("KERDEPS = ");
    for(i=0; i<nbdep(); i++)
    {
	fprintf("%s ",dep(i));
    }
    fprintf("\n");
    
    for(i=0; i<nbdep(); i++)
    {
	fprintf("$(OBJDIR)%s: $(SRCDIR)%s\n",dep(i),depsrc(i));
	fprintf("\tgcc gcc -I$(INCREP) $(OPT%cFLAGS) -c $(SRCREP)%s -o $(OBJREP)%s\n\n",(isc(i))?'C':'A',depsrc(i),dep(i));
    }

    fprintf("$(OBJREP)system: $(KERDEPS)\n");
    fprintf("\tld $(LINKFLAGS) $(KERDEPS) -o $(OBJREP)systemelf -M > mappage_kernel\n");
    fprintf("\tobjcopy -O binary -R .note -R .comment -R .stab -R .stabstr $(OBJREP)systemelf $(OBJREP)system\n");

    fclose(deps);
    
    return 0;
}

int main(int argc, char ** argv)
{
    genereconf();
    generedeps();

    return 0;
}
