#include <arch/i386/irq.h>
#include <arch/i386/isr.h>
#include <arch/i386/sysio.h>

//#include <stdio.h>

#define LOCK_SCROLL 0x1
#define LOCK_NUM    0x2
#define LOCK_CAPS   0x4

static unsigned char kbdus[256] = {
       0,   27,  '1',  '2',  '3',  '4',  '5',  '6',     //   0 ..   7  1: Escape
     '7',  '8',  '9',  '0',  '-',  '=', '\b', '\t',     //   8 ..  15
     'q',  'w',  'e',  'r',  't',  'y',  'u',  'i',     //  16 ..  23
     'o',  'p',  '[',  ']', '\n',    0,  'a',  's',     //  24 ..  31 29: LCtrl
     'd',  'f',  'g',  'h',  'j',  'k',  'l',  ';',     //  32 ..  39
    '\'',  '`',    0, '\\',  'z',  'x',  'c',  'v',     //  40 ..  47 42: LShift
     'b',  'n',  'm',  ',',  '.',  '/',    0,  '*',     //  48 ..  55 54: RShift
       0,  ' ',    0,    0,    0,    0,    0,    0,     //  56 ..  63 56: LAlt 58: CLock 59: F1 60: F2 61: F3 62: F4 63: F5
       0,    0,    0,    0,    0,    0,    0,  '7',     //  64 ..  71 64: F6 65: F7 66: F8 67: F9 68: F10 69: NLock 70: SLock 71: K7
     '8',  '9',  '-',  '4',  '5',  '6',  '+',  '1',     //  72 ..  79 72: K8 73: K9 74: K- 75: K4 76: K5 77: K6 78: K+ 79: K1
     '2',  '3',  '0',  '.',    0,    0,    0,    0,     //  80 ..  87 80: K2 81: K3 82: K0 83: K. 84: SysRq (85/86) 87: F11
       0,                                               //  88        88: F12

             0,    0,    0,    0,    0,    0,    0,     //  89 ..  95 91: WLeft 92: WRight 93: WMenu
       0,    0,    0,    0,    0,    0,    0,    0,     //  96 .. 103
       0,    0,    0,    0,    0,    0,    0,    0,     // 104 .. 111
       0,    0,    0,    0,    0,    0,    0,    0,     // 112 .. 119
       0,    0,    0,    0,    0,    0,    0,    0,     // 120 .. 127

       0,   27,  '!',  '@',  '#',  '$',  '%',  '^',     // 128 .. 135
     '&',  '*',  '(',  ')',  '_',  '+', '\b', '\t',     // 136 .. 143
     'Q',  'W',  'E',  'R',  'T',  'Y',  'U',  'I',     // 144 .. 151
     'O',  'P',  '{',  '}', '\r',    0,  'A',  'S',     // 152 .. 159
     'D',  'F',  'G',  'H',  'J',  'K',  'L',  ':',     // 160 .. 167
     '"',  '~',    0,  '|',  'Z',  'X',  'C',  'V',     // 168 .. 175
     'B',  'N',  'M',  '<',  '>',  '?',    0,  '*',     // 176 .. 183
       0,  ' ',    0,    0,    0,    0,    0,    0,     // 184 .. 191
       0,    0,    0,    0,    0,    0,    0,    0,     // 192 .. 199
       0,    0,  '-',    0,    0,    0,  '+',    0,     // 200 .. 207
       0,    0,    0,    0,    0,    0,    0,    0,     // 208 .. 215
       0,                                               // 216

             0,    0,    0,    0,    0,    0,    0,     // 217 .. 223
       0,    0,    0,    0,    0,    0,    0,    0,     // 224 .. 231
       0,    0,    0,    0,    0,    0,    0,    0,     // 232 .. 239
       0,    0,    0,    0,    0,    0,    0,    0,     // 240 .. 247
       0,    0,    0,    0,    0,    0,    0,    0      // 248 .. 255

};

static unsigned char status = LOCK_NUM;
static unsigned char buffer[256] = { 0 };
static unsigned int index = 0;
static unsigned char shift = 0;
static unsigned char scroll = 0;
static unsigned char extended = 0;

static void keyboard_putc(unsigned char c) {
	if (c == 0 || index == 256)
		return;
	buffer[index] = c;
	index++;
}

static void keyboard_ack() {
	while (!(inportb(0x60) == 0xFA));
}

static void keyboard_leds(unsigned char status) {
	outportb(0x60, 0xED);
	keyboard_ack();
	outportb(0x60, status);
	keyboard_ack();
}

unsigned char keyboard_getch() {
	if (index == 0)
		return 0;
	__asm__ __volatile__ ("cli");
	// We should not be interrupted!
	unsigned char res = buffer[--index];
	__asm__ __volatile__ ("sti");
	return res;
}

void keyboard_handler(__attribute__((unused)) registers_t *regs) {
	unsigned char scancode;
	unsigned char chr;
	scancode = inportb(0x60);

	//__builtin_printf("(%d) ", scancode);

	if (scancode & 0x80) {
		// on_key_up
		switch (scancode - 0x80) {
		case 42: // LSHIFT
		case 54: // RSHIFT
			shift = 0;
			break;
		case 70: // SCROLL_LOCK
			scroll = 0;
			break;
		case 96:
			extended = 1;
			break;
		case 250: // ACK
			break;
		default:
			if (extended) {
				extended = 0;
			}
		}
	} else {
		// on_key_down
		switch (scancode) {
		case 42: // LSHIFT
		case 54: // RSHIFT
			shift = 0x80;
			break;
		case 58: // CAPSLOCK
			status ^= LOCK_CAPS;
			keyboard_leds(status);
			break;
		case 69: // NUMLOCK
			status ^= LOCK_NUM;
			keyboard_leds(status);
			break;
		case 70: // SCROLL_LOCK
			if (!scroll) { // Eliminate repeat
				scroll = 1;
				status ^= LOCK_SCROLL;
				keyboard_leds(status);
			}
			break;
//		case 96:
//			__builtin_printf("aha 1");
//			break;
		default:
			// Implement caps lock
			if ((status & LOCK_CAPS) == LOCK_CAPS) {
				chr = kbdus[scancode];
				if (chr >= 97 && chr <= 122) { // Inverse a..z
					scancode ^= 0x80;
				}
			}

			// Implement num lock
			if ((status & LOCK_NUM) == LOCK_NUM) {
				//__builtin_printf("(%x) ", scancode);
			}

			if (extended) {
				extended = 0;
			}

			keyboard_putc(kbdus[scancode ^ shift]);
		}
	}
}

void init_keyboard() {
	//outportb(0x60, 0xF0);
	//__builtin_printf("(%u) ", inportb(0x60));
//	keyboard_ack();
	//outportb(0x60, 0x3);
	//keyboard_ack();
	//__builtin_printf("(%u) ", inportb(0x60));
	//__builtin_printf("(%u) ", inportb(0x60));
	keyboard_leds(status);
	install_interrupt_handler(1, keyboard_handler);
	__builtin_printf("[kbd] initialized\n");
}
