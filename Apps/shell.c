/* isha: the intelaOS shell with a tiny in-memory filesystem. */
#include "console.h"
#include "shell.h"

#define MAX_FILES 32
#define NAME_LEN 24
#define DATA_LEN 512
#define LINE_LEN 128

static struct file { int used; char name[NAME_LEN]; char data[DATA_LEN]; } fs[MAX_FILES];

static int eq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}
static void copy(char *d, const char *s, int max) {
    int i = 0;
    for (; s[i] && i < max - 1; i++) d[i] = s[i];
    d[i] = 0;
}
static void print(const char *s) { while (*s) con_putc(*s++); }
static void println(const char *s) { print(s); con_putc('\n'); }

static struct file *find(const char *name) {
    for (int i = 0; i < MAX_FILES; i++)
        if (fs[i].used && eq(fs[i].name, name)) return &fs[i];
    return 0;
}
static struct file *create(const char *name) {
    struct file *f = find(name);
    if (f) return f;
    int n = 0;
    while (name[n]) n++;
    if (n == 0 || n >= NAME_LEN) { println("bad file name (1-23 characters)"); return 0; }
    for (int i = 0; i < MAX_FILES; i++)
        if (!fs[i].used) {
            fs[i].used = 1;
            copy(fs[i].name, name, NAME_LEN);
            fs[i].data[0] = 0;
            return &fs[i];
        }
    println("filesystem full");
    return 0;
}

/* Split off the first word; returns the rest of the line. */
static char *split(char *s) {
    while (*s && *s != ' ') s++;
    if (*s) *s++ = 0;
    while (*s == ' ') s++;
    return s;
}

static void logo(void) {
    println("  _       _       _        ___  ____");
    println(" (_)_ __ | |_ ___| | __ _ / _ \\/ ___|");
    println(" | | '_ \\| __/ _ \\ |/ _` | | | \\___ \\");
    println(" | | | | | ||  __/ | (_| | |_| |___) |");
    println(" |_|_| |_|\\__\\___|_|\\__,_|\\___/|____/");
}

static void about(void) {
    char cpu[13];
    con_cpu(cpu);
    logo();
    println("");
    println(" OS:      intelaOS 0.1");
    println(" Machine: Cedbook");
    println(" Shell:   isha");
    print(" CPU:     "); println(cpu);
    println(" License: MIT (open source)");
}

static void run(char *line) {
    while (*line == ' ') line++;
    char *arg = split(line);

    if (!*line) return;
    if (eq(line, "help")) {
        println("help about ls cat touch write rm echo uname whoami clear reboot");
        println("write <file> <text>  adds a line to a file");
    } else if (eq(line, "about")) {
        about();
    } else if (eq(line, "ls")) {
        for (int i = 0; i < MAX_FILES; i++)
            if (fs[i].used) println(fs[i].name);
    } else if (eq(line, "cat")) {
        struct file *f = find(arg);
        if (f) print(f->data); else println("no such file");
    } else if (eq(line, "touch")) {
        create(arg);
    } else if (eq(line, "write")) {
        char *text = split(arg);
        struct file *f = create(arg);
        if (!f) return;
        int n = 0, t = 0;
        while (f->data[n]) n++;
        while (text[t]) t++;
        if (n + t + 2 > DATA_LEN) { println("file full"); return; }
        copy(f->data + n, text, t + 1);
        f->data[n + t] = '\n';
        f->data[n + t + 1] = 0;
    } else if (eq(line, "rm")) {
        struct file *f = find(arg);
        if (f) f->used = 0; else println("no such file");
    } else if (eq(line, "echo")) {
        println(arg);
    } else if (eq(line, "uname")) {
        println("intelaOS 0.1 x86");
    } else if (eq(line, "whoami")) {
        println("cedbook");
    } else if (eq(line, "clear")) {
        con_clear();
    } else if (eq(line, "reboot")) {
        con_reboot();
    } else {
        print(line); println(": command not found (try 'help')");
    }
}

void shell_run(void) {
    char line[LINE_LEN];
    struct file *f = create("readme.txt");
    if (f) copy(f->data, "Welcome to intelaOS. Type 'help' to start.\n", DATA_LEN);

    logo();
    println("\nWelcome to intelaOS 0.1. Type 'help'.\n");
    for (;;) {
        int n = 0;
        print("cedbook@intela:~$ ");
        for (;;) {
            char c = con_getc();
            if (c == '\n') break;
            if (c == '\b') { if (n > 0) { n--; con_putc('\b'); } }
            else if (c >= ' ' && n < LINE_LEN - 1) { line[n++] = c; con_putc(c); }
        }
        line[n] = 0;
        con_putc('\n');
        run(line);
    }
}
