////////////////
// MemZone.c
////////////////


#include <memzone.h>
#include <kalloc.h>
#include <mem.h>

struct Space
{
  int max_section;
  int numprocess;
  union
  {
    struct SSection * mem;
    struct DSection * first;
  };
};

struct SSection
{
  void * base;
  int size;
};

struct DSection
{
  void * base;
  int size;
  struct DSection * next;
};

// Create a space. If max_sections = -1, the space is dynamic
struct Space * mm_create_space(int max_section, int numprocess)
{
  struct Space * s = (struct Space *)kalloc(sizeof(struct Space));
  if(s == 0) return 0;

  if(max_section > 0)
    {
      struct SSection * d = (struct SSection *)kalloc(max_section * sizeof(struct SSection));
      if(d == 0)
	{
	  kfree(s);
	  return 0;
	}
      s->mem = d;
    }
  else if(max_section == -1)
    {
      s->first = 0;
    }
  else
    {
      kfree(s);
      return 0;
    }
  s->max_section = max_section;
  s->numprocess = numprocess;
  return s;
}

// Add a section to the space
int mm_add_section(struct Space * uspace, void * base, int size)
{
  
}

// Resize the section
int mm_resize_section(struct Space * uspace, void * base, int increment)
{
}

// Remove the section
int mm_remove_section(struct Space * uspace, void * base)
{
}

// Get the number of sections
int mm_get_number_of_section(struct Space * uspace)
{
}

// Get the nth base pointer
void * mm_get_base(struct Space * uspace,int n)
{
}

// Get the size of the structure
int mm_get_size(struct Space * uspace,void * base)
{
}

// Create a space for numprocess which is the exact copy of uspace
struct Space * mm_copy(struct Space * uspace, int numprocess)
{
}

// Get the process number for a process
int mm_get_numprocess(struct Space * uspace)
{
}

// Get the cr3 of the userspace
unsigned long mm_get_cr3(struct Space * uspace)
{
}
