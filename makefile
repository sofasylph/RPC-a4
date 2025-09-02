# Makefile for rpn_v1 and rpn_v2

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -DRPN_CORE_TEST

all: rpn_v1 rpn_v2

rpn_v1: rpn_core_v1.c
	$(CC) $(CFLAGS) -o $@ $^ -lm

rpn_v2: rpn_core_v2.c
	$(CC) $(CFLAGS) -o $@ $^ -lm

clean:
	rm -f rpn_v1 rpn_v2
