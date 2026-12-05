**Name:** James Northcombe
**Collaborators:** None

**Note:** the worksheet asks for this repo to be inside the SCCT GitHub organisation. I'm not a member of it yet, so it's on my own account for now.

## Contents
- [Building and running](#building-and-running)
- [Part 1, Task 1 – Booting a tiny kernel](#part-1-task-1--booting-a-tiny-kernel)
- [Part 1, Task 2 – Calling C from assembly](#part-1-task-2--calling-c-from-assembly)
- [Part 1, Task 3 – Framebuffer driver](#part-1-task-3--framebuffer-driver)
- [Part 1 reflection](#part-1-reflection)
- [Part 2 – Inputs and interrupts](#part-2--inputs-and-interrupts)
- [Use of AI](#use-of-ai)
- [References](#references)

## Building and running
Everything I have built, is using the 'csctcloud.uwe.ac.uk', from the main repo folder:

```bash
make             # build kernel.elf and the bootable os.iso
make run         # boot with no screen, logging CPU state to logQ.txt
make run-curses  # boot and show the screen in the terminal
make quit        # (from a second terminal) tell QEMU to quit
make clean       # delete everything that was built```

How the repo is laid out:
```
asp-worksheet2/
├── Makefile
├── README.md
├── images/                 screenshots for this README
├── source/
│   ├── loader.asm          first code that runs: multiboot header, stack, calls C
│   ├── kmain.c             C functions and the test kernel
│   └── link.ld             linker script: where everything goes in memory
├── drivers/
│   ├── io.asm, io.h        outb / inb for talking to I/O ports
│   └── frame_buffer.c/.h   the framebuffer driver
└── iso/boot/grub/
    ├── menu.lst            GRUB's config: where the kernel is
    └── stage2_eltorito     the GRUB bootloader
```

## Part 1, Task 1 – Booting a tiny kernel
**what it does:** boots the machine from scratch, using GRUB (GNU GRand Unified Bootloader), and my kernal puts '0xCAFEBABE' into the 'eax' register.

### How booting works
1. The emulated machine starts its **BIOS**, which loads **GRUB** from the CD image (`os.iso`).
2. GRUB reads `menu.lst`, finds `/boot/kernel.elf`, and loads it into memory.
3. GRUB checks the kernel is real by looking for the **multiboot header**, then jumps to it. From then on my code is in full control. There's no operating system underneath.

### The multiboot header
```nasm
MAGIC_NUMBER equ 0x1BADB002     ; the number GRUB looks for
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER  ; magic + flags + checksum must add up to 0

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM
```
These three values sit at the very start of my code. The checksum is chosen so the three add up to 0, which is how GRUB knows it's found a kernel and not random data.

### The kernel
```nasm
loader:
    mov eax, 0xCAFEBABE     ; put a recognisable value in eax
.loop:
    jmp .loop               ; loop forever
```
It loops forever because there's nothing to return to. In worksheet 1, `asm_main` returned to C's `main`, but here nothing called us.

### The linker script
`link.ld` tells the linker where to put the code in memory:
```
ENTRY(loader)           /* the first instruction is at the label loader */
SECTIONS {
    . = 0x00100000;     /* load the kernel at 1 MB */
    ...
```
The kernel goes at **1 MB** because the memory below that is used by the BIOS, GRUB and hardware. I link with `ld` directly instead of `gcc`, because there's no C library, so I only want my own code in the file.

### The Makefile
- `kernel.elf` is linked from the object files using the linker script.
- `os.iso` copies the kernel into `iso/boot/` and runs `genisoimage` to make a bootable CD image.
- `run` boots the ISO in QEMU with `-d cpu -D logQ.txt`, which logs the CPU registers to a file so I can check what my code did.
- A **pattern rule** (`%.o: %.asm`) builds any `.o` from its `.asm`, so I don't need a rule for every file.

### Testing
I booted it, then searched the log:
```bash
grep -i cafebabe logQ.txt
```
It showed `EAX=cafebabe`, and the CPU's position was `EIP=00100011`. That address proves it's my code running:
- the kernel starts at `0x00100000` (1 MB, from the linker script)
- the multiboot header takes 12 bytes, so `mov eax, 0xCAFEBABE` is at `0x0010000C`
- that instruction is 5 bytes long, so `jmp .loop` is at **`0x00100011`**, which is where the CPU is stuck looping

I also tested booting the kernel directly with `qemu-system-i386 -kernel kernel.elf`, which skips GRUB. Both ways gave `EAX=cafebabe`.

![Task 1 – EAX=cafebabe](images/ws2_task1_cafebabe.png)

## Part 1, Task 2 – Calling C from assembly
**What it does:** sets up a stack, then calls three C functions from the loader: `sum_of_three` from the book, plus `max_of_two` and `factorial`, which I chose.

### Why C needs a stack
C uses the **stack** to pass arguments, store return addresses, and keep local variables. In worksheet 1, the C environment set that up for me. Here nothing has, so the loader reserves 4 KB of memory and points `esp` at it:
```nasm
KERNEL_STACK_SIZE equ 4096

section .bss
kernel_stack:
    resb KERNEL_STACK_SIZE          ; reserve 4 KB for the stack

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE   ; point esp at the END
```
`esp` points at the **end** because the stack grows **downwards**: each `push` moves `esp` to a lower address.

### Calling a C function (cdecl)
```nasm
    push dword 3            ; arguments go on right to left...
    push dword 2
    push dword 1
    call sum_of_three       ; ...so the C function sees (1, 2, 3)
    add esp, 12             ; remove the 3 arguments (3 x 4 bytes)
    mov esi, eax            ; the result comes back in eax
```
This is the **cdecl** convention, the same one as worksheet 1. The caller pushes arguments right to left, the result comes back in `eax`, and the caller removes the arguments afterwards with `add esp`.

I keep each result in a different register (`esi`, `ebx`, `edi`) because cdecl says C functions must leave those unchanged. `eax`, `ecx` and `edx` can be overwritten by any call.

### The C functions
```c
int sum_of_three(int arg1, int arg2, int arg3) { return arg1 + arg2 + arg3; }

int max_of_two(int a, int b) { if (a > b) return a; return b; }

int factorial(int n)
{
    if (n <= 1)
        return 1;
    return n * factorial(n - 1);    /* recursive: each call uses more stack */
}
```
I chose `factorial` because it's **recursive**, so it only works if the stack is set up properly.

### Compiling C with no standard library
```make
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
         -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c
```
These tell gcc there's **no C library** to link with or include, and not to assume any of its features exist (like `printf` or stack protection). `-Wall -Wextra -Werror` turn every warning into an error.

### Testing
| Call | Expected | Register | Result in log |
|---|---|---|---|
| `sum_of_three(1, 2, 3)` | 6 | ESI | `00000006` ✔ |
| `max_of_two(5, 9)` | 9 | EBX | `00000009` ✔ |
| `factorial(4)` | 24 | EDI | `00000018` (24 in hex) ✔ |

The log also showed `ESP=00102000`. The stack is in `.bss`, which starts at `0x00101000`, and it's `0x1000` (4096) bytes long, so its top is at `0x00102000`. `esp` is back there at the end because every `add esp` cleaned up after its call. If one had been forgotten, `esp` would be lower.

![Task 2 – results in registers](images/ws2_task2_c_calls.png)

## Part 1, Task 3 – Framebuffer driver
**What it does:** a driver that writes text to the screen, with a 2D API: move the cursor to (x, y), print strings and numbers, set colours, clear the screen, plus newline and backspace (which I'll need for the keyboard in part 2).

### Memory-mapped I/O: the screen is memory
The screen is 80 columns × 25 rows of characters. The hardware shows whatever is in memory starting at address **`0xB8000`**. Each character cell is **2 bytes**:

| Bits | 15–12 | 11–8 | 7–0 |
|---|---|---|---|
| Meaning | background colour | foreground colour | ASCII character |

So writing to the screen is just writing to memory:
```c
static volatile unsigned short *fb = (volatile unsigned short *) 0x000B8000;

static void fb_write_cell(unsigned short x, unsigned short y, char c)
{
    fb[y * FB_WIDTH + x] = ((unsigned short) colour << 8) | (unsigned char) c;
}
```
- The cell number is `y × 80 + x`: each row is 80 cells, so row `y` starts at `y × 80`.
- The colour goes in the top byte (`<< 8`) and the character in the bottom byte.
- `volatile` tells the compiler that this memory is hardware, so it must actually write every value rather than optimising writes away.

### I/O ports: moving the cursor
The blinking cursor isn't in memory. It's controlled through **I/O ports**, using the `out` instruction. C can't do that, so I wrote `outb` in assembly:
```nasm
outb:
    mov al, [esp + 8]       ; the data byte
    mov dx, [esp + 4]       ; the port number
    out dx, al              ; send it
    ret
```
The cursor position is a 16-bit number, but the port only takes 8 bits at a time, so I send it in two halves:
```c
outb(0x3D4, 14);                    /* "next I'll send the high byte" */
outb(0x3D5, (pos >> 8) & 0xFF);     /* the high byte */
outb(0x3D4, 15);                    /* "next I'll send the low byte" */
outb(0x3D5, pos & 0xFF);            /* the low byte */
```
Port `0x3D4` is the **command** port (what I'm about to send) and `0x3D5` is the **data** port (the value itself).

### The API (`frame_buffer.h`)
| Function | What it does |
|---|---|
| `fb_clear()` | fills the screen with spaces and moves the cursor to (0, 0) |
| `fb_set_color(fg, bg)` | sets the colour for text written after it (16 colours) |
| `fb_move(x, y)` | moves the cursor to column x, row y (kept on screen) |
| `fb_write_char(c)` | writes one character; wraps at the end of a line; `\n` starts a new line |
| `fb_write_string(s)` | writes characters until it reaches the 0 at the end of the string |
| `fb_write_int(n)` | writes a number in decimal, including negatives |
| `fb_write_hex(n)` | writes a number as `0x` plus 8 hex digits |
| `fb_newline()` | moves to the start of the next line, scrolling if at the bottom |
| `fb_backspace()` | moves back one cell and blanks it |

**Printing numbers without a C library:** there's no `printf`, so `fb_write_int` works out the digits itself. `n % 10` gives the last digit and `n / 10` removes it. That gives the digits backwards, so I store them and print them in reverse.

**Scrolling:** when text goes past the bottom row, every row is copied up one, and the bottom row is cleared.

### The test kernel
The loader now calls `kmain()` after the Task 2 functions. `kmain` uses every part of the API:
```c
fb_set_color(FB_WHITE, FB_BLUE);
fb_clear();
fb_move(30, 0);
fb_write_string("Tiny OS - framebuffer test");
...
fb_write_int(-42);
fb_write_hex(0xCAFEBABE);
...
fb_write_string("Backspace test: abcX");
fb_backspace();                     /* should remove the X */
```

### Seeing the screen: curses mode
`make run-curses` runs QEMU with `-display curses`, which draws the screen inside the terminal. In this mode QEMU can't be stopped with a key press, so it also starts a **telnet monitor**. From a second terminal, `make quit` connects to it and sends `quit`.

I didn't use the worksheet's fixed port (45454). csctcloud is shared, so another student might already be using it, which would stop QEMU starting. The Makefile works out a port from my user ID instead:
```make
TELNET_PORT ?= $(shell echo $$(( 40000 + $$(id -u) % 20000 )))
```

### Testing
| Test | Expected | Result |
|---|---|---|
| `fb_clear` + `fb_set_color` | whole screen blue | ✔ |
| `fb_move(30, 0)` | title centred on the top row | ✔ |
| `fb_write_int` | 6, 9, 24 from the Task 2 functions | ✔ |
| negative number | -42 | ✔ |
| `fb_write_hex` | 0xCAFEBABE | ✔ |
| colours | red, green, yellow, black on grey | ✔ |
| `fb_move(60, 20)` | "(60, 20)" in the bottom right | ✔ |
| `fb_backspace` | "abcX" shows as "abc" | ✔ |
| cursor | appears straight after the last text | ✔ |

The cursor appears in the right place, which shows the `outb` calls work. It doesn't blink, because in curses mode QEMU uses the terminal's own cursor, and VS Code's terminal cursor doesn't blink by default.

![Task 3 – framebuffer test](images/ws2_task3_framebuffer.png)

Since part 2 replaced the test kernel with the terminal, the test can still be run with the `fbtest` command (see Part 2).

## Part 1 reflection
- **There's nothing underneath an OS.** No `main`, no stack, no `printf`. I had to set up the stack myself before C could run, and write my own number printing.
- **Two ways to talk to hardware:** writing to memory (the framebuffer at `0xB8000`) and I/O ports (`out` to `0x3D4`/`0x3D5` for the cursor).
- **Problems I had:**
  - At first `cafebabe` never appeared in the log. I found `menu.lst` was in `iso/boot` instead of `iso/boot/grub`, so GRUB couldn't find the kernel.
  - Even after fixing that, it still didn't appear. Comparing log sizes showed the shared server is slow: QEMU was being stopped while the BIOS was still starting, before my kernel ran. Waiting 30–60 seconds fixed it.
  - The `-d cpu` log grew to 180 MB, and the server's disk is nearly full, so I delete `logQ.txt` after each test and don't log in `run-curses`.
  - Stopping QEMU with `timeout` left the terminal garbled. `reset` fixes it, and redirecting QEMU's input and output stops it happening.
  - I briefly ran commands in my worksheet 1 window. `git status` showed worksheet 1 was untouched, and since then I keep the two in separate windows and check the prompt.
- **What I'd improve:** `fb_write_cell` could check x and y itself, and printing could support more formats (like padding numbers).

## Part 2 – Inputs and interrupts
**What it does:** the OS now reads the keyboard. Typed keys appear on screen, they're saved in a buffer, and a small terminal reads whole lines and runs commands. `kmain` no longer runs the part 1 test screen. It sets up interrupts and then starts the terminal:
```c
interrupts_install_idt();       /* set up the IDT and the PIC */
enable_hardware_interrupts();   /* start receiving keyboard interrupts */
terminal_run();                 /* never returns */
```

New files:
```
drivers/
├── type.h                          short names for integer types (u8int, u32int, s32int...)
├── io.asm, io.h                    added inb (read a port) and outw (needed for shutdown)
├── pic.c, pic.h                    sets up the PIC, the chip that passes on hardware interrupts
├── interrupts.c, interrupts.h      the IDT and the C interrupt handler
├── interrupt_asm.asm               loads the IDT, and the common handler that saves registers
├── interrupt_handlers.asm          the entry point for interrupt 33 (the keyboard)
├── hardware_interrupt_enabler.asm  sti / cli to turn interrupts on and off
├── keyboard.c, keyboard.h          reads scan codes and turns them into characters
└── input.c, input.h                the input buffer: getc() and readline()
source/
└── terminal.c, terminal.h          the myos> terminal and its commands
```

### Task 1 – Keyboard interrupts
**How an interrupt works:** the keyboard doesn't wait to be asked. When a key is pressed it sends a signal (IRQ 1) to the **PIC**, which interrupts the CPU. The CPU stops what it's doing, looks up interrupt number 33 in the **IDT** (Interrupt Descriptor Table, a list of which function handles which interrupt), and jumps to my handler. When the handler finishes, the CPU carries on from where it was.

**Setting it up:**
1. **The IDT:** `interrupts_install_idt()` fills in entry 33 with the address of my keyboard handler and loads the table with the `lidt` instruction.
2. **Remapping the PIC:** at start-up the PIC sends hardware interrupts as numbers 8–15, which clash with the CPU's own error interrupts (8 is "double fault"). `pic_remap` moves them to start at 32, so the keyboard (IRQ 1) becomes interrupt 33.
3. **Masking:** after remapping, I turn off (mask) every IRQ and then turn on only the keyboard. If the timer were left on, it would fire an interrupt that has no handler and crash the OS.
4. **Turning interrupts on:** `enable_hardware_interrupts()` runs `sti`.

**The handler:** the assembly entry point saves all the registers, then calls `interrupt_handler()` in C. For the keyboard it:
1. reads the **scan code** from port `0x60`. A scan code says *which key* was pressed, not which letter it is
2. ignores **key releases** (scan codes with the top bit, `0x80`, set)
3. turns the scan code into a character with a lookup table in `keyboard_scan_code_to_ascii()` (for example `0x1E` → `a`, `0x1C` → Enter, `0x0E` → backspace)
4. shows it on screen and saves it in the input buffer
5. **acknowledges** the interrupt to the PIC. Without this the PIC never sends another one, so the keyboard would only work once.

```c
} else {
    fb_write_char(ascii);       /* show it on screen */
    line_length++;
    input_put(ascii);           /* and save it for getc */
}
...
pic_acknowledge(interrupt);     /* ready for the next interrupt */
```

**Backspace and Enter:** Enter moves to a new line (`fb_newline`, which scrolls when it reaches the bottom). Backspace uses `fb_backspace` from part 1. The handler counts how many characters have been typed on the current line, so backspace stops there and **can't delete the `myos>` prompt**.

**Differences from the worksheet code:**
- The IDT entry uses the code segment read from the `cs` register, instead of assuming it's `0x08`.
- All other IRQs are masked, as explained above.
- The `cpu_state` struct lists the registers in the order the assembly actually pushes them, so they're read correctly.

### Task 2 – Input buffer: `getc()` and `readline()`
**Why a buffer is needed:** keys arrive whenever the user presses them, but the terminal only reads when it's ready. The buffer stores keys in between, so none are lost.

**A circular buffer:** it's an array with two positions. The keyboard handler adds characters at `head`, and `getc()` takes them out at `tail`. When either one reaches the end of the array it wraps round to 0, so the space is reused. `count` says how many characters are waiting. If the buffer is full, new keys are dropped rather than overwriting old ones.

```c
buffer[head] = c;
head = (head + 1) % INPUT_BUFFER_SIZE;    /* wrap round to 0 at the end */
count++;
```

**`getc()`** returns the next character, and waits if nothing has been typed yet:
- It turns interrupts **off** while it reads the buffer, so the keyboard handler can't change it halfway through, then turns them back on.
- If the buffer is empty, it runs `sti; hlt`, which turns interrupts on and sleeps the CPU until the next interrupt. This uses no CPU while waiting, unlike a busy loop.

**`readline(buf, size)`** calls `getc()` until Enter, and stores the characters in `buf`:
- Backspace removes the last stored character.
- It never writes more than `size - 1` characters, so a long line can't overflow `buf`. The last space is kept for the `0` that ends the string.

### Task 3 – The terminal
`terminal_run()` loops forever: it prints the `myos> ` prompt, reads a line with `readline`, and runs it.

**Running a line:** `run_line` skips any spaces at the start, takes the **first word as the command**, and passes the **rest of the line as the arguments**. An empty line just gives a new prompt.

**The command table:** each command has a name, a description and the function to run:
```c
static struct command commands[] = {
    { "help",     "show this list",               cmd_help     },
    { "echo",     "echo [text] - print the text", cmd_echo     },
    { "clear",    "clear the screen",             cmd_clear    },
    { "version",  "show the OS version",          cmd_version  },
    { "shutdown", "turn the machine off",         cmd_shutdown },
    { "fbtest",   "run the part 1 framebuffer test", cmd_fbtest },
};
```
`run_line` loops through the table and compares the name with my own `str_equal` function, since there's no C library. If nothing matches, it prints `Unknown command: <name> (type 'help')`. Adding a new command only needs one new line in the table, and `help` lists it automatically because it loops through the same table.

| Command | What it does |
|---|---|
| `help` | lists every command with its description |
| `echo <text>` | prints the text back |
| `clear` | clears the screen |
| `version` | prints `TinyOS 0.1` |
| `shutdown` | powers off QEMU by writing to its power-off port (`0x604`) with `outw`. On real hardware it would just stop the CPU |
| `fbtest` | runs the part 1 framebuffer test screen (type `clear` afterwards) |

### Testing
Run with `make run-curses`, then wait for "Welcome to TinyOS!" (the server can take 30–60 seconds to boot).

| Test | Typed | Expected | Result |
|---|---|---|---|
| Help | `help` | list of all the commands | ✔ |
| Echo | `echo hello world` | `hello world` | ✔ |
| Echo with no text | `echo` | an empty line | ✔ |
| Version | `version` | `TinyOS 0.1` | ✔ |
| Unknown command | `apples` | `Unknown command: apples (type 'help')` | ✔ |
| Empty line | just Enter | a new prompt, no error | ✔ |
| Backspace | `echo abc`, then backspace lots | text is erased but stops at `myos> ` | ✔ |
| Typing during boot | keys pressed before the prompt | saved in the buffer, shown once the prompt appears | ✔ |
| Clear | `clear` | blank screen with a new prompt | ✔ |
| Framebuffer test | `fbtest` | the part 1 test screen | ✔ |
| Shutdown | `shutdown` | QEMU closes | ✔ |

The "typing during boot" result happened by accident: I typed while it was still starting, and those keys appeared after the prompt. That shows the buffer was keeping them until the terminal was ready to read.

![Part 2 – terminal tests](images/ws2_part2_terminal.png)

![Part 2 – fbtest command](images/ws2_fbtest.png)

### Part 2 reflection
- **What I learned:** the difference between *polling* (keep asking "has a key been pressed?") and *interrupts* (the hardware tells you). Interrupts let the CPU sleep with `hlt` until there's something to do.
- **Problems I hit:** at first the terminal wouldn't take any typing. It was still booting, or the terminal panel didn't have focus. VS Code's light theme also made the curses screen look patchy, so I switched to a dark theme for the screenshots.
- **What I'd improve:** support Shift and Caps Lock (only lower case works at the moment), command history with the arrow keys, and tab completion.

## Use of AI
I used Claude (Anthropic) as a tutor for this worksheet. It explained the concepts, wrote most of the code for Part 1 Tasks 2 and 3 and for Part 2 (the interrupts, keyboard, input buffer and terminal), helped me debug the boot problems, and drafted this README, which I edited. I built and tested everything myself, and went through the code to make sure I understand how it works.

## References
Anthropic (2026) *Claude* [Large language model]. Available at: https://claude.ai (Accessed: 4 December 2026).

Carter, P.A. (2006) *PC Assembly Language*. Available at: http://pacman128.github.io/pcasm/ (Accessed: 4 December 2026).

Gaster, B.R. (2026) *Worksheet 2 Part 1: Starting a Tiny OS* and *Worksheet 2: Inputs & Interrupts*. UFCFWK-15-2 Advanced Systems Programming. University of the West of England.

Helin, E. and Renberg, A. (2015) *The little book about OS development*. Available at: https://littleosbook.github.io/ (Accessed: 4 December 2026).

OSDev Wiki (no date) *Text Mode Cursor*. Available at: https://wiki.osdev.org/Text_Mode_Cursor (Accessed: 4 December 2026).
