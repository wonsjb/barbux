inline int strcpy(char * a,char * b)
{
    int i=0;
    while(b[i]!=0)
    {
	a[i]=b[i];
	i++;
    }
    a[i]=0;
}

inline int strncpy(char * a,char * b, int n )
{
    int i=0;
    while(b[i]!=0 && i<n)
    {
	a[i]=b[i];
	i++;
    }
    a[i]=0;
}
