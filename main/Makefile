SRCREP = ./src/
OBJREP = ./obj/
TMPREP = ./tmp/
KERREP = ./kernel/
INCREP = ./include/

AS86FLAGS = 
OPTAFLAGS = -DNEWMM -D__ASSEMBLY__
OPTCFLAGS = -DNEWMM -nostdinc -fno-builtin -Wall -Werror #-fno-zero-initialized-in-bss
LINKFLAGS = -m elf_i386 -Ttext 0x10400 -N -e stext

SOURCEC = console.c file.c io.c memprocess.c process.c arp.c devfs.c floppy.c ip.c memzone.c
SOURCEC += udp.c hd.c kalloc.c mutex.c socket.c vfs.c erreur.c lo.c ne2k.c syscall.c video.c
SOURCEC += fat12.c icmp.c main.c net.c tcp.c vsprintf.c clavier.c fichier.c interrupt.c mem.c
SOURCEC += pagination.c rbmap.c ext2.c cpuid.c
SOURCEA = head.S entry.S memset.S debug.S cpuid.S

OBJET = $(SOURCEA:.S=.S.o) $(SOURCEC:.c=.o)
SOURCE = $(SOURCEC) $(SOURCEA)
SOURCES = $(patsubst %,$(SRCREP)%,$(SOURCE))
OBJETS = $(patsubst %,$(OBJREP)%,$(OBJET))



all: libb bcurses Shell Applications bochs

mrproper:
	@co -f -q *,v
	@cd LibB && co -f -q *,v
	@cd LibB/include && co -f -q *,v
	@cd LibB/src && co -f -q *,v
	@cd app && co -f -q *,v
	@cd app/colors && co -f -q *,v
	@cd app/compteur && co -f -q *,v
	@cd app/obs && co -f -q *,v
	@cd app/pagetest && co -f -q *,v
	@cd app/skel && co -f -q *,v
	@cd app/testjb && co -f -q *,v
	@cd app/init && co -f -q *,v
	@cd doc && co -f -q *,v
	@cd doc/lan && co -f -q *,v
	@cd doc/lan2 && co -f -q *,v
	@cd doc/lan2/lanfin && co -f -q *,v
	@cd include && co -f -q *,v
	@cd shell && co -f -q *,v
	@cd src && co -f -q *,v
	@cd src/bz2 && co -f -q *,v
	@cd tmp && co -f -q *,v
	@cd tmp/d7r && co -f -q *,v
	@cd utils && co -f -q *,v
	@cd utils/src && co -f -q *,v
	@mkdir -p obj LibB/obj $(KERREP)
	@make clean

libb: 
	make -C LibB

.PHONY: bcurses
bcurses:
	make -C bcurses

Shell:
	make -C shell

Applications:
	make -C app

tarball: clean
	tar -cjf ../barbux.tar.bz2 ./

clean:
	rm -f $(KERREP)kernelimage
	rm -f $(OBJREP)*.o $(OBJREP)*.a $(OBJREP)boot $(OBJREP)setup $(OBJREP)system $(OBJREP)systemelf
	rm -f $(TMPREP)d7
	rm -f $(SRCREP)*.o
	make -C src/bz2 clean
	make -C LibB clean
	make -C bcurses clean
	make -C shell clean
	make -C app clean
	rm -f $(TMPREP)bootblock $(TMPREP)setupblock
	rm -f mappage_kernel

ftp: tarball
	scp ../barbux.tar.bz2 wons@ulysse.iie.cnam.fr:~/html/barbux/barbux.tar.bz2

floppy: $(KERREP)kernelimage
	mformat a:
	mcopy $(KERREP)kernelimage a:
	mcopy shell/shellbin a:shell
	mcopy shell/loginbin a:login
	mcopy shell/passwd a:
	mcopy fille.txt a:fille
	mcopy app/mainbin a:color
	mcopy app/compteurbin a:compteur
	utils/bootcpy tmp/bootblock /dev/fd0


bochs: $(KERREP)kernelimage
	rm -f tmp/d7
	cp utils/d7 tmp/d7
	utils/d7mont $(KERREP)kernelimage kernel 
	utils/d7mont shell/shellbin shell
	utils/d7mont shell/loginbin login
	utils/d7mont shell/passwd passwd
	utils/d7mont data
	utils/d7mont data2
	utils/d7mont data3
	utils/d7mont data/test
	utils/d7mont etc
	utils/d7mont fille.txt data/fille
	utils/d7mont app/mainbin color
	utils/d7mont app/bed/example data2/example
	utils/d7mont app/bed/fille data2/fille
	utils/d7mont app/bed/bed bed
	utils/d7mont app/flag flag
	utils/d7mont app/testjbin testjb
	utils/d7mont app/pingbin ping
	utils/d7mont app/calcbin calc
	utils/d7mont app/initbin init
	utils/d7mont app/init/init.bs etc/init.bs
	utils/d7mont app/loadkeysbin loadkeys
	utils/d7mont app/loadkeys2bin keys
	utils/d7mont app/keymaps/qwerty qwerty
	utils/d7mont app/keymaps/azerty azerty
	utils/d7mont app/keymaps/latin1.fr latin1.fr
	utils/d7mont app/keymaps/latin1.us latin1.us
	utils/d7mont app/compteurbin compteur
	utils/d7mont app/compteurbin data/test/compteur
	utils/d7mont app/e2infobin e2info
	utils/d7mont app/fdiskbin fdisk
	utils/bootcpy tmp/bootblock tmp/d7
	cp tmp/d7 ~/.bochs/kernelimage.fd0
	bochs -q 

$(TMPREP)bootblock: $(OBJREP)boot
	dd if=$(OBJREP)boot of=$(TMPREP)bootblock bs=512 conv=sync

$(TMPREP)setupblock: $(OBJREP)setup
	dd if=$(OBJREP)setup of=$(TMPREP)setupblock bs=512 conv=sync

$(KERREP)kernelimage: $(TMPREP)bootblock $(TMPREP)setupblock $(OBJREP)system
	cat $(TMPREP)bootblock > $(KERREP)kernelimage
	cat $(TMPREP)setupblock >> $(KERREP)kernelimage
	cat $(OBJREP)system >> $(KERREP)kernelimage

$(OBJREP)boot: $(SRCREP)boot.s
	as86 $(AS86FLAGS) -b $(OBJREP)boot $(SRCREP)boot.s

$(OBJREP)setup: $(SRCREP)setup.s
	as86 $(AS86FLAGS) -b $(OBJREP)setup $(SRCREP)setup.s

$(OBJREP)%.o: $(SRCREP)%.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)$*.c -o $(OBJREP)$*.o

$(OBJREP)%.S.o: $(SRCREP)%.S 
	gcc -I$(INCREP) $(OPTAFLAGS) -c $(SRCREP)$*.S -o $(OBJREP)$*.S.o
	
$(OBJREP)libbz2.a:
	make -C src/bz2

$(OBJREP)system: $(OBJREP)libbz2.a $(OBJETS)
	ld $(LINKFLAGS) $(OBJREP)libbz2.a $(OBJETS) -o $(OBJREP)systemelf -M > mappage_kernel
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr $(OBJREP)systemelf $(OBJREP)system
