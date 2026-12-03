/**************************/
/* misc.h                 */
/**************************/
/* Fichier d'en tête pour */
/* la LibB - Barbux       */
/**************************/
/* Attention! Ne peut pas */
/* être exécuté sous      */
/* Linux                  */
/**************************/


// TODO Gérer les sémaphores


/* Ce fichier d'en tête gère les appels systèmes ne rentrant dans aucune autre catégorie (eh oui!) */

// Renvoie le temps utilisé par un process
int gettime(); // Appel système n°31

// Renvoie le nombre de secondes écoulées depuis le démarrage de la machine
int uptime(); // Appel système n°32

// Fonction P d'utilisation des sémaphores
//int P(sem s); // Appel système n°33

// Focntion V d'utilisation des sémaphores
//int V(sem s); // Appel système n°34

