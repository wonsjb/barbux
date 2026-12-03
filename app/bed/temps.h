#ifndef	TEMPS_H
#define	TEMPS_H

typedef struct temps_t *temps;
temps temps_new(void);
void temps_free(temps t);
int temps_get_annee(temps t);
int temps_get_mois(temps t);
int temps_get_jour(temps t);
int temps_get_heure(temps t);
int temps_get_minute(temps t);
int temps_get_seconde(temps t);
temps temps_update(temps t);

#endif	/* TEMPS_H */
