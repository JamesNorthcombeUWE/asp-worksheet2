#include "source/terminal.h"
#include "drivers/frame_buffer.h"
#include "drivers/input.h"
#include "drivers/io.h"
#include "drivers/hardware_interrupt_enabler.h"

#define LINE_SIZE  80
#define OS_VERSION "TinyOS 0.1"

/* ---- small string helpers (no C library!) ---- */

static int str_equal(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;            /* both reached the 0 at the same time */
}

/* ---- the commands ---- */

static void cmd_help(char *args);
static void cmd_echo(char *args);
static void cmd_clear(char *args);
static void cmd_version(char *args);
static void cmd_shutdown(char *args);
static void cmd_fbtest(char *args);

void framebuffer_test(void);        /* defined in kmain.c */

struct command {
    const char *name;
    const char *description;
    void (*function)(char *args);   /* pointer to the function to run */
};

static struct command commands[] = {
    { "help",     "show this list",              cmd_help     },
    { "echo",     "echo [text] - print the text", cmd_echo     },
    { "clear",    "clear the screen",            cmd_clear    },
    { "version",  "show the OS version",         cmd_version  },
    { "shutdown", "turn the machine off",        cmd_shutdown },
    { "fbtest",   "run the part 1 framebuffer test", cmd_fbtest },
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static void cmd_help(char *args)
{
    unsigned int i;
    (void) args;                    /* not used */

    fb_write_string("Commands:\n");
    for (i = 0; i < COMMAND_COUNT; i++) {
        fb_write_string("  ");
        fb_write_string(commands[i].name);
        fb_write_string(" - ");
        fb_write_string(commands[i].description);
        fb_write_char('\n');
    }
}

static void cmd_echo(char *args)
{
    fb_write_string(args);
    fb_write_char('\n');
}

static void cmd_clear(char *args)
{
    (void) args;
    fb_clear();
}

static void cmd_version(char *args)
{
    (void) args;
    fb_write_string(OS_VERSION);
    fb_write_char('\n');
}

static void cmd_shutdown(char *args)
{
    (void) args;
    fb_write_string("Shutting down...\n");
    disable_hardware_interrupts();
    outw(0x604, 0x2000);            /* QEMU's power-off port */

    /* If that didn't work (e.g. real hardware), just stop the CPU */
    fb_write_string("It is now safe to turn off the machine.\n");
    while (1)
        __asm__ volatile ("hlt");
}

static void cmd_fbtest(char *args)
{
    (void) args;
    framebuffer_test();                 /* the part 1, task 3 test screen */
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_move(0, 16);
    fb_write_string("(type 'clear' to go back to a normal screen)\n");
}
/* ---- parsing and running a line ---- */

static void run_line(char *line)
{
    char *name = line;
    char *args;
    unsigned int i;

    while (*name == ' ')            /* skip spaces before the command */
        name++;
    if (*name == '\0')
        return;                     /* empty line: do nothing */

    /* The command is the first word: find the space after it */
    args = name;
    while (*args != ' ' && *args != '\0')
        args++;

    if (*args == ' ') {
        *args = '\0';               /* end the command name here... */
        args++;
        while (*args == ' ')        /* ...and skip spaces before the args */
            args++;
    }

    /* Look the command up in the table and run it */
    for (i = 0; i < COMMAND_COUNT; i++) {
        if (str_equal(name, commands[i].name)) {
            commands[i].function(args);
            return;
        }
    }

    fb_write_string("Unknown command: ");
    fb_write_string(name);
    fb_write_string(" (type 'help')\n");
}

void terminal_run(void)
{
    char line[LINE_SIZE];

    while (1) {
        fb_write_string("myos> ");
        readline(line, LINE_SIZE);
        run_line(line);
    }
}
