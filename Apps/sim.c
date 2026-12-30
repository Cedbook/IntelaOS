/* Runs the intelaOS shell in a normal terminal, without booting. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "console.h"
#include "shell.h"

void con_putc(char c) { if (c == '\b') fputs("\b \b", stdout); else putchar(c); }
char con_getc(void) { fflush(stdout); int c = getchar(); if (c == EOF) exit(0); return (char)c; }
void con_clear(void) { fputs("\033[2J\033[H", stdout); }
void con_reboot(void) { exit(0); }
void con_cpu(char out[13]) { strcpy(out, "simulator"); }
int main(void) { shell_run(); return 0; }
