/* $Id: memprocess.h,v 1.3 2006/09/11 18:06:23 barbux Exp $ */


// MemProcess.h
// Gestion de la mémoire lors de la création d'un process




// Cette structure contient toutes les informations relatives à la création d'un process
// Elle est décomposée en 2 parties: la partie in qui contient les informations à donner,
// et la partie out, qui contient les informations indiquées par la structure.

typedef struct MemProc
{
  struct ProcIn
  {
    int NumProcess; // Le numéro du process que l'on va créer
    int NbCodePage; // Le nombre de pages à réserver pour le code
    void * CodeEntry; // L'adresse virtuelle où implanter les pages de code
    int NbDataPages; // Le nombre de pages à réserver pour les data
    void * DataEntry; // L'adresse virtuelle où implanter les data
    int NbStackPages; // Le nombre de pages à réserver pour la pile
    void * StackEntry; // L'adresse virtuelle où implanter la pile. Attention: la pile va vers le bas. C'est donc l'adressse supérieure
  } In;


  struct ProcOut
  {
    void * CodeEntry; // Adresse virtuelle du code dans l'espace kernel
    void * DataEntry; // Adresse virtuelle du data dans l'espace kernel
    void * StackEntry; // Adresse virtuelle du stack dans l'espace kernel
    unsigned long cr3; // cr3 du process
  } Out;
} MemProc;

struct process;

// Cette fonction prend une structure MemProc en paramètre. Elle créé les zones mémoires demandées dans In, et les mappe dans
// l'espace kernel aux adresses indiquées dans Out. Ainsi, le kernel peut copier le code, les données et la pile.
int create_mem_process(MemProc * memProc, struct process * proc);

// 0 -> Tout va bien
// < 0 -> Certaines pages n'ont pas été libérées
int kernel_clean(MemProc * memProc);

// Cette fonction supprime les entrées mémoire d'un process, et libère toutes les ressources mémoires utilisées (Oui, c'est bien!)
int free_mem_process(unsigned long cr3, unsigned int meminfo);






