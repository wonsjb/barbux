#include <stdlib.h>


int atoi(const char *nptr)
{
    int i,j,k,pos;
    k=0;
    if(nptr[0]=='-')
    {
	nptr ++;
	pos=-1; 
    }
    else pos=1;

    for(i=0;i<strlen(nptr);i++)
    {
	if(nptr[i]<'0' || nptr[i]>'9') return 0;
	j=nptr[i]-'0';
	k*=10;
	k+=(j*pos);
    }
    return k;
}

double atof(const char *nptr)
{
    int i,j;
    double pos;
    double k=0;
    if(nptr[0]=='-')
    {
	nptr ++;
	pos=-1.0; 
    }else pos=1.0;
    
    for(i=0;i<strlen(nptr);i++)
    {
	if((nptr[i]<'0' || nptr[i]>'9') && nptr[i]!='.') return 0;
	if (nptr[i]=='.') break;
	j=nptr[i]-'0';
	k*=10;
	k+=(j*pos);
    }
    
    if(i==strlen(nptr)) return k;

    for(j=i+1;j<strlen(nptr);j++)
    {
	if(nptr[j]<'0' || nptr[j]>'9') return 0;
	i=nptr[j]-'0';
	pos/=10;
	k+=(j*pos);
    }

    return k;
}
	
	


long atol(const char *nptr)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);
}

long long atoll(const char *nptr)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);
}

long long atoq(const char *nptr)
{
    printf("%s : fonction non implémentée\n",__FUNCTION__);
}


