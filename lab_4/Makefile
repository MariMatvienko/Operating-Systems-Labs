CC      = gcc
CFLAGS  = -Wall -Wextra -fPIC
LDLIBS  = -lm
RPATH   = -Wl,-rpath,'$$ORIGIN'

LIBS = liblab1.so liblab2.so
all: $(LIBS) main1_lab1 main1_lab2 main2

liblab1.so: lib1.c contract.h
	$(CC) $(CFLAGS) -shared -o $@ $< $(LDLIBS)

liblab2.so: lib2.c contract.h
	$(CC) $(CFLAGS) -shared -o $@ $< $(LDLIBS)

main1_lab1: main1.c contract.h liblab1.so
	$(CC) $(CFLAGS) -o $@ $< -L. -llab1 $(LDLIBS) $(RPATH)

main1_lab2: main1.c contract.h liblab2.so
	$(CC) $(CFLAGS) -o $@ $< -L. -llab2 $(LDLIBS) $(RPATH)

main2: main2.c contract.h | $(LIBS)
	$(CC) $(CFLAGS) -o $@ $< -ldl $(LDLIBS) $(RPATH)

clean:
	rm -f $(LIBS) main1_lab1 main1_lab2 main2 *.o

.PHONY: all clean
