int main(int argc, char ** argv)
{
    char buff[512];
    if (argc!=3)
    {
	printf("usage: %s <nom du fichier kernel> <nom dans l'image>\n",argv[0]);
	exit(1);
    }
    
    setuid(0);
    setgid(0);
    
    sprintf(buff,"cp %s tmp/d7r/%s",argv[1],argv[2]);
    
    system("mount -t vfat tmp/d7 tmp/d7r -o loop");
    
    system(buff);
    
    system("umount tmp/d7");
    return 0;
}
