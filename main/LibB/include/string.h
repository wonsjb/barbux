/*********************************************************/
/* LibB - Fonctions outils sur les chaines de caractères */
/*********************************************************/

// Longueur max d'une chaine de caractères
#define MAX_LEN 1000

int memcopy(char * dest, char * src, int size);

int memcpy(char * dest, char * src, int size);
int memcmp(char * m1, char * m2, int size);

int stringnlen(int n, char * str);

int strcopy(char * dest, char * src);
int strcpy(char * dest, char * src);

int sprintf(char *buffer, const char *fmt, ...);

int printf(const char *fmt, ...);

void puts(char * str);

//int atoi(char * s);

void stringcat(char * str1, char * str2);

void crypt(char * str);

int stringncmp(char * c1, char * c2, int max);
int strncmp(char * c1, char * c2, int max);

char *strchr(const char *s, int c);

char *strrchr(const char *s, int c);
	      
