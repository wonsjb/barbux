#include <misc.h>
#include <stdlib.h>

#include "bed.h"

struct temps_t
{
	int annee;
	int mois;
	int jour;
	int heure;
	int minute;
	int seconde;
};

temps temps_new(void)
{
	temps tmp;
	tmp=(temps)bed_malloc(sizeof(struct  temps_t));
	if (tmp==NULL)
		return NULL;
	return temps_update(tmp);
}

void temps_free(temps t)
{
	bed_free(t);
}

int temps_get_annee(temps t)
{
	return t->annee;
}

int temps_get_mois(temps t)
{
	return t->mois;
}

int temps_get_jour(temps t)
{
	return t->jour;
}

int temps_get_heure(temps t)
{
	return t->heure;
}

int temps_get_minute(temps t)
{
	return t->minute;
}

int temps_get_seconde(temps t)
{
	return t->seconde;
}

temps temps_update(temps t)
{
	int t0;
	t0=gettime();
	t->seconde=t0%60;
	t0/=60;
	t->minute=t0%60;
	t0/=60;
	t->heure=t0%24;
	t0/=24;
	t->jour=1+t0%31;
	t0/=31;
	t->mois=t0%12;
	t0/=12;
	t->annee=t0;
	return t;
}

