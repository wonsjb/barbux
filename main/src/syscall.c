#include <process.h>
#include <erreur.h>
#include <stdio.h>
#include <barbux.h>
#include <fichier.h>
#include <fat12.h>
#include <floppy.h>
#include <mem.h>
#include <string.h>
#include <memzone.h>
#include <socket.h>
#include <console.h>
#include <clavier.h>

#ifdef NEWMM
#include <paging.h>
#endif

#define SYSTEM 3
int process_en_attente;

static char buffer_name[256];
//#define STRACE

#ifdef STRACE 
#define SYSENTRY printk("Entree dans %s\n",__FUNCTION__);
#define SYSEND printk("Sortie de %s\n",__FUNCTION__);
#else
#define SYSENTRY ;
#define SYSEND ;
#endif


int do_sleep(unsigned long time)
{
    unsigned long tmp;
    tmp=time;
    tmp *= HZ;
    tmp+=jiffies;
    get_system_cr3();
    current->state=SLEEPING;
    current->tts=tmp;
    current->ttl = 0;
    get_user_cr3();
    reschedule=1;
    return 0;    
}

int do_usleep(unsigned long time)
{
    unsigned long tmp;
    tmp=time;
    tmp *= HZ;
    tmp /=1000;
    tmp+=jiffies;
    get_system_cr3();
    current->state=SLEEPING;
    current->tts=tmp;
    current->ttl = 0;
    get_user_cr3();
    reschedule=1;
    return 0;
}

int do_putchar(char ch)
{
    get_system_cr3();
    SYSENTRY;
   
    panic("utilisation de putchar\n");
    putchar(current->console,ch);
    SYSEND; 
    get_user_cr3();
    return 0;
}

char do_getchar(int block)
{
    char a;
    get_system_cr3();
    SYSENTRY;
  
    panic("utilisation de getchar\n");
    a=getchar_clavier(current->console);
    
    if (a == -1 && block)
    {
	process_en_attente = 1;
	current->state=STOPPED;
	current->ttl = 0;
	//wait_for_clavier(current);
	SYSEND;
	get_user_cr3();
	return 2; // on rexecute le getchar quand le buffer n'est plus vide
    }

    SYSEND;
    get_user_cr3();
    
    return a;
    

}

int do_geterreur(char * dest)
{
    int pid;
    
    get_system_cr3();
    pid = current->pid;
    get_user_cr3();
    
    get_erreur(dest,pid);
    return 0;
}

int do_console_create()
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=add_console();
    set_owner(i,current->uid);
    get_user_cr3();
    return i;
}

int do_console_destroy(int console)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    if((current->uid != 0)&&(current->uid != get_owner(console))) return -1; 
    i=del_console(console);
    get_user_cr3();
    return i;
}

int do_exec(char * file,int console,int block)
{
    int i;
    
    strncpy(buffer_name,file,250);
    get_system_cr3();
    SYSENTRY;
    
//    printk("exec ...");
//    i = exec_fat_12(current, file , console , block , NULL);
    i = vfs_exec(current, buffer_name , console , block);
    
    /*
    
    if(disque_a.used)
    {
	current->ttl=0;
        current->state=SYSTEM;
	reschedule=1;
	return 6;
    }
    
    disque_a.used=1;
    disque_a.fd=console;
    disque_a.p=current;
    disque_a.ordre=5;
    disque_a.buf=file;
    
    disque_a.nb=block;
    current->ttl=0;
    process_en_attente=1;
    current->state=STOPPED;
   
    gest = get_process(pid_gestion_disque);	//
    
    wake_up(gest);                        // Reveil du process de d7  

    */
    
    if(block && i>0)
    {
/*	current->state=STOPPED;
	process_en_attente=1;
	current->ttl=0;
	get_user_cr3();
	return 31;*/
	go_to_sleep(0);
    }
    //printk("...fini\n");
    get_user_cr3();
    return i;   
    

}

void do_exit(int ret)
{
    get_system_cr3();
    SYSENTRY;
    
    if(current->wait_for_wait == 0)
    {

	free_process(current);
	current = NULL;
	
//	current->state=MORT;
//	current->ttl=0;
	reschedule=1;
	SYSEND;
	return;
    }
    
    current->ret_val = ret;
    
    mutex_lock(current->parent->mutex_wait);
    current->parent->fils_waiting=current;
    
    current->parent->nb_fils--;
    if (current->parent->wait_fils==1) mutex_unlock(current->parent->mutex_wait2);
    
    mutex_lock(current->parent->mutex_wait3);
    
//    current->state=MORT;
//    current->ttl=0;
	free_process(current);
	current = NULL;
    reschedule=1;
    SYSEND;
    return;
}

int do_kill(int pid)
{
    struct process * p;
    get_system_cr3();
    SYSENTRY;
    p=get_process(pid);
    if(p==NULL) return -2;
    if((current->uid !=0) && (current->uid!=p->uid)) return -1;
    free_process(p);
    get_user_cr3();
    return 0;
}

int do_getpid(void)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=current->pid;
    get_user_cr3();
    return i;
}

int do_getuid(void)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=current->uid;
    get_user_cr3();
    return i;
}

int do_setuid(int uid)
{
    get_system_cr3();
    SYSENTRY;
    if(current->uid != 0)
    {
	get_user_cr3();
	return -1;
    }
    current->uid = uid;
    get_user_cr3();
    
    return 0;
}

int do_addpriority(int incr)
{
    get_system_cr3();
    SYSENTRY;
    if (current->uid !=0 && incr <0)
    {
	get_user_cr3();
	return -1;
    }
    get_user_cr3();
    return 0;
}

int do_mount(int mount)
{
    return 0;
}

int do_socket(int type, unsigned short port)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    i=get_first_libre(current->fichier);
    if (i==-1)
    {
	get_user_cr3();
	return -1;
    }
    
    i=socket_create(type, port);
    get_user_cr3();
    return i;
}

int do_open(char * file, int type)
{
    int i;
    
    strncpy(buffer_name,file,250);
    get_system_cr3();
    SYSENTRY;
   
    i=get_first_libre(current->fichier);

    if (i==-1) 
    {
	get_user_cr3();
	return -1;
    }

//    printk("do_open .. %s\n", buffer_name);
//    i=open_fat_12(current,file,type,NULL);
    i=vfs_open(current,buffer_name,type);
    
//  printk("fin ... %d\n",i);
    SYSEND;
    get_user_cr3();
    return i;
    
/*    je laisse la suite, au cas ou la non utilisation du demon de d7 pose probleme
    if(disque_a.used)
    {
	current->ttl=0;
        current->state=SYSTEM;
	reschedule=1;
	return 13;
    }
    
    gest = get_process(pid_gestion_disque);	//
//    printk("entree dans %s %d ","open",i);
    wake_up(gest);                        // Reveil du process de d7  
    
	
    disque_a.used=1;
    disque_a.fd=i;
    disque_a.p=current;
    disque_a.ordre=1;
    disque_a.buf=file;
    disque_a.param=type;

    current->ttl=0;
    process_en_attente=1;
    current->state=STOPPED;
    get_user_cr3();
    return 26; */
}

int do_read(int fd, char * dest,int nb)
{
    int i;
    
    
    if(fd<0 || fd > (NB_FICHIER-1)) 
    {
	return -2;
    }
    
    get_system_cr3();	
    SYSENTRY;
//    printk("entree dans read %d,%x,%d \n",fd,dest,nb);
    if(current->fichier[fd] == NULL) 
    {	
	get_user_cr3();
	return -2;
    }
    if(current->fichier[fd]->read == NULL) 
    {
	get_user_cr3();
	return -3;
    }
    i=current->fichier[fd]->read(dest,nb,current->fichier[fd]);
    if(i==-4 && current->fichier[fd]->block==0)
    {
	get_user_cr3();
	return i;
    }
    if(i==-4 && current->fichier[fd]->block==1)
    {
//	printk("disk occupe ...\n");
	current->ttl=0;
	process_en_attente=1;
	current->state=RUNNING;
	get_user_cr3();
	return 14;
    }
    if(i==-2)
    {
	current->ttl=0;
	process_en_attente=1;
	current->state=STOPPED;
	get_user_cr3();
	return 26;
    }
	
//    printk("Fin open: %d\n", i);

    get_user_cr3();
    return i;
}

int do_write(int fd, char * src,int nb)
{
    int i;
    if(fd<0 || fd > (NB_FICHIER-1)) 
    {
	return -2;
    }
    
    get_system_cr3();
    SYSENTRY;
    
    if(current->fichier[fd] == NULL) 
    {
	get_user_cr3();
	return -2;
    }
    if(current->fichier[fd]->write == NULL) 
    {
	get_user_cr3();
	return -3;
    }
    
    i=current->fichier[fd]->write(src,nb,current->fichier[fd]);
    
    if(i==-4 && current->fichier[fd]->block==0)
    {
        get_user_cr3();
        return i;
    }
    if(i==-4 && current->fichier[fd]->block==1)
    {
        current->ttl=0;
        process_en_attente=1;
        current->state=RUNNING;
        get_user_cr3();
        return 15;
    }
    if(i==-2)
    {
        current->ttl=0;
        process_en_attente=1;
        current->state=STOPPED;
        get_user_cr3();
        return 26;
    }
 
    
    
    
    
    get_user_cr3();
    
    
    
    return i;
}

int do_seek(int fd,int deplac, int mode)
{
    int i;
    get_system_cr3();
    if(fd<0 || fd > (NB_FICHIER-1)) return -2;
    if(current->fichier[fd] == NULL) return -2;
    if(mode == 1) 
    {
	current->fichier[fd]->pos = deplac;
    } else if(mode == 2)
    {
        current->fichier[fd]->pos+=deplac;
    } else if(mode == 3)
    {
/*    	printk("Fonctionnalite non disponible\n");
  	printk("Fonctionnalite reellement mais alors totalement non disponible\n");
  	printk("Fonctionnalite reellement mais alors totalement non disponible\n");
//  	printk("Fonctionnalite reellement mais alors totalement non disponible\n");
*/	
    }
    get_user_cr3();
    return i;
}
/*
int do_seek(int fd,int deplac)
{
    int i;
    get_system_cr3();
    if(fd<0 || fd > (NB_FICHIER-1)) return -2;
    if(current->fichier[fd] == NULL) return -2;
    current->fichier[fd]->pos+=deplac;    
    get_user_cr3();
    return i;
}
*/

int do_close(int fd)
{
    int i;
    get_system_cr3();
    SYSENTRY;
    if(fd<0 || fd > (NB_FICHIER-1)) 
    {
	get_user_cr3();
	return -2;
    }
    if(current->fichier[fd] == NULL) 
    {
	get_user_cr3();
	return -2;
    }
    if(current->fichier[fd]->close == NULL) 
    {
	get_user_cr3();
	return -3;
    }
    i=current->fichier[fd]->close(current->fichier[fd]);
    current->fichier[fd]=NULL;
    get_user_cr3();
    return i;
}

int do_pipe(int uid)
{
    return -1;
}

void * do_page_alloc(void * dest)
{
  void * addr;
  get_system_cr3();
    SYSENTRY;
  #ifndef NEWMM
  addr = (void*) kpage_alloc(dest, mm_get_cr3(current->space));
  #else
  if (page_alloc ((pg_entry_t **) mm_get_cr3 (current->space), dest))
	addr = (void *) 2;	/* Compat with kpage_alloc() */
  else {
	addr = dest;
	page_add_flags ((pg_entry_t **) mm_get_cr3 (current->space), dest, PG_TABLE_US);
  }
  #endif
  get_user_cr3();
  return addr;
}

void do_page_free(void * dest)
{
  get_system_cr3();
    SYSENTRY;
  #ifndef NEWMM
  kpage_free(dest, mm_get_cr3(current->space));
  #else
  page_free ((pg_entry_t **) mm_get_cr3(current->space), dest);
  #endif
  get_user_cr3();
}

void * do_page_partage(int clef,void * dest)
{
  get_system_cr3();
  printk("Non implémenté pour le moment... Désolé");
  get_user_cr3();
  return NULL;
}

int do_gettime(void)
{
    int i;
    get_system_cr3();
    i=(int)(current->time / HZ);
    get_user_cr3();
    return i;
}

int do_uptime(void)
{
    return(jiffies / HZ);
}

int do_P(struct semaphore * s)
{
    if((s->mutex)>0)
    {
	(s->mutex)--;
	return 0;
    }
    else
    {
	process_en_attente = 1;
	get_system_cr3();
	current->state = STOPPED;
	current->ttl = 0;
	current->semaphore = s->sid;
	return 23; 	
    }
}

int do_V(struct semaphore * s)
{
    s->mutex++;
    if(s->mutex==1)
    {
	struct process * buf = current;
	buf=buf->suiv;
	while(buf!=current)
	{
	    if (buf->state==STOPPED && buf->semaphore==s->sid )
	    {
		buf->state=SYSTEM;
		buf->semaphore=0;
	    }
	    buf=buf->suiv;
	}
    }
    return 0;
}

int do_fcntl(int fd,int cmd)
{
    get_system_cr3();
    if(fd<0 || fd > (NB_FICHIER-1)) 
    {
	get_user_cr3();
	return -2;
    }
    if(current->fichier[fd] == NULL) 
    {
	get_user_cr3();
	return -2;
    }
    
    if(cmd & BLOCK_FLAG)
    {
	current->fichier[fd]->block = 1;
    }
    else
    {
	current->fichier[fd]->block = 0;
    }
    get_user_cr3();
    return 0;
}


int do_file()
{
/*    int i;
    get_system_cr3();
//    printk("fin d'appel systeme disque\n");
    disque_a.used=0;
    i=disque_a.retour;
    get_user_cr3();
    return i;
*/ return 0;
}

int do_get_free_sem()
{
    static int sem=0;
    sem++;
    return sem;
}
    
int do_get_used_mem()
{
  int Used;
  get_system_cr3();
  #ifndef NEWMM
  Used = GetUsedMemory();
  #else
  Used = (int) minfo.used_pages;
  #endif
  get_user_cr3();
  return Used;
}

int do_get_processes(struct procinfo * pi)
{
  if(pi == NULL)
    {
      // Choppons le nombre de process
      int NbProc;
      struct process * p;
      get_system_cr3();
      p = current;
      NbProc = 1;
      while((p = p->suiv) != current)
	{
	  NbProc++;
	}
      get_user_cr3();
      return NbProc;
    }
  else
    {
      // Achtung!
      int NbProc;
      struct process * p;
      struct procinfo pf;
      get_system_cr3();
      p = current;
      NbProc = 0;
      do
	{
	  NbProc++;
	  pf.pid = p->pid;
	  pf.uid = p->uid;
	  pf.priority = p->priority;
	  pf.time = p->time / HZ;
	  pf.console = p->console;
	  pf.state = p->state;
	  get_user_cr3();
	  memcpy(&pi[NbProc - 1], &pf, sizeof(struct procinfo));
	  get_system_cr3();
	}
      while((p = p->suiv) != current);

      get_user_cr3();
      return NbProc;
    }
}

int do_wait_child()
{
/*    int i;
    get_system_cr3();
    disque_a.used=0;
    i=disque_a.retour;
    current->state=STOPPED;
    current->ttl=0;
    process_en_attente=1;
    get_user_cr3();
    return 26;*/
    return 0;
}
  
int do_setxy(int x, int y)
{
  // On vérifie que x et y soient dans la bonne zone
  if(x < 0 || x >= 80 || y < 0 || y >= 25)
    return -1;
  get_system_cr3();

  set_console_xy(current->console, x, y);
  
  get_user_cr3();

  return 0;
}

int do_getconsole()
{
  int c;
  get_system_cr3();
  c = current->console;
  get_user_cr3();
  return c;
}

int do_wait(int bloc)
{
    int i;
    get_system_cr3();
    if(bloc == 0 && current->fils_waiting==NULL)
    {
	get_user_cr3();
	return 0x80000000;
    }
    if(current->fils_waiting!=NULL)
    {
	i=current->fils_waiting->ret_val;
	mutex_unlock(current->mutex_wait3);
	mutex_unlock(current->mutex_wait);
	get_user_cr3();
	return i;
    }
    if(bloc == 1 && current->fils_waiting==NULL)
    {
	current->wait_fils=1;
	mutex_lock(current->mutex_wait2);
	i=current->fils_waiting->ret_val;
	current->wait_fils=0;
	mutex_unlock(current->mutex_wait);
	mutex_unlock(current->mutex_wait3);
	get_user_cr3();
	return i;
    }
    get_user_cr3();
    return -1;
}

int do_addip(char * namedev, char * nameip, int id, unsigned int ip)
{
    char buf[50];
    char buf2[50];
    int i;
    strncpy(buf, namedev,49);
    strncpy(buf2, nameip,49);
    get_system_cr3();
//    printk("addip : dev: %s, id=%d, name:%s, ip=%x\n",buf, id, buf2, ip);
    i=do_add_ip(buf, buf2, id, ip);
    get_user_cr3();
    return i;
}

int do_rawip(int ip, char * data, int length)
{
  get_system_cr3();
  if(current->uid == 0)
    {
      // Ajout du paquet à la liste
      printk("Ecriture du paquet\n");
      get_user_cr3();
      return 1;
      }
  get_user_cr3();
  return 0;
}

int do_ioctl(int fd,int call,void * param)
{
    int i;


    if(fd<0 || fd > (NB_FICHIER-1)) 
    {
	return -2;
    }
    
    get_system_cr3();	
    SYSENTRY;
//    printk("ioctl : %d %d \n",fd,call);
    if(current->fichier[fd] == NULL) 
    {	
	get_user_cr3();
	return -2;
    }
    if(current->fichier[fd]->ioctl == NULL) 
    {
	get_user_cr3();
	return -3;
    }

    i=current->fichier[fd]->ioctl(call,param,current->fichier[fd]);

    get_user_cr3();
    return i;
}

int do_keymap(char * min, char * maj, char * altg) {
    int i;

    i = load_keymap(min, maj, altg);
    return i;
}

