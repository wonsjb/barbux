#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>


int NumFile;

void initfloppy()
{
  NumFile = open("disk", O_RDONLY);
}

void readsector(int nb, char * buf)
{
  lseek(NumFile, 512*nb, SEEK_SET);
  read(NumFile, buf, 512);
}

void writesector(int nb, char * buf)
{
  lseek(NumFile, 512*nb, SEEK_SET);
  write(NumFile, buf, 512);
}

void closefloppy()
{
  close(NumFile);
}
