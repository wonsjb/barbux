all : bootcpy d7mont menuconf


bootcpy: src/boot.c
	gcc -o bootcpy src/boot.c

d7mont: src/mount.c
	gcc -o d7mont src/mount.c
	@echo "En temps que root, lancez le script scriptsuid" 

menuconf: src/menuconf.c
	gcc -o menuconf src/menuconf.c
