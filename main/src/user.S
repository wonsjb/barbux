.text
.globl stext
stext:
    jmp fin

    movl $0x41,%ebx
    movl $0x03,%eax
    int $0x69

sui:
    movl $1 , %ebx
    movl $0x02,%eax
    int $0x69

    
    movl %eax,%ebx
    movl $0x03,%eax
    int $0x69;
    jmp sui

fin:
    jmp fin
