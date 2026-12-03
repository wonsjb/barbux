/******************************************************/
/* Fichier en tête contenant des fonctions top délire */
/******************************************************/




#define PUSH_0
#define PUSH_1 pushl %ebx;
#define PUSH_2 pushl %ecx; PUSH_1
#define PUSH_3 pushl %edx; PUSH_2
#define PUSH_4 pushl %esi; PUSH_3
#define PUSH_5 pushl %edi; PUSH_4

#define MOVE_0
#define MOVE_1 movl 8(%ebp),%ebx;
#define MOVE_2 MOVE_1 movl 12(%ebp),%ecx;
#define MOVE_3 MOVE_2 movl 16(%ebp),%edx;
#define MOVE_4 MOVE_3 movl 20(%ebp),%esi;
#define MOVE_5 MOVE_4 movl 24(%ebp),%edi;

#define POP_0
#define POP_1 popl %ebx;
#define POP_2 POP_1 popl %ecx;
#define POP_3 POP_2 popl %edx;
#define POP_4 POP_3 popl %esi;
#define POP_5 POP_4 popl %edi;



#define SYSCALL(num, name, arg) \
name: \
pushl %ebp; \
movl %esp,%ebp; \
PUSH_##arg; \
movl $num,%eax; \
MOVE_##arg; \
int $0x69; \
POP_##arg; \
popl %ebp; \
ret; \

