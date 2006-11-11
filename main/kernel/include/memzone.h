/* $Id: memzone.h,v 1.3 2006/11/11 16:50:43 rmp91 Exp $ */

#ifndef _MEMZONE_H_
#define _MEMZONE_H_

/////////////////
// Memzone.h
/////////////////

// CAREFULL!!
// Access to zones which do not belong to the process 0:
// You have to call kpage_partage to have an access to the user memory
// from the kernel address space

// Notice: all the sizes are the number of 4k allocated pages

struct Space;

// Create a space. If max_sections = -1, the space is dynamic
struct Space * mm_create_space(int max_section);

// Destroy a space
int mm_delete_space(struct Space * space);

// Add a section to the space
int mm_add_section(struct Space * uspace, void * base, int size, void * shared);

// Resize the section
int mm_resize_section(struct Space * uspace, void * base, int increment);

// Remove the section
int mm_remove_section(struct Space * uspace, void * base);

// Get the number of sections
int mm_get_number_of_section(struct Space * uspace);

// Get the nth base pointer
void * mm_get_base(struct Space * uspace,int n);

// Get the size of the structure
int mm_get_size(struct Space * uspace,void * base);

// Create a space for numprocess which is the exact copy of uspace
struct Space * mm_copy(struct Space * uspace, int numprocess);

// Get the process number for a process
int mm_get_numprocess(struct Space * uspace);

// Get the cr3 of the userspace
unsigned long mm_get_cr3(struct Space * uspace);

// Get the physical location of the cr3
unsigned long mm_get_phys_cr3(struct Space * uspace);

// Get the physical location of the meminfo page
unsigned long mm_get_phys_meminfo(struct Space * uspace);

// Create initial process's space
struct Space *init_proc0_space(void);

#endif
