# $Id: rules.mk,v 1.2 2008/03/23 05:26:54 barbux Exp $
# make global rules  
# (c) 2003-2004  rmp

${OBJ_DIR}/%.S.o: %.S
	@echo "Compiling $< -> $@"
	@mkdir -p $(dir $@)
	@${CC} ${AS_FLAGS} ${CPP_FLAGS} -c -o $@ $<

${OBJ_DIR}/%.c.o: %.c
	@echo "Compiling $< -> $@"
	@mkdir -p $(dir $@)
	@${CC} ${CFLAGS} ${CPP_FLAGS} -c -o $@ $<

${OBJ_DIR}/%.o: %.s
	@mkdir -p $(dir $@)
	${AS86} ${AS86_FLAGS} -b $@ $<

