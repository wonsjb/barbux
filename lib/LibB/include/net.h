/**************************/
/* net.h                  */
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


// Ouvrir une socket

int socket(int type, unsigned short port);

// types 
#define UDP 10
#define TCP_CLIENT 11
#define TCP_SERVEUR 12

struct paquet_udp
{
    unsigned short taille;
    unsigned short port;
    unsigned int ip;
    char data[4];   // en fait, beaucoup plus, car on fait un kalloc(sizeof(struct paquet_udp) + taille data);
};

