///////////////
// Gestion de la mémoire
//////////////



// Allocation d'une page mémoire
// entry - Adresse virtuelle où l'on veut insérer la page
// NumProcess: Numéro du process
unsigned int kpage_alloc(void * entry, int NumProcess);

int kpage_free(void * entry, int NumProcess);

unsigned int kpage_partage(void * entry, int NumProcess, void * mem);

int kpartage_free(void * entry, int NumProcess);

int FreeMemory(int NumProcess, unsigned int meminfo);
