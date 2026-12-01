CC = gcc
CFLAGS = -Wall -Wextra -pthread

TARGETS = q1 q2a q2b editor journalist

all: $(TARGETS)

q1: q1.c
	$(CC) $(CFLAGS) -o $@ $<

q2a: q2a.c
	$(CC) $(CFLAGS) -o $@ $<

q2b: q2b.c
	$(CC) $(CFLAGS) -o $@ $<

editor: editor.c
	$(CC) $(CFLAGS) -o $@ $<

journalist: journalist.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGETS)
