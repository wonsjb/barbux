/**************************/
/* mem.h                  */
/**************************/
/* Fichier d'en tête pour */
/* la LibB - Barbux       */
/**************************/
/* Attention! Ne peut pas */
/* être exécuté sous      */
/* Linux                  */
/**************************/

/* Interface pour les appels systèmes réseaux */

// Ecrire un paquet raw
int netraw(int ip, char * data, int length);

