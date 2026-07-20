/* ============================================================================
 * MagixOS - VGA Text Mode Driver
 * ============================================================================ */

#include <kernel/vga.h>
#include <kernel/idt.h>

static uint16_t* vga_buffer = (uint16_t*)VGA_ADDRESS;
static int vga_row = 0;
static int vga_col = 0;
static uint8_t vga_color = VGA_ENTRY_COLOR(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);

static uint16_t vga_entry(char c, uint8_t color)
{
    return (uint16_t)c | ((uint16_t)color << 8);
}

static uint8_t vga_make_color(uint8_t fg, uint8_t bg)
{
    return fg | (bg << 4);
}

void vga_init(void)
{
    vga_buffer = (uint16_t*)VGA_ADDRESS;
    vga_clear();
}

void vga_clear(void)
{
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = vga_entry(' ', vga_color);
    }
    vga_row = 0;
    vga_col = 0;
    vga_set_cursor(0, 0);
}

void vga_set_color(uint8_t fg, uint8_t bg)
{
    vga_color = vga_make_color(fg, bg);
}

static void vga_update_cursor(void)
{
    uint16_t pos = vga_row * VGA_WIDTH + vga_col;
    outb(VGA_CTRL, 0x0F);
    outb(VGA_DATA, (uint8_t)(pos & 0xFF));
    outb(VGA_CTRL, 0x0E);
    outb(VGA_DATA, (uint8_t)((pos >> 8) & 0xFF));
}

void vga_set_cursor(int row, int col)
{
    uint16_t pos = row * VGA_WIDTH + col;
    outb(VGA_CTRL, 0x0F);
    outb(VGA_DATA, (uint8_t)(pos & 0xFF));
    outb(VGA_CTRL, 0x0E);
    outb(VGA_DATA, (uint8_t)((pos >> 8) & 0xFF));
}

void vga_scroll(void)
{
    if (vga_row >= VGA_HEIGHT) {
        /* Move everything up one line */
        for (int i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH; i++) {
            vga_buffer[i] = vga_buffer[i + VGA_WIDTH];
        }
        /* Clear last line */
        for (int i = (VGA_HEIGHT - 1) * VGA_WIDTH; i < VGA_HEIGHT * VGA_WIDTH; i++) {
            vga_buffer[i] = vga_entry(' ', vga_color);
        }
        vga_row = VGA_HEIGHT - 1;
    }
}

void vga_putchar(char c)
{
    if (c == '\n') {
        vga_col = 0;
        vga_row++;
    } else if (c == '\r') {
        vga_col = 0;
    } else if (c == '\t') {
        vga_col = (vga_col + 8) & ~7;
    } else if (c == '\b') {
        if (vga_col > 0) {
            vga_col--;
            vga_buffer[vga_row * VGA_WIDTH + vga_col] = vga_entry(' ', vga_color);
        }
    } else {
        vga_buffer[vga_row * VGA_WIDTH + vga_col] = vga_entry(c, vga_color);
        vga_col++;
    }

    if (vga_col >= VGA_WIDTH) {
        vga_col = 0;
        vga_row++;
    }

    vga_scroll();
    vga_set_cursor(vga_row, vga_col);
}

void vga_puts(const char* str)
{
    while (*str) {
        vga_putchar(*str++);
    }
}
