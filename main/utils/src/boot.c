#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>



int main(int argc, char ** argv)
{
    int i,j;
    char buf[512];
    if (argc!=3)
    {
	printf("usage: %s <secteur boot> <floppy device>\n",argv[0]);
	exit(1);
    }
    i=open(argv[1],O_RDONLY);
    j=open(argv[2],O_RDWR);

    read(i,buf,3);
    write(j,buf,3);
    
    lseek(i,0x3e,SEEK_SET);
    lseek(j,0x3e,SEEK_SET);
    
    read(i,buf,512-0x3e);
    write(j,buf,512-0x3e);
    return 0;
}
