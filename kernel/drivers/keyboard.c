/* ============================================================================
 * MagixOS - Keyboard Driver (PS/2)
 * ============================================================================ */

#include <kernel/keyboard.h>
#include <kernel/irq.h>
#include <kernel/idt.h>

static kb_buffer_t kb_buffer;

/* US QWERTY scancode set 1 */
static const char scancode_ascii[128] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0, 'a','s','d','f','g','h','j','k','l',';','\'','`',
    0, '\\','z','x','c','v','b','n','m',',','.','/', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

static const char scancode_shift[128] = {
    0, 27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0, 'A','S','D','F','G','H','J','K','L',':','"','~',
    0, '|','Z','X','C','V','B','N','M','<','>','?', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

static int shift_pressed = 0;

void keyboard_init(void)
{
    kb_buffer.head = 0;
    kb_buffer.tail = 0;
    kb_buffer.count = 0;
    irq_install_handler(1, keyboard_handler);
}

void keyboard_handler(registers_t* regs)
{
    uint8_t scancode = inb(KB_DATA_PORT);

    /* Shift key handling */
    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = 1;
        return;
    }
    if (scancode == 0xAA || scancode == 0xB6) {
        shift_pressed = 0;
        return;
    }

    /* Ignore key release (bit 7 set) */
    if (scancode & 0x80) return;

    /* Convert scancode to ASCII */
    char c;
    if (shift_pressed) {
        c = scancode_shift[scancode];
    } else {
        c = scancode_ascii[scancode];
    }

    if (c == 0) return;

    /* Add to buffer */
    if (kb_buffer.count < KB_BUFFER_SIZE) {
        kb_buffer.buffer[kb_buffer.tail] = c;
        kb_buffer.tail = (kb_buffer.tail + 1) % KB_BUFFER_SIZE;
        kb_buffer.count++;
    }
}

char keyboard_getchar(void)
{
    while (kb_buffer.count == 0) {
        __asm__ volatile("hlt");
    }

    char c = kb_buffer.buffer[kb_buffer.head];
    kb_buffer.head = (kb_buffer.head + 1) % KB_BUFFER_SIZE;
    kb_buffer.count--;
    return c;
}

int keyboard_has_data(void)
{
    return kb_buffer.count > 0;
}
