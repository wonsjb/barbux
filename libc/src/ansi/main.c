void __libc_csu_fini()
{
}

void __libc_csu_init()
{
}

int main(int argc, char ** argv);

void __libc_start_main()
{
    char *argv[2];
    char name[10];
    name[0] = 0;
    argv[0] = name;
    argv[1] = 0;
    main(1,argv);
}
