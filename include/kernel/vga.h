/* ============================================================================
 * MagixOS - VGA Text Mode Driver
 * ============================================================================ */

#ifndef _KERNEL_VGA_H
#define _KERNEL_VGA_H

#include <kernel/types.h>

#define VGA_ADDRESS  0xB8000
#define VGA_WIDTH    80
#define VGA_HEIGHT   25
#define VGA_CTRL     0x3D4
#define VGA_DATA     0x3D5

#define VGA_COLOR_BLACK        0
#define VGA_COLOR_BLUE         1
#define VGA_COLOR_GREEN        2
#define VGA_COLOR_CYAN         3
#define VGA_COLOR_RED          4
#define VGA_COLOR_MAGENTA      5
#define VGA_COLOR_BROWN        6
#define VGA_COLOR_LIGHT_GREY   7
#define VGA_COLOR_DARK_GREY    8
#define VGA_COLOR_LIGHT_BLUE   9
#define VGA_COLOR_LIGHT_GREEN  10
#define VGA_COLOR_LIGHT_CYAN   11
#define VGA_COLOR_LIGHT_RED    12
#define VGA_COLOR_LIGHT_MAGENTA 13
#define VGA_COLOR_YELLOW       14
#define VGA_COLOR_WHITE        15

#define VGA_ENTRY_COLOR(fg, bg) ((fg) | (bg) << 4)
#define VGA_ENTRY(c, color)     ((uint16_t)(c) | (uint16_t)(color) << 8)

void vga_init(void);
void vga_clear(void);
void vga_putchar(char c);
void vga_puts(const char* str);
void vga_set_color(uint8_t fg, uint8_t bg);
void vga_set_cursor(int row, int col);
void vga_scroll(void);

#endif
