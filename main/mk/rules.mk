# $Id: rules.mk,v 1.1 2004/07/10 23:22:44 rmp91 Exp $
# make global rules  
# (c) 2003-2004  rmp

%.S.o: %.S
	${CC} ${AS_FLAGS} ${CPP_FLAGS} -c -o $@ $<

%.o: %.c
	${CC} ${CFLAGS} ${CPP_FLAGS} -c -o $@ $<

%.o: %.s
	${AS86} ${AS86_FLAGS} -b $@ $<

