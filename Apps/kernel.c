/* intelaOS kernel: VGA text screen + PS/2 keyboard (US layout). */
#include <stddef.h>
#include <stdint.h>
#include "console.h"
#include "shell.h"

#define COLS 80
#define ROWS 25
#define COLOR 0x0F00 /* white on black */

static volatile uint16_t *const vga = (uint16_t *)0xB8000;
static int row, col;

static inline void outb(uint16_t port, uint8_t v) {
    __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static void move_cursor(void) {
    uint16_t p = (uint16_t)(row * COLS + col);
    outb(0x3D4, 0x0F); outb(0x3D5, p & 0xFF);
    outb(0x3D4, 0x0E); outb(0x3D5, p >> 8);
}

void con_clear(void) {
    for (int i = 0; i < COLS * ROWS; i++) vga[i] = COLOR | ' ';
    row = col = 0;
    move_cursor();
}

static void scroll(void) {
    for (int i = 0; i < COLS * (ROWS - 1); i++) vga[i] = vga[i + COLS];
    for (int i = COLS * (ROWS - 1); i < COLS * ROWS; i++) vga[i] = COLOR | ' ';
    row = ROWS - 1;
}

void con_putc(char c) {
    if (c == '\n') {
        col = 0; row++;
    } else if (c == '\b') {
        if (col > 0) col--;
        else if (row > 0) { row--; col = COLS - 1; }
        vga[row * COLS + col] = COLOR | ' ';
    } else {
        vga[row * COLS + col] = COLOR | (uint8_t)c;
        if (++col == COLS) { col = 0; row++; }
    }
    if (row >= ROWS) scroll();
    move_cursor();
}

static const char normal[58] =
    "\0\0" "1234567890-=\b\t" "qwertyuiop[]\n\0" "asdfghjkl;'`\0\\" "zxcvbnm,./\0*\0 ";
static const char shifted[58] =
    "\0\0" "!@#$%^&*()_+\b\t" "QWERTYUIOP{}\n\0" "ASDFGHJKL:\"~\0|" "ZXCVBNM<>?\0*\0 ";

char con_getc(void) {
    static int shift;
    for (;;) {
        while (!(inb(0x64) & 1)) __asm__ volatile("pause");
        uint8_t sc = inb(0x60);
        if (sc == 0x2A || sc == 0x36) { shift = 1; continue; }
        if (sc == 0xAA || sc == 0xB6) { shift = 0; continue; }
        if (sc >= sizeof(normal)) continue; /* key releases and others */
        char c = shift ? shifted[sc] : normal[sc];
        if (c) return c;
    }
}

void con_reboot(void) {
    while (inb(0x64) & 2) { }
    outb(0x64, 0xFE);
}

void con_cpu(char out[13]) {
    uint32_t a = 0, b, c, d;
    __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
    uint32_t r[3] = { b, d, c };
    for (int i = 0; i < 12; i++) out[i] = (char)(r[i / 4] >> (8 * (i % 4)));
    out[12] = 0;
}

void kernel_main(void) {
    con_clear();
    shell_run();
}
