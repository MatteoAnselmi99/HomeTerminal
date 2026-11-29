# giochi - compilazione per la scheda (bitbake passa CC, CFLAGS e
# LDFLAGS nell'ambiente; pkg-config e' quello del sysroot).
#
# Un solo programma con tutti i giochi (giochi.c); <gioco> (invaders, tetris, pacman, pong) sono
# collegamenti che lo aprono direttamente su quel gioco.
PROGRAMMA = giochi
GIOCHI = invaders tetris pacman pong
OGGETTI = giochi.o invaders.o tetris.o pacman.o pong.o record.o schermo.o tastiera.o grafica.o vt.o
INTESTAZIONI = gioco.h grafica.h record.h schermo.h tastiera.h vt.h

CFLAGS ?= -O2
CFLAGS += -Wall -Wextra $(shell pkg-config --cflags libdrm)
LDLIBS += $(shell pkg-config --libs libdrm) -lm

all: $(PROGRAMMA)

$(PROGRAMMA): $(OGGETTI)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c $(INTESTAZIONI)
	$(CC) $(CFLAGS) -c -o $@ $<

# Prova sul PC (gcc dell'host, niente DRM): make pc. Il programma va in
# build/giochi-pc, fuori dal layer: in src/ finirebbe nei
# sorgenti della recipe.
PC_DIR ?= ../../../../../../build/giochi-pc
pc:
	mkdir -p $(PC_DIR)
	gcc -O1 -g -Wall -Wextra -fsanitize=address,undefined -DHOMETERMINAL_PC \
	    -o $(PC_DIR)/giochi-pc giochi.c invaders.c tetris.c pacman.c pong.c \
	    record.c grafica.c pc.c vt-pc.c -lm

install: $(PROGRAMMA)
	install -d $(DESTDIR)/usr/bin
	install -m 0755 $(PROGRAMMA) $(DESTDIR)/usr/bin/
	for g in $(GIOCHI); do ln -sf $(PROGRAMMA) $(DESTDIR)/usr/bin/$$g; done

clean:
	rm -f $(PROGRAMMA) *.o

.PHONY: all install clean pc
