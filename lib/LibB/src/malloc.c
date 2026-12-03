#include "mem.h"
#include "stdio.h"
#include "string.h"

// Implantation du heap
#define START_ADDR 0x20000000
#define LIMIT 10000000
#define FREE 0x1
#define NULL 0x0

typedef struct memheader
{
    struct memheader * previous;
    struct memheader * next;
    int state;
} memheader;

static unsigned int heap_top_page = START_ADDR;

void * malloc(size_t size)
{
    unsigned int result;
    int p;
    memheader * current;
    memheader * next;

    if (size == 0)
        size = 4;
    size = (size + 3) & ~3U;

    result = (unsigned int) page_alloc((void *)START_ADDR);

    if (result >= 0x1000)
    {
        // Le Heap était vide. Donc on écrit la structure de démarrage
        memheader * Header = (memheader *)START_ADDR;
        Header->previous = 0x0;
        Header->next = 0x0;
        Header->state = FREE;
        if (START_ADDR + 0x1000U > heap_top_page)
            heap_top_page = START_ADDR + 0x1000U;
    }
    else if (result != 2)
    {
        printf("malloc() failure: page_alloc() returned %d\n", (int)result);
        return NULL;
    }

    current = (memheader *)START_ADDR;

    for (p = 0; p < LIMIT && current != NULL; p++)
    {
        if (current->next == NULL)
        {
            unsigned int pg;
            unsigned int end_need = (unsigned int)current + 2 * sizeof(memheader) + size;
            for (pg = (unsigned int)current & 0xfffff000U; pg < end_need; pg += 0x1000U)
            {
                unsigned int Res = (unsigned int)page_alloc((void *)pg);
                if (Res < 0x1000 && Res != 2)
                {
                    printf("malloc() failure: page_alloc() returned %d\n", (int)Res);
                    return NULL;
                }
                if (pg + 0x1000U > heap_top_page)
                    heap_top_page = pg + 0x1000U;
            }
            next = (memheader *)(((char *)current) + sizeof(memheader) + size);
            current->next = next;
            next->previous = current;
            next->next = 0x0;
            next->state = FREE;
            current->state = 0x0;
            return (void *)(((char *)current) + sizeof(memheader));
        }

        if (current->state & FREE)
        {
            size_t libre = (unsigned int)current->next - (unsigned int)current - sizeof(memheader);
            if (libre >= size)
            {
                unsigned int pg;
                unsigned int end_need = (unsigned int)current + 2 * sizeof(memheader) + size;
                if (end_need > (unsigned int)current->next)
                    end_need = (unsigned int)current->next;
                for (pg = (unsigned int)current & 0xfffff000U; pg < end_need; pg += 0x1000U)
                {
                    unsigned int Res = (unsigned int)page_alloc((void *)pg);
                    if (Res < 0x1000 && Res != 2)
                    {
                        printf("malloc() failure: page_alloc() returned %d\n", (int)Res);
                        return NULL;
                    }
                    if (pg + 0x1000U > heap_top_page)
                        heap_top_page = pg + 0x1000U;
                }
                if (libre - size >= sizeof(memheader))
                {
                    memheader * inter = (memheader *)(((char *)current) + sizeof(memheader) + size);
                    inter->previous = current;
                    inter->next = current->next;
                    current->next->previous = inter;
                    current->next = inter;
                    current->state = 0;
                    inter->state = FREE;
                    return (void *)(((char *)current) + sizeof(memheader));
                }
                else
                {
                    current->state = 0x0;
                    return (void *)(((char *)current) + sizeof(memheader));
                }
            }
        }
        current = current->next;
    }
    return (void *)0x0;
}

static size_t taille_buffer(void * p)
{
    memheader * addr;
    if (p == NULL) return 0;
    addr = (memheader *)((char *)p - sizeof(memheader));
    if (addr->next == NULL) return 0;
    return (size_t)((char *)addr->next - (char *)p);
}

void free(void * p)
{
    memheader * addr;
    if (p == NULL) return;

    addr = (memheader *)((char *)p - sizeof(memheader));
    if (addr->state == 0x0)
    {
        unsigned int min_byte;
        unsigned int min_page;
        unsigned int max_page;
        unsigned int c;
        memheader * prec;
        memheader * suiv;

        addr->state = FREE;
        prec = addr->previous;
        suiv = addr->next;

        if ((prec != 0x0) && (prec->state & FREE))
        {
            prec->next = suiv;
            if (suiv != 0x0)
                suiv->previous = prec;
            addr = prec;
        }

        suiv = addr->next;
        if (suiv != 0x0 && (suiv->state & FREE))
        {
            addr->next = suiv->next;
            if (addr->next != 0x0)
                addr->next->previous = addr;
        }

        min_byte = (unsigned int)((char *)addr + sizeof(memheader));
        min_page = (min_byte + 0xfffU) & 0xfffff000U;

        if (addr->next == 0x0)
        {
            max_page = heap_top_page;
        }
        else
        {
            max_page = (unsigned int)addr->next & 0xfffff000U;
        }

        for (c = min_page; c < max_page; c += 0x1000U)
        {
            page_free((void *)c);
        }

        if (addr->next == 0x0 && min_page < heap_top_page)
        {
            heap_top_page = min_page;
        }
    }
}

#define MIN(a,b) (((a)<(b))?(a):(b))

void * realloc(void * ptr, size_t taille)
{
    void * p;
    size_t min;
    if (ptr == NULL) return malloc(taille);
    if (taille == 0)
    {
        free(ptr);
        return NULL;
    }
    min = MIN(taille, taille_buffer(ptr));
    p = malloc(taille);
    if (p == NULL)
        return NULL;
    memcopy(p, ptr, (int)min);
    free(ptr);
    return p;
}
