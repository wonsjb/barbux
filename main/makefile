SRCREP = ./src/
OBJREP = ./obj/
TMPREP = ./tmp/
KERREP = ./kernel/
INCREP = ./include/

AS86FLAGS = 
OPTAFLAGS = 
OPTCFLAGS = -nostdinc -fno-builtin -Wall #-Werror #-fno-zero-initialized-in-bss
LINKFLAGS = -m elf_i386 -Ttext 0x10200 -N -e stext



all: libb Shell Applications bochs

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

Shell:
	make -C shell

Applications:
	make -C app

tarball: clean
	tar -cjf ../barbux.tar.bz2 ./

clean:
	rm -f $(KERREP)*
	rm -f $(OBJREP)*
	rm -f $(TMPREP)d7
	rm -f $(SRCREP)*.o
	make -C src/bz2 clean
	make -C LibB clean
	make -C shell clean
	make -C app clean
	rm -f $(TMPREP)bootblock $(TMPREP)setupblock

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

#	gcc -c src/user.S -o src/user.o
#	ld -m elf_i386 -Ttext 0x1000000 -N -e stext src/user.o -o src/user
#	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr src/user src/userbin
#	dd if=shell/shellbin of=/dev/fd0 seek=1000 conv=sync

bochs: $(KERREP)kernelimage
	gcc -c src/user.S -o src/user.o
	ld -m elf_i386 -Ttext 0x1000000 -N -e stext src/user.o -o src/user
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr src/user src/userbin
	rm -f tmp/d7
	cp utils/d7 tmp/d7
	utils/d7mont $(KERREP)kernelimage kernel 
	utils/d7mont shell/shellbin shell
	utils/d7mont shell/loginbin login
	utils/d7mont src/userbin user
	utils/d7mont shell/passwd passwd
	utils/d7mont data
	utils/d7mont data2
	utils/d7mont data3
	utils/d7mont data/test
	utils/d7mont etc
	utils/d7mont fille.txt data/fille
	utils/d7mont app/mainbin color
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
	utils/bootcpy tmp/bootblock tmp/d7
	cp tmp/d7 ~/.bochs/kernelimage.fd0
	bochs -q 

$(TMPREP)bootblock: $(OBJREP)boot
	dd if=$(OBJREP)boot of=$(TMPREP)bootblock bs=512 conv=sync

#$(TMPREP)bootblockold: $(OBJREP)bootold
#	dd if=$(OBJREP)bootold of=$(TMPREP)bootblockold bs=512 conv=sync

$(TMPREP)setupblock: $(OBJREP)setup
	dd if=$(OBJREP)setup of=$(TMPREP)setupblock bs=512 conv=sync

$(KERREP)kernelimage: $(TMPREP)bootblock $(TMPREP)setupblock $(OBJREP)system
	cat $(TMPREP)bootblock > $(KERREP)kernelimage
	cat $(TMPREP)setupblock >> $(KERREP)kernelimage
	cat $(OBJREP)system >> $(KERREP)kernelimage

$(OBJREP)boot: $(SRCREP)boot.s
	as86 $(AS86FLAGS) -b $(OBJREP)boot $(SRCREP)boot.s

$(OBJREP)bootold: $(SRCREP)bootold.s
	as86 $(AS86FLAGS) -b $(OBJREP)bootold $(SRCREP)bootold.s

$(OBJREP)setup: $(SRCREP)setup.s
	as86 $(AS86FLAGS) -b $(OBJREP)setup $(SRCREP)setup.s

$(OBJREP)head.o: $(SRCREP)head.S
	gcc -I$(INCREP) $(OPTAFLAGS) -c $(SRCREP)head.S -o $(OBJREP)head.o

$(OBJREP)entry.o: $(SRCREP)entry.S
	gcc -I$(INCREP) $(OPTAFLAGS) -c $(SRCREP)entry.S -o $(OBJREP)entry.o

$(OBJREP)kalloc.o: $(SRCREP)kalloc.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)kalloc.c -o $(OBJREP)kalloc.o


$(OBJREP)memprocess.o: $(SRCREP)memprocess.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)memprocess.c -o $(OBJREP)memprocess.o


$(OBJREP)syscall.o: $(SRCREP)syscall.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)syscall.c -o $(OBJREP)syscall.o

$(OBJREP)process.o: $(SRCREP)process.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)process.c -o $(OBJREP)process.o

$(OBJREP)main.o: $(SRCREP)main.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)main.c -o $(OBJREP)main.o

$(OBJREP)floppy.o: $(SRCREP)floppy.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)floppy.c -o $(OBJREP)floppy.o

$(OBJREP)hd.o: $(SRCREP)hd.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)hd.c -o $(OBJREP)hd.o

$(OBJREP)interrupt.o: $(SRCREP)interrupt.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)interrupt.c -o $(OBJREP)interrupt.o

$(OBJREP)erreur.o: $(SRCREP)erreur.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)erreur.c -o $(OBJREP)erreur.o

$(OBJREP)mem.o: $(SRCREP)mem.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)mem.c -o $(OBJREP)mem.o

$(OBJREP)io.o: $(SRCREP)io.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)io.c -o $(OBJREP)io.o

$(OBJREP)video.o: $(SRCREP)video.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)video.c -o $(OBJREP)video.o

$(OBJREP)clavier.o: $(SRCREP)clavier.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)clavier.c -o $(OBJREP)clavier.o

$(OBJREP)pagination.o: $(SRCREP)pagination.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)pagination.c -o $(OBJREP)pagination.o

$(OBJREP)console.o: $(SRCREP)console.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)console.c -o $(OBJREP)console.o

$(OBJREP)vsprintf.o: $(SRCREP)vsprintf.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)vsprintf.c -o $(OBJREP)vsprintf.o

$(OBJREP)fichier.o: $(SRCREP)fichier.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)fichier.c -o $(OBJREP)fichier.o

$(OBJREP)fat12.o: $(SRCREP)fat12.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)fat12.c -o $(OBJREP)fat12.o

$(OBJREP)ne2k.o: $(SRCREP)ne2k.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)ne2k.c -o $(OBJREP)ne2k.o

$(OBJREP)net.o: $(SRCREP)net.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)net.c -o $(OBJREP)net.o

$(OBJREP)ip.o: $(SRCREP)ip.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)ip.c -o $(OBJREP)ip.o

$(OBJREP)arp.o: $(SRCREP)arp.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)arp.c -o $(OBJREP)arp.o

$(OBJREP)tcp.o: $(SRCREP)tcp.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)tcp.c -o $(OBJREP)tcp.o

$(OBJREP)udp.o: $(SRCREP)udp.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)udp.c -o $(OBJREP)udp.o

$(OBJREP)icmp.o: $(SRCREP)icmp.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)icmp.c -o $(OBJREP)icmp.o

$(OBJREP)file.o: $(SRCREP)file.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)file.c -o $(OBJREP)file.o

$(OBJREP)buffer.o: $(SRCREP)buffer.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)buffer.c -o $(OBJREP)buffer.o

$(OBJREP)mutex.o: $(SRCREP)mutex.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)mutex.c -o $(OBJREP)mutex.o

$(OBJREP)vfs.o: $(SRCREP)vfs.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)vfs.c -o $(OBJREP)vfs.o

$(OBJREP)devfs.o: $(SRCREP)devfs.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)devfs.c -o $(OBJREP)devfs.o

$(OBJREP)socket.o: $(SRCREP)socket.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)socket.c -o $(OBJREP)socket.o

$(OBJREP)memzone.o: $(SRCREP)memzone.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)memzone.c -o $(OBJREP)memzone.o

$(OBJREP)lo.o: $(SRCREP)lo.c
	gcc -I$(INCREP) $(OPTCFLAGS) -c $(SRCREP)lo.c -o $(OBJREP)lo.o

$(OBJREP)libbz2.a:
	make -C src/bz2

$(OBJREP)system: $(OBJREP)head.o $(OBJREP)entry.o $(OBJREP)console.o $(OBJREP)main.o $(OBJREP)floppy.o $(OBJREP)video.o $(OBJREP)io.o $(OBJREP)pagination.o $(OBJREP)clavier.o $(OBJREP)vsprintf.o $(OBJREP)mem.o $(OBJREP)interrupt.o $(OBJREP)process.o $(OBJREP)kalloc.o $(OBJREP)syscall.o $(OBJREP)memprocess.o $(OBJREP)erreur.o $(OBJREP)fichier.o $(OBJREP)fat12.o $(OBJREP)libbz2.a $(OBJREP)ne2k.o $(OBJREP)net.o $(OBJREP)arp.o $(OBJREP)ip.o $(OBJREP)tcp.o $(OBJREP)udp.o $(OBJREP)icmp.o $(OBJREP)file.o $(OBJREP)hd.o $(OBJREP)mutex.o $(OBJREP)vfs.o $(OBJREP)socket.o $(OBJREP)devfs.o $(OBJREP)memzone.o $(OBJREP)lo.o 
	ld $(LINKFLAGS) $(OBJREP)head.o $(OBJREP)entry.o $(OBJREP)main.o $(OBJREP)floppy.o $(OBJREP)io.o $(OBJREP)video.o $(OBJREP)pagination.o $(OBJREP)console.o $(OBJREP)clavier.o $(OBJREP)mem.o $(OBJREP)vsprintf.o $(OBJREP)process.o $(OBJREP)kalloc.o $(OBJREP)memprocess.o $(OBJREP)syscall.o $(OBJREP)interrupt.o $(OBJREP)erreur.o $(OBJREP)fichier.o $(OBJREP)fat12.o $(OBJREP)libbz2.a $(OBJREP)net.o $(OBJREP)ip.o $(OBJREP)arp.o $(OBJREP)ne2k.o $(OBJREP)tcp.o $(OBJREP)udp.o $(OBJREP)icmp.o $(OBJREP)file.o $(OBJREP)hd.o  $(OBJREP)mutex.o $(OBJREP)socket.o $(OBJREP)vfs.o $(OBJREP)devfs.o $(OBJREP)lo.o $(OBJREP)memzone.o -o $(OBJREP)systemelf -M > mappage_kernel
	objcopy -O binary -R .note -R .comment -R .stab -R .stabstr $(OBJREP)systemelf $(OBJREP)system
