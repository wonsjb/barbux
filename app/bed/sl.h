#ifndef	SL_H
#define SL_H

/* fonctions de la status-line */

void sldraw(void);		/* redessine les 2 lignes de la sl proprement */
#define	slprintf	sldprintf
void sldprintf(char *fmt,...);	/* ecriture en debut de ligne */
void slcprintf(char *fmt,...);	/* ecriture au centre de la ligne */
void slfprintf(char *fmt,...);	/* ecriture en fin de ligne */

#endif	/* SL_H	*/
