#include "console.h"
#include "fichier.h"
#include "string.h"

typedef struct part
{
	unsigned char boot;
	unsigned char tete_debut;
	unsigned char sect_debut;
	unsigned char cyl_debut;
	unsigned char type;
	unsigned char tete_fin;
	unsigned char sect_fin;
	unsigned char cyl_fin;
	unsigned long sect_sb;
	unsigned long taille;
} __attribute__((packed)) part_t;

typedef struct secteur_0 {
	unsigned char mbr[0x1be];
	part_t part1;
	part_t part2;
	part_t part3;
	part_t part4;
	unsigned char magic[2];
} __attribute__((packed)) secteur_0_t;

secteur_0_t s0;

char util[4];

void commande( char commande )
{
	char lu[1];
	
	switch (commande)
	{
		case 'p':
			printf("%s \n", "Flags TeteDebut SectDebut CylDebut Type TeteFin SectFin CylFin SectSb Taille");
			printf("%d   %d   %d   %d   %d   %d   %d   %d   %d   %d\n", s0.part1.boot, s0.part1.tete_debut, s0.part1.sect_debut, s0.part1.cyl_debut, s0.part1.type, s0.part1.tete_fin, s0.part1.sect_fin, s0.part1.cyl_fin, s0.part1.sect_sb, s0.part1.taille);
			printf("%d   %d   %d   %d   %d   %d   %d   %d   %d   %d\n", s0.part2.boot, s0.part2.tete_debut, s0.part2.sect_debut, s0.part2.cyl_debut, s0.part2.type, s0.part2.tete_fin, s0.part2.sect_fin, s0.part2.cyl_fin, s0.part2.sect_sb, s0.part2.taille);
			printf("%d   %d   %d   %d   %d   %d   %d   %d   %d   %d\n", s0.part3.boot, s0.part3.tete_debut, s0.part3.sect_debut, s0.part3.cyl_debut, s0.part3.type, s0.part3.tete_fin, s0.part3.sect_fin, s0.part3.cyl_fin, s0.part3.sect_sb, s0.part3.taille);
			printf("%d   %d   %d   %d   %d   %d   %d   %d   %d   %d\n", s0.part4.boot, s0.part4.tete_debut, s0.part4.sect_debut, s0.part4.cyl_debut, s0.part4.type, s0.part4.tete_fin, s0.part4.sect_fin, s0.part4.cyl_fin, s0.part4.sect_sb, s0.part4.taille);
//			printf("%x %x %d\n", s0.magic[0], s0.magic[1], sizeof(secteur_0_t));
			break;
		case 'n':
			if(util[0])
			{
				printf("%s","La partition numero 1 sera utilisee\n");
			} else if(util[1])
			{
				printf("%s","La partition numero 2 sera utilisee\n");
			} else if(util[2])
			{
				printf("%s","La partition numero 3 sera utilisee\n");
			} else if(util[3])
			{
				printf("%s","La partition numero 4 sera utilisee\n");
			} else 
			{
				printf("%s", "Aucune partition primaire disponible\n");
			}
			break;			
	}
			
}

int main()
{
  char lu;
  char periph[11];
  int hd_desc;
  char a[512];
  int tmp;
  debut:
  printf("%s \n", "Disque dur a editer :");
  printf("%s \n","1) hda");
  printf("%s \n","2) hdb");
  printf("%s \n","3) hdc");
  printf("%s \n","4) hdd");
  read(0, &lu, 1);
  switch(lu)
  {
  	case '1':
		strncpy(periph, "/devfs/hda", 11);
		break;
  	case '2':
		strncpy(periph, "/devfs/hdb", 11);
		break;
  	case '3':
		strncpy(periph, "/devfs/hdc", 11);
		break;
  	case '4':
		strncpy(periph, "/devfs/hdd", 11);
		break;
	default:
		printf("Erreur \n");
		goto debut;
  }
  hd_desc = open(periph, 0);
  read(hd_desc, &s0, 512);
  close(hd_desc);
  printf("ICI boudiou\n");
  tmp = open("/devfs/hda1",1);
  a[0] = 1;
  a[1] = 1;
  a[2] = 1;
  a[3] = 1;
  a[4] = 1;
  a[5] = 1;
  a[6] = 1;
  a[0] = 1;
  write(tmp,a ,512);
  close(tmp);

  if(s0.part1.tete_debut == 0)
  {
  	util[0] = 1;
  } else
  {
  	util[0] = 0;
  }
   if(s0.part2.tete_debut == 0)
  {
  	util[1] = 1;
  } else
  {
  	util[1] = 0;
  }
 if(s0.part3.tete_debut == 0)
  {
  	util[2] = 1;
  } else
  {
  	util[2] = 0;
  }
 if(s0.part4.tete_debut == 0)
  {
  	util[3] = 1;
  } else
  {
  	util[3] = 0;
  }

  
//  s0.part1.type = 66;
  
/*  hd_desc = open(periph, 1);
  write(hd_desc, s0, 512);
  close(hd_desc);*/
 
 
  while(1)
  {
  	printf("%s", "Commande : \n");
	read(0, &lu, 1);
	if(lu == 'q')
	{
		return 0;
	}

	commande(lu);
  }
  return 0;
}
