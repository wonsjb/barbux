# $Id: idt.S,v 1.1 2004/07/15 16:14:58 rmp91 Exp $
#
# Interrupt Descriptor Table (IDT) handling
#

.text
.globl add_idt, add_idt_user

.align 4

add_idt:
    pushl %ebp
    movl %esp,%ebp
    pushl %ebp
    movl 12(%ebp),%edx
    movl 8(%ebp),%ecx

    movl $(0x10 << 16),%eax
    movw %dx,%ax 
//    movw $0x8E00,%dx
    movw $0xEE00,%dx
    
    lea idt,%edi
    shl $3,%ecx
    addl %ecx,%edi
    movl %eax,(%edi)
    movl %edx,4(%edi)
    
pas_add_idt:
    popl %ebx
    movl %ebp,%esp
    popl %ebp

    ret


.align 4

add_idt_user:
    pushl %ebp
    movl %esp,%ebp
    pushl %ebp
    movl 12(%ebp),%edx
    movl 8(%ebp),%ecx
 
    movl $(0x10 << 16),%eax
    movw %dx,%ax 
    movw $0xEE00,%dx
    
    lea idt,%edi
    shl $3,%ecx
    addl %ecx,%edi
    movl %eax,(%edi)
    movl %edx,4(%edi)
    
    popl %ebx
    movl %ebp,%esp
    popl %ebp

    ret



