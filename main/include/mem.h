///////////////
// Gestion de la mémoire
//////////////



// Allocation d'une page mémoire
// entry - Adresse virtuelle où l'on veut insérer la page
// NumProcess: Numéro du process
unsigned int kpage_alloc(void * entry, unsigned long cr3);

int kpage_free(void * entry, unsigned long cr3);

unsigned int kpage_partage(void * entry, unsigned long cr3, void * mem);

int kpartage_free(void * entry, unsigned long cr3);

int FreeMemory(unsigned long cr3, unsigned int meminfo);

int GetUsedMemory();
