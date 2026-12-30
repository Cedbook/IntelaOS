/* Everything the shell needs from the machine. */
#ifndef CONSOLE_H
#define CONSOLE_H
void con_putc(char c);
char con_getc(void);
void con_clear(void);
void con_reboot(void);
void con_cpu(char out[13]);
#endif
