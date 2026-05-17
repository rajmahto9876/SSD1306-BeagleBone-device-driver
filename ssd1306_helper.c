/* Lib Includes */
#include <linux/string.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/delay.h>

#include "ssd1306_helper.h"
#include "fonts.h"

/* Enable or Disable DEBUG Prints */
//#define SSD1306_DBG

/* MACROS */
#define SWAP(x,y)     {short temp; temp = x; x = y; y = temp;}
#define pgm_read_byte(addr) (*(const unsigned char *)(addr))
#define pgm_read_word(addr) (*(const unsigned long *)(addr))
#define pgm_read_dword(addr) (*(const unsigned long *)(addr))
#define pgm_read_pointer(addr) ((void *)pgm_read_word(addr))

/* static Variables */
static unsigned char _rotation = 0,textsize = 0;
static short _width = SSD1306_LCDWIDTH;
static short _height = SSD1306_LCDHEIGHT;
static short cursor_x = 0, cursor_y = 0, textcolor = 0, textbgcolor = 0;
static unsigned char  _cp437 = false, wrap = true;

/* static struct objects */
static GFXfontPtr gfxFont;

/* Chunk Buffer */
static unsigned char chunk[17] = {0};

/* Memory buffer for displaying data on LCD - This is an Apple - Fruit */
static unsigned char screen[DISPLAY_BUFF_SIZE] ={0};

/* Static Functions */
static void transfer(void);
static void drawFastVLine(short x, short y,short h, short color);
static void writeFastVLine(short x, short y, short h, short color);
static void drawFastHLine(short x, short y,short w, short color);
static void writeFastHLine(short x, short y, short w, short color);
static short print(const unsigned char *buffer, short size);

// Standard ASCII 5x7 font
static const unsigned char ssd1306_font5x7[] = {
                                                0x00, 0x00, 0x00, 0x00, 0x00,
                                                0x3E, 0x5B, 0x4F, 0x5B, 0x3E,
                                                0x3E, 0x6B, 0x4F, 0x6B, 0x3E,
                                                0x1C, 0x3E, 0x7C, 0x3E, 0x1C,
                                                0x18, 0x3C, 0x7E, 0x3C, 0x18,
                                                0x1C, 0x57, 0x7D, 0x57, 0x1C,
                                                0x1C, 0x5E, 0x7F, 0x5E, 0x1C,
                                                0x00, 0x18, 0x3C, 0x18, 0x00,
                                                0xFF, 0xE7, 0xC3, 0xE7, 0xFF,
                                                0x00, 0x18, 0x24, 0x18, 0x00,
                                                0xFF, 0xE7, 0xDB, 0xE7, 0xFF,
                                                0x30, 0x48, 0x3A, 0x06, 0x0E,
                                                0x26, 0x29, 0x79, 0x29, 0x26,
                                                0x40, 0x7F, 0x05, 0x05, 0x07,
                                                0x40, 0x7F, 0x05, 0x25, 0x3F,
                                                0x5A, 0x3C, 0xE7, 0x3C, 0x5A,
                                                0x7F, 0x3E, 0x1C, 0x1C, 0x08,
                                                0x08, 0x1C, 0x1C, 0x3E, 0x7F,
                                                0x14, 0x22, 0x7F, 0x22, 0x14,
                                                0x5F, 0x5F, 0x00, 0x5F, 0x5F,
                                                0x06, 0x09, 0x7F, 0x01, 0x7F,
                                                0x00, 0x66, 0x89, 0x95, 0x6A,
                                                0x60, 0x60, 0x60, 0x60, 0x60,
                                                0x94, 0xA2, 0xFF, 0xA2, 0x94,
                                                0x08, 0x04, 0x7E, 0x04, 0x08,
                                                0x10, 0x20, 0x7E, 0x20, 0x10,
                                                0x08, 0x08, 0x2A, 0x1C, 0x08,
                                                0x08, 0x1C, 0x2A, 0x08, 0x08,
                                                0x1E, 0x10, 0x10, 0x10, 0x10,
                                                0x0C, 0x1E, 0x0C, 0x1E, 0x0C,
                                                0x30, 0x38, 0x3E, 0x38, 0x30,
                                                0x06, 0x0E, 0x3E, 0x0E, 0x06,
                                                0x00, 0x00, 0x00, 0x00, 0x00,
                                                0x00, 0x00, 0x5F, 0x00, 0x00,
                                                0x00, 0x07, 0x00, 0x07, 0x00,
                                                0x14, 0x7F, 0x14, 0x7F, 0x14,
                                                0x24, 0x2A, 0x7F, 0x2A, 0x12,
                                                0x23, 0x13, 0x08, 0x64, 0x62,
                                                0x36, 0x49, 0x56, 0x20, 0x50,
                                                0x00, 0x08, 0x07, 0x03, 0x00,
                                                0x00, 0x1C, 0x22, 0x41, 0x00,
                                                0x00, 0x41, 0x22, 0x1C, 0x00,
                                                0x2A, 0x1C, 0x7F, 0x1C, 0x2A,
                                                0x08, 0x08, 0x3E, 0x08, 0x08,
                                                0x00, 0x80, 0x70, 0x30, 0x00,
                                                0x08, 0x08, 0x08, 0x08, 0x08,
                                                0x00, 0x00, 0x60, 0x60, 0x00,
                                                0x20, 0x10, 0x08, 0x04, 0x02,
                                                0x3E, 0x51, 0x49, 0x45, 0x3E,
                                                0x00, 0x42, 0x7F, 0x40, 0x00,
                                                0x72, 0x49, 0x49, 0x49, 0x46,
                                                0x21, 0x41, 0x49, 0x4D, 0x33,
                                                0x18, 0x14, 0x12, 0x7F, 0x10,
                                                0x27, 0x45, 0x45, 0x45, 0x39,
                                                0x3C, 0x4A, 0x49, 0x49, 0x31,
                                                0x41, 0x21, 0x11, 0x09, 0x07,
                                                0x36, 0x49, 0x49, 0x49, 0x36,
                                                0x46, 0x49, 0x49, 0x29, 0x1E,
                                                0x00, 0x00, 0x14, 0x00, 0x00,
                                                0x00, 0x40, 0x34, 0x00, 0x00,
                                                0x00, 0x08, 0x14, 0x22, 0x41,
                                                0x14, 0x14, 0x14, 0x14, 0x14,
                                                0x00, 0x41, 0x22, 0x14, 0x08,
                                                0x02, 0x01, 0x59, 0x09, 0x06,
                                                0x3E, 0x41, 0x5D, 0x59, 0x4E,
                                                0x7C, 0x12, 0x11, 0x12, 0x7C,
                                                0x7F, 0x49, 0x49, 0x49, 0x36,
                                                0x3E, 0x41, 0x41, 0x41, 0x22,
                                                0x7F, 0x41, 0x41, 0x41, 0x3E,
                                                0x7F, 0x49, 0x49, 0x49, 0x41,
                                                0x7F, 0x09, 0x09, 0x09, 0x01,
                                                0x3E, 0x41, 0x41, 0x51, 0x73,
                                                0x7F, 0x08, 0x08, 0x08, 0x7F,
                                                0x00, 0x41, 0x7F, 0x41, 0x00,
                                                0x20, 0x40, 0x41, 0x3F, 0x01,
                                                0x7F, 0x08, 0x14, 0x22, 0x41,
                                                0x7F, 0x40, 0x40, 0x40, 0x40,
                                                0x7F, 0x02, 0x1C, 0x02, 0x7F,
                                                0x7F, 0x04, 0x08, 0x10, 0x7F,
                                                0x3E, 0x41, 0x41, 0x41, 0x3E,
                                                0x7F, 0x09, 0x09, 0x09, 0x06,
                                                0x3E, 0x41, 0x51, 0x21, 0x5E,
                                                0x7F, 0x09, 0x19, 0x29, 0x46,
                                                0x26, 0x49, 0x49, 0x49, 0x32,
                                                0x03, 0x01, 0x7F, 0x01, 0x03,
                                                0x3F, 0x40, 0x40, 0x40, 0x3F,
                                                0x1F, 0x20, 0x40, 0x20, 0x1F,
                                                0x3F, 0x40, 0x38, 0x40, 0x3F,
                                                0x63, 0x14, 0x08, 0x14, 0x63,
                                                0x03, 0x04, 0x78, 0x04, 0x03,
                                                0x61, 0x59, 0x49, 0x4D, 0x43,
                                                0x00, 0x7F, 0x41, 0x41, 0x41,
                                                0x02, 0x04, 0x08, 0x10, 0x20,
                                                0x00, 0x41, 0x41, 0x41, 0x7F,
                                                0x04, 0x02, 0x01, 0x02, 0x04,
                                                0x40, 0x40, 0x40, 0x40, 0x40,
                                                0x00, 0x03, 0x07, 0x08, 0x00,
                                                0x20, 0x54, 0x54, 0x78, 0x40,
                                                0x7F, 0x28, 0x44, 0x44, 0x38,
                                                0x38, 0x44, 0x44, 0x44, 0x28,
                                                0x38, 0x44, 0x44, 0x28, 0x7F,
                                                0x38, 0x54, 0x54, 0x54, 0x18,
                                                0x00, 0x08, 0x7E, 0x09, 0x02,
                                                0x18, 0xA4, 0xA4, 0x9C, 0x78,
                                                0x7F, 0x08, 0x04, 0x04, 0x78,
                                                0x00, 0x44, 0x7D, 0x40, 0x00,
                                                0x20, 0x40, 0x40, 0x3D, 0x00,
                                                0x7F, 0x10, 0x28, 0x44, 0x00,
                                                0x00, 0x41, 0x7F, 0x40, 0x00,
                                                0x7C, 0x04, 0x78, 0x04, 0x78,
                                                0x7C, 0x08, 0x04, 0x04, 0x78,
                                                0x38, 0x44, 0x44, 0x44, 0x38,
                                                0xFC, 0x18, 0x24, 0x24, 0x18,
                                                0x18, 0x24, 0x24, 0x18, 0xFC,
                                                0x7C, 0x08, 0x04, 0x04, 0x08,
                                                0x48, 0x54, 0x54, 0x54, 0x24,
                                                0x04, 0x04, 0x3F, 0x44, 0x24,
                                                0x3C, 0x40, 0x40, 0x20, 0x7C,
                                                0x1C, 0x20, 0x40, 0x20, 0x1C,
                                                0x3C, 0x40, 0x30, 0x40, 0x3C,
                                                0x44, 0x28, 0x10, 0x28, 0x44,
                                                0x4C, 0x90, 0x90, 0x90, 0x7C,
                                                0x44, 0x64, 0x54, 0x4C, 0x44,
                                                0x00, 0x08, 0x36, 0x41, 0x00,
                                                0x00, 0x00, 0x77, 0x00, 0x00,
                                                0x00, 0x41, 0x36, 0x08, 0x00,
                                                0x02, 0x01, 0x02, 0x04, 0x02,
                                                0x3C, 0x26, 0x23, 0x26, 0x3C,
                                                0x1E, 0xA1, 0xA1, 0x61, 0x12,
                                                0x3A, 0x40, 0x40, 0x20, 0x7A,
                                                0x38, 0x54, 0x54, 0x55, 0x59,
                                                0x21, 0x55, 0x55, 0x79, 0x41,
                                                0x22, 0x54, 0x54, 0x78, 0x42, // a-umlaut
                                                0x21, 0x55, 0x54, 0x78, 0x40,
                                                0x20, 0x54, 0x55, 0x79, 0x40,
                                                0x0C, 0x1E, 0x52, 0x72, 0x12,
                                                0x39, 0x55, 0x55, 0x55, 0x59,
                                                0x39, 0x54, 0x54, 0x54, 0x59,
                                                0x39, 0x55, 0x54, 0x54, 0x58,
                                                0x00, 0x00, 0x45, 0x7C, 0x41,
                                                0x00, 0x02, 0x45, 0x7D, 0x42,
                                                0x00, 0x01, 0x45, 0x7C, 0x40,
                                                0x7D, 0x12, 0x11, 0x12, 0x7D, // A-umlaut
                                                0xF0, 0x28, 0x25, 0x28, 0xF0,
                                                0x7C, 0x54, 0x55, 0x45, 0x00,
                                                0x20, 0x54, 0x54, 0x7C, 0x54,
                                                0x7C, 0x0A, 0x09, 0x7F, 0x49,
                                                0x32, 0x49, 0x49, 0x49, 0x32,
                                                0x3A, 0x44, 0x44, 0x44, 0x3A, // o-umlaut
                                                0x32, 0x4A, 0x48, 0x48, 0x30,
                                                0x3A, 0x41, 0x41, 0x21, 0x7A,
                                                0x3A, 0x42, 0x40, 0x20, 0x78,
                                                0x00, 0x9D, 0xA0, 0xA0, 0x7D,
                                                0x3D, 0x42, 0x42, 0x42, 0x3D, // O-umlaut
                                                0x3D, 0x40, 0x40, 0x40, 0x3D,
                                                0x3C, 0x24, 0xFF, 0x24, 0x24,
                                                0x48, 0x7E, 0x49, 0x43, 0x66,
                                                0x2B, 0x2F, 0xFC, 0x2F, 0x2B,
                                                0xFF, 0x09, 0x29, 0xF6, 0x20,
                                                0xC0, 0x88, 0x7E, 0x09, 0x03,
                                                0x20, 0x54, 0x54, 0x79, 0x41,
                                                0x00, 0x00, 0x44, 0x7D, 0x41,
                                                0x30, 0x48, 0x48, 0x4A, 0x32,
                                                0x38, 0x40, 0x40, 0x22, 0x7A,
                                                0x00, 0x7A, 0x0A, 0x0A, 0x72,
                                                0x7D, 0x0D, 0x19, 0x31, 0x7D,
                                                0x26, 0x29, 0x29, 0x2F, 0x28,
                                                0x26, 0x29, 0x29, 0x29, 0x26,
                                                0x30, 0x48, 0x4D, 0x40, 0x20,
                                                0x38, 0x08, 0x08, 0x08, 0x08,
                                                0x08, 0x08, 0x08, 0x08, 0x38,
                                                0x2F, 0x10, 0xC8, 0xAC, 0xBA,
                                                0x2F, 0x10, 0x28, 0x34, 0xFA,
                                                0x00, 0x00, 0x7B, 0x00, 0x00,
                                                0x08, 0x14, 0x2A, 0x14, 0x22,
                                                0x22, 0x14, 0x2A, 0x14, 0x08,
                                                0x55, 0x00, 0x55, 0x00, 0x55, // #176 (25% block) missing in old code
                                                0xAA, 0x55, 0xAA, 0x55, 0xAA, // 50% block
                                                0xFF, 0x55, 0xFF, 0x55, 0xFF, // 75% block
                                                0x00, 0x00, 0x00, 0xFF, 0x00,
                                                0x10, 0x10, 0x10, 0xFF, 0x00,
                                                0x14, 0x14, 0x14, 0xFF, 0x00,
                                                0x10, 0x10, 0xFF, 0x00, 0xFF,
                                                0x10, 0x10, 0xF0, 0x10, 0xF0,
                                                0x14, 0x14, 0x14, 0xFC, 0x00,
                                                0x14, 0x14, 0xF7, 0x00, 0xFF,
                                                0x00, 0x00, 0xFF, 0x00, 0xFF,
                                                0x14, 0x14, 0xF4, 0x04, 0xFC,
                                                0x14, 0x14, 0x17, 0x10, 0x1F,
                                                0x10, 0x10, 0x1F, 0x10, 0x1F,
                                                0x14, 0x14, 0x14, 0x1F, 0x00,
                                                0x10, 0x10, 0x10, 0xF0, 0x00,
                                                0x00, 0x00, 0x00, 0x1F, 0x10,
                                                0x10, 0x10, 0x10, 0x1F, 0x10,
                                                0x10, 0x10, 0x10, 0xF0, 0x10,
                                                0x00, 0x00, 0x00, 0xFF, 0x10,
                                                0x10, 0x10, 0x10, 0x10, 0x10,
                                                0x10, 0x10, 0x10, 0xFF, 0x10,
                                                0x00, 0x00, 0x00, 0xFF, 0x14,
                                                0x00, 0x00, 0xFF, 0x00, 0xFF,
                                                0x00, 0x00, 0x1F, 0x10, 0x17,
                                                0x00, 0x00, 0xFC, 0x04, 0xF4,
                                                0x14, 0x14, 0x17, 0x10, 0x17,
                                                0x14, 0x14, 0xF4, 0x04, 0xF4,
                                                0x00, 0x00, 0xFF, 0x00, 0xF7,
                                                0x14, 0x14, 0x14, 0x14, 0x14,
                                                0x14, 0x14, 0xF7, 0x00, 0xF7,
                                                0x14, 0x14, 0x14, 0x17, 0x14,
                                                0x10, 0x10, 0x1F, 0x10, 0x1F,
                                                0x14, 0x14, 0x14, 0xF4, 0x14,
                                                0x10, 0x10, 0xF0, 0x10, 0xF0,
                                                0x00, 0x00, 0x1F, 0x10, 0x1F,
                                                0x00, 0x00, 0x00, 0x1F, 0x14,
                                                0x00, 0x00, 0x00, 0xFC, 0x14,
                                                0x00, 0x00, 0xF0, 0x10, 0xF0,
                                                0x10, 0x10, 0xFF, 0x10, 0xFF,
                                                0x14, 0x14, 0x14, 0xFF, 0x14,
                                                0x10, 0x10, 0x10, 0x1F, 0x00,
                                                0x00, 0x00, 0x00, 0xF0, 0x10,
                                                0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
                                                0xFF, 0xFF, 0xFF, 0x00, 0x00,
                                                0x00, 0x00, 0x00, 0xFF, 0xFF,
                                                0x0F, 0x0F, 0x0F, 0x0F, 0x0F,
                                                0x38, 0x44, 0x44, 0x38, 0x44,
                                                0xFC, 0x4A, 0x4A, 0x4A, 0x34, // sharp-s or beta
                                                0x7E, 0x02, 0x02, 0x06, 0x06,
                                                0x02, 0x7E, 0x02, 0x7E, 0x02,
                                                0x63, 0x55, 0x49, 0x41, 0x63,
                                                0x38, 0x44, 0x44, 0x3C, 0x04,
                                                0x40, 0x7E, 0x20, 0x1E, 0x20,
                                                0x06, 0x02, 0x7E, 0x02, 0x02,
                                                0x99, 0xA5, 0xE7, 0xA5, 0x99,
                                                0x1C, 0x2A, 0x49, 0x2A, 0x1C,
                                                0x4C, 0x72, 0x01, 0x72, 0x4C,
                                                0x30, 0x4A, 0x4D, 0x4D, 0x30,
                                                0x30, 0x48, 0x78, 0x48, 0x30,
                                                0xBC, 0x62, 0x5A, 0x46, 0x3D,
                                                0x3E, 0x49, 0x49, 0x49, 0x00,
                                                0x7E, 0x01, 0x01, 0x01, 0x7E,
                                                0x2A, 0x2A, 0x2A, 0x2A, 0x2A,
                                                0x44, 0x44, 0x5F, 0x44, 0x44,
                                                0x40, 0x51, 0x4A, 0x44, 0x40,
                                                0x40, 0x44, 0x4A, 0x51, 0x40,
                                                0x00, 0x00, 0xFF, 0x01, 0x03,
                                                0xE0, 0x80, 0xFF, 0x00, 0x00,
                                                0x08, 0x08, 0x6B, 0x6B, 0x08,
                                                0x36, 0x12, 0x36, 0x24, 0x36,
                                                0x06, 0x0F, 0x09, 0x0F, 0x06,
                                                0x00, 0x00, 0x18, 0x18, 0x00,
                                                0x00, 0x00, 0x10, 0x10, 0x00,
                                                0x30, 0x40, 0xFF, 0x01, 0x01,
                                                0x00, 0x1F, 0x01, 0x01, 0x1E,
                                                0x00, 0x19, 0x1D, 0x17, 0x12,
                                                0x00, 0x3C, 0x3C, 0x3C, 0x3C,
                                                0x00, 0x00, 0x00, 0x00, 0x00  // #255 NBSP
};

// 'NIT_WARANGLA_LOGO_OLED', 64x64px
const uint8_t college_logo[]  =
{
    /
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
    0xff, 0xff, 0xf3, 0xff, 0xff, 0xcf, 0xff, 0xff, 0xff, 0xff, 0xec, 0xff, 0xff, 0xb7, 0xff, 0xff, 
    0xff, 0xff, 0xef, 0x3f, 0xfc, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xdf, 0xcf, 0xf3, 0xfb, 0xff, 0xff, 
    0xff, 0xff, 0xbf, 0xfc, 0x3f, 0xfd, 0xff, 0xff, 0xff, 0xff, 0x7f, 0xff, 0xff, 0xfe, 0xff, 0xff, 
    0xff, 0xfe, 0xff, 0xff, 0xff, 0xff, 0x7f, 0xff, 0xff, 0xfd, 0xff, 0xf3, 0xef, 0xff, 0xbf, 0xff, 
    0xff, 0xf7, 0xff, 0xbf, 0xfb, 0xff, 0xef, 0xff, 0xff, 0x9f, 0xfe, 0xff, 0xf3, 0xff, 0xf9, 0xff, 
    0xff, 0xbf, 0xfc, 0x7f, 0xff, 0x7f, 0xfd, 0xff, 0xff, 0xff, 0xf8, 0xfe, 0xfe, 0xff, 0xff, 0xff, 
    0xff, 0xdf, 0xe7, 0xf0, 0x0f, 0x0f, 0xfb, 0xff, 0xff, 0xef, 0xe7, 0xe7, 0x0f, 0xdf, 0xf7, 0xff, 
    0xff, 0xff, 0xff, 0xec, 0xcf, 0xff, 0xef, 0xff, 0xff, 0xf7, 0xff, 0xc8, 0xe7, 0xff, 0xef, 0xff, 
    0xff, 0xf7, 0xff, 0xc0, 0x0f, 0xff, 0xef, 0xff, 0xff, 0xff, 0xff, 0xdf, 0xaf, 0xff, 0xff, 0xff, 
    0xff, 0xff, 0xff, 0xcf, 0xef, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xef, 0xcf, 0xff, 0xff, 0xff, 
    0xff, 0xff, 0xff, 0xe1, 0x3f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xf0, 0xbf, 0xff, 0xff, 0xff, 
    0xff, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xef, 0xff, 0xff, 0xf7, 0xff, 0xff, 0xff, 0xfd, 0xef, 0xff, 
    0xff, 0xff, 0xff, 0xff, 0xfd, 0xf9, 0xef, 0xff, 0xff, 0xff, 0xb7, 0x00, 0x00, 0xff, 0xff, 0xff, 
    0xff, 0xef, 0x7a, 0x00, 0x00, 0x9f, 0xf7, 0xff, 0xff, 0xef, 0xf8, 0x03, 0xe0, 0x3f, 0xf7, 0xff, 
    0xff, 0xfe, 0x7a, 0x00, 0x00, 0xbe, 0xf7, 0xff, 0xff, 0xde, 0xfb, 0xdf, 0xfe, 0xbe, 0x7b, 0xff, 
    0xff, 0xde, 0xff, 0xdf, 0xff, 0xfe, 0x7b, 0xff, 0xff, 0xff, 0xfd, 0xff, 0xff, 0x7e, 0x7f, 0xff, 
    0xff, 0xbe, 0xfd, 0xff, 0xff, 0x7e, 0xfd, 0xff, 0xff, 0xbf, 0xfe, 0x5f, 0xf6, 0xff, 0xfd, 0xff, 
    0xff, 0xff, 0xfe, 0x5f, 0xf6, 0xfe, 0xfd, 0xff, 0xff, 0x7f, 0xfe, 0x5f, 0xf6, 0xff, 0xff, 0xff, 
    0xff, 0x7f, 0x7e, 0xdf, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f, 0x3f, 0xff, 0xff, 0xff, 0xff, 0xff, 
    0xff, 0x7f, 0xbf, 0xff, 0xff, 0xfd, 0xff, 0xff, 0xff, 0x7f, 0xbf, 0xff, 0xff, 0xf9, 0xff, 0xff, 
    0xff, 0x7f, 0xff, 0xff, 0xff, 0xf9, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfb, 0xff, 0xff, 
    0xff, 0xbf, 0xff, 0xff, 0xff, 0xff, 0xfd, 0xff, 0xff, 0xbf, 0xff, 0x06, 0xc1, 0xff, 0xff, 0xff, 
    0xff, 0xdf, 0xff, 0xff, 0xff, 0xff, 0xfb, 0xff, 0xff, 0xdf, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
    0xff, 0xef, 0xff, 0xff, 0xff, 0xff, 0xf7, 0xff, 0xff, 0xf7, 0xfe, 0x00, 0x00, 0xff, 0xef, 0xff, 
    0xff, 0xfb, 0xff, 0xed, 0x52, 0x7f, 0xdf, 0xff, 0xff, 0xfd, 0xff, 0xff, 0xff, 0xff, 0xbf, 0xff, 
    0xff, 0xfe, 0x7f, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xff, 0x8f, 0xff, 0xff, 0xfb, 0xff, 0xff, 
    0xff, 0xff, 0xf3, 0xff, 0xff, 0x9f, 0xff, 0xff, 0xff, 0xff, 0xff, 0x1f, 0xf9, 0xff, 0xff, 0xff, 
    0xff, 0xff, 0xff, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfd, 0xbf, 0xff, 0xff, 0xff, 
    0xff, 0xff, 0xff, 0xfe, 0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
};


/****************************************************************
 * Function Name : drawPixel
 * Description   : Draw a pixel
 * Returns       : -1 on error and 0 on success
 * Params        : @x: X - Co-ordinate
 *                 @y: Y - Co-ordinate
 *                 @color: Color
 ****************************************************************/
signed char drawPixel(short x, short y, short color)
{
    /* Return if co-ordinates are out of display dimension's range */
    if ((x < 0) || (x >= _width) || (y < 0) || (y >= _height))
        return -1;
    switch(_rotation)
    {
    case 1:
        SWAP(x,y);
        x = _width - x - 1;
        break;
    case 2:
        x = _width - x - 1;
        y = _height - y - 1;
        break;
    case 3:
        SWAP(x,y);
        y = _height - y - 1;
        break;
    }

    /* x is the column */
    switch(color)
    {
    case WHITE:   screen[x+ (y/8)*SSD1306_LCDWIDTH] |=  (1 << (y&7)); break;
    case BLACK:   screen[x+ (y/8)*SSD1306_LCDWIDTH] &= ~(1 << (y&7)); break;
    case INVERSE: screen[x+ (y/8)*SSD1306_LCDWIDTH] ^=  (1 << (y&7)); break;
    }
    return 0;
}

/****************************************************************
 * Function Name : writeLine
 * Description   : Bresenham's algorithm
 * Returns       : NONE
 * Params        : @x0: X0 Co-ordinate
 *                 @y0: Y0 Co-ordinate
 *                 @x1: X1 Co-ordinate
 *                 @y1: Y1 Co-ordinate
 *                 @color: Pixel color
 ****************************************************************/
void writeLine(short x0, short y0, short x1, short y1, short color)
{
    short steep = 0, dx = 0, dy = 0, err = 0, ystep = 0;
    steep = abs(y1 - y0) > abs(x1 - x0);
    if (steep)
    {
        SWAP(x0, y0);
        SWAP(x1, y1);
    }

    if (x0 > x1)
    {
        SWAP(x0, x1);
        SWAP(y0, y1);
    }
    dx = x1 - x0;
    dy = abs(y1 - y0);

    err = dx / 2;

    if (y0 < y1)
    {
        ystep = 1;
    } else
    {
        ystep = -1;
    }

    for (; x0<=x1; x0++)
    {
        if (steep)
        {
            drawPixel(y0, x0, color);
        } else
        {
            drawPixel(x0, y0, color);
        }
        err -= dy;
        if (err < 0)
        {
            y0 += ystep;
            err += dx;
        }
    }
}

/* (x,y) is topmost point; if unsure, calling function
should sort endpoints or call writeLine() instead */
void drawFastVLine(short x, short y,short h, short color)
{
    writeLine(x, y, x, y+h-1, color);
}

/* (x,y) is topmost point; if unsure, calling function
should sort endpoints or call writeLine() instead */
void writeFastVLine(short x, short y, short h, short color)
{
    drawFastVLine(x, y, h, color);
}

/* (x,y) is leftmost point; if unsure, calling function
 should sort endpoints or call writeLine() instead */
void drawFastHLine(short x, short y,short w, short color)
{
    writeLine(x, y, x+w-1, y, color);
}

// (x,y) is leftmost point; if unsure, calling function
// should sort endpoints or call writeLine() instead
void writeFastHLine(short x, short y, short w, short color)
{
    drawFastHLine(x, y, w, color);
}

/****************************************************************
 * Function Name : clearDisplay
 * Description   : Clear the display memory buffer
 * Returns       : NONE.
 * Params        : NONE.
 ****************************************************************/
void clearDisplay(void)
{
    memset(screen, 0x00, DISPLAY_BUFF_SIZE);
}

/****************************************************************
 * Function Name : display_Init_seq
 * Description   : Performs SSD1306 OLED Initialization Sequence
 * Returns       : NONE.
 * Params        : NONE.
 ****************************************************************/
void display_Init_seq(void)
{
    /* Add the reset code, If needed */

    /* Send display OFF command */
    if(ssd_write_cmd( SSD1306_DISPLAY_OFF) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display OFF Command Passed\r\n");
#endif
    }

    /* Set display clock frequency */
    if(ssd_write_cmd( SSD1306_SET_DISP_CLK) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display CLK Command Passed\r\n");
#endif
    }

    /* Send display CLK command parameter */
    if(ssd_write_cmd( SSD1306_DISPCLK_DIV) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display CLK Command Parameter Passed\r\n");
#endif
    }

    /* Set display multiplex */
    if(ssd_write_cmd( SSD1306_SET_MULTIPLEX) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display MULT Command Passed\r\n");
#endif
    }

    /* Send display MULT command parameter */
    if(ssd_write_cmd( SSD1306_MULT_DAT) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display MULT Command Parameter Passed\r\n");
#endif
    }

    /* Set display OFFSET */
    if(ssd_write_cmd( SSD1306_SET_DISP_OFFSET) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display OFFSET Command Passed\r\n");
#endif
    }

    /* Send display OFFSET command parameter */
    if(ssd_write_cmd( SSD1306_DISP_OFFSET_VAL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display OFFSET Command Parameter Passed\r\n");
#endif
    }

    /* Set display START LINE - Check this command if something weird happens */
    if(ssd_write_cmd( SSD1306_SET_DISP_START_LINE) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display START LINE Command Passed\r\n");
#endif
    }

    /* Enable CHARGEPUMP*/
    if(ssd_write_cmd( SSD1306_CONFIG_CHARGE_PUMP) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display CHARGEPUMP Command Passed\r\n");
#endif
    }

    /* Send display CHARGEPUMP command parameter */
    if(ssd_write_cmd( SSD1306_CHARGE_PUMP_EN) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display CHARGEPUMP Command Parameter Passed\r\n");
#endif
    }

    /* Set display MEMORYMODE */
    if(ssd_write_cmd( SSD1306_SET_MEM_ADDR_MODE) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display MEMORYMODE Command Passed\r\n");
#endif
    }

    /* Send display HORIZONTAL MEMORY ADDR MODE command parameter */
    if(ssd_write_cmd( SSD1306_HOR_MM) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display HORIZONTAL MEMORY ADDR MODE Command Parameter Passed\r\n");
#endif
    }

    /* Set display SEG_REMAP */
    if(ssd_write_cmd( SSD1306_SEG_REMAP) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display SEG_REMAP Command Passed\r\n");
#endif
    }

    /* Set display DIR */
    if(ssd_write_cmd( SSD1306_SET_COMSCANDEC) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display DIR Command Passed\r\n");
#endif
    }

    /* Set display COM */
    if(ssd_write_cmd( SSD1306_SET_COMPINS) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display COM Command Passed\r\n");
#endif
    }

    /* Send display COM command parameter */
    if(ssd_write_cmd( SSD1306_CONFIG_COM_PINS) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display COM Command Parameter Passed\r\n");
#endif
    }

    /* Set display CONTRAST */
    if(ssd_write_cmd( SSD1306_SET_CONTRAST) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display CONTRAST Command Passed\r\n");
#endif
    }

    /* Send display CONTRAST command parameter */
    if(ssd_write_cmd( SSD1306_CONTRAST_VAL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display CONTRAST Command Parameter Passed\r\n");
#endif
    }

    /* Set display PRECHARGE */
    if(ssd_write_cmd( SSD1306_SET_PRECHARGE) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display PRECHARGE Command Passed\r\n");
#endif
    }
    /* Send display PRECHARGE command parameter */
    if(ssd_write_cmd( SSD1306_PRECHARGE_VAL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display PRECHARGE Command Parameter Passed\r\n");
#endif
    }

    /* Set display VCOMH */
    if(ssd_write_cmd( SSD1306_SET_VCOMDETECT) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display VCOMH Command Passed\r\n");
#endif
    }

    /* Send display VCOMH command parameter */
    if(ssd_write_cmd( SSD1306_VCOMH_VAL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display VCOMH Command Parameter Passed\r\n");
#endif
    }

    /* Set display ALL-ON */
    if(ssd_write_cmd( SSD1306_DISPLAYALLON_RESUME) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display ALL-ON Command Passed\r\n");
#endif
    }

    /* Set display to NORMAL-DISPLAY */
    if(ssd_write_cmd( SSD1306_NORMAL_DISPLAY) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display NORMAL-DISPLAY Command Passed\r\n");
#endif
    }

    /* Set display to DEACTIVATE_SCROLL */
    if(ssd_write_cmd( SSD1306_DEACTIVATE_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display DEACTIVATE_SCROLL Command Passed\r\n");
#endif
    }

    /* Set display to TURN-ON */
    if(ssd_write_cmd( SSD1306_DISPLAYON) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display TURN-ON Command Passed\r\n");
#endif
    }
}

/****************************************************************
 * Function Name : transfer
 * Description   : Transfer the frame buffer onto the display
 * Returns       : NONE.
 * Params        : NONE.
 ****************************************************************/
void transfer(void)
{
    short loop_1 = 0, loop_2 = 0;
    short index = 0x00;
    for (loop_1 = 0; loop_1 < 1024; loop_1++)
    {
        chunk[0] = 0x40;
        for(loop_2 = 1; loop_2 < 17; loop_2++)
            chunk[loop_2] = screen[index++];
        if(ssd1306_write_data_multi(chunk, 17) == 2)
        {
#ifdef SSD1306_DBG
            pr_info("Chunk written to RAM - Completed\r\n");
#endif
        }
        else
        {
#ifdef SSD1306_DBG
            pr_info("Chunk written to RAM - Failed\r\n");
#endif  
        }

        memset(chunk,0x00,17);
        if(index == 1024)
            break;
    }
}


/****************************************************************
 * Function Name : Display
 * Description   : 1. Resets the column and page addresses.
 *                 2. Displays the contents of the memory buffer.
 * Returns       : NONE.
 * Params        : NONE.
 * Note          : Each new form can be preceded by a clearDisplay.
 ****************************************************************/
void Display(void)
{
    Init_Col_PG_addrs(SSD1306_COL_START_ADDR,SSD1306_COL_END_ADDR,
                      SSD1306_PG_START_ADDR,SSD1306_PG_END_ADDR);
    transfer();
}

/****************************************************************
 * Function Name : Init_Col_PG_addrs
 * Description   : Sets the column and page, start and
 *                 end addresses.
 * Returns       : NONE.
 * Params        : @col_start_addr: Column start address
 *                 @col_end_addr: Column end address
 *                 @pg_start_addr: Page start address
 *                 @pg_end_addr: Page end address
 ****************************************************************/
void Init_Col_PG_addrs(unsigned char col_start_addr, unsigned char col_end_addr,
                       unsigned char pg_start_addr, unsigned char pg_end_addr)
{
    /* Send COLMN address setting command  */
    if(ssd_write_cmd( SSD1306_SET_COL_ADDR) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display COLMN Command Passed\r\n");
#endif
    }

    /* Set COLMN start address */
    if(ssd_write_cmd( col_start_addr) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display COLMN Start Address param Passed\r\n");
#endif
    }

    /* Set COLMN end address */
    if(ssd_write_cmd( col_end_addr) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display COLMN End Address param Passed\r\n");
#endif
    }

    /* Send PAGE address setting command  */
    if(ssd_write_cmd( SSD1306_PAGEADDR) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display PAGE Command Passed\r\n");
#endif
    }

    /* Set PAGE start address */
    if(ssd_write_cmd( pg_start_addr) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display PAGE Start Address param Passed\r\n");
#endif
    }

    /* Set PAGE end address */
    if(ssd_write_cmd( pg_end_addr) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display PAGE End Address param Passed\r\n");
#endif
    }
}

/****************************************************************
 * Function Name : setRotation
 * Description   : Set the display rotation
 * Returns       : NONE.
 * Params        : @x: Display rotation parameter
 ****************************************************************/
void setRotation(unsigned char x)
{
    _rotation = x & 3;
    switch(_rotation)
    {
    case 0:
    case 2:
        _width = SSD1306_LCDWIDTH;
        _height = SSD1306_LCDHEIGHT;
        break;
    case 1:
    case 3:
        _width = SSD1306_LCDHEIGHT;
        _height = SSD1306_LCDWIDTH;
        break;
    }
}

/****************************************************************
 * Function Name : startscrollright
 * Description   : Activate a right handed scroll for rows start
 *                 through stop
 * Returns       : NONE.
 * Params        : @start: Start location
 *                 @stop: Stop location
 * HINT.         : the display is 16 rows tall. To scroll the whole
 *                 display, run: display.scrollright(0x00, 0x0F)
 ****************************************************************/
void startscrollright(unsigned char start, unsigned char stop)
{
    /* Send SCROLL horizontal right command  */
    if(ssd_write_cmd( SSD1306_RIGHT_HORIZONTAL_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display HORIZONTAL SCROLL RIGHT Command Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_1 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( start) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_2 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_3 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( stop) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_4 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_5 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0xFF) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_6 Passed\r\n");
#endif
    }

    /* Send SCROLL Activate command  */
    if(ssd_write_cmd( SSD1306_ACTIVATE_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("SCROLL Activate Command Passed\r\n");
#endif
    }
}

/****************************************************************
 * Function Name : startscrollleft
 * Description   : Activate a left handed scroll for rows start
 *                 through stop
 * Returns       : NONE.
 * Params        : @start: Start location
 *                 @stop: Stop location
 * HINT.         : the display is 16 rows tall. To scroll the whole
 *                 display, run: display.scrollright(0x00, 0x0F)
 ****************************************************************/
void startscrollleft(unsigned char start, unsigned char stop)
{
    /* Send SCROLL horizontal left command  */
    if(ssd_write_cmd( SSD1306_LEFT_HORIZONTAL_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display HORIZONTAL SCROLL LEFT Command Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_1 Passed\r\n");
#endif
    }

    if(ssd_write_cmd(start) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_2 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_3 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( stop) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_4 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_5 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0xFF) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("HORI_SR Param_6 Passed\r\n");
#endif 
    }

    /* Send SCROLL Activate command  */
    if(ssd_write_cmd( SSD1306_ACTIVATE_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("SCROLL Activate Command Passed\r\n");
#endif
    }

}

/****************************************************************
 * Function Name : startscrolldiagright
 * Description   : Activate a diagonal scroll for rows start
 *                 through stop
 * Returns       : NONE.
 * Params        : @start: Start location
 *                 @stop: Stop location
 * HINT.         : the display is 16 rows tall. To scroll the whole
 *                 display, run: display.scrollright(0x00, 0x0F)
 ****************************************************************/
void startscrolldiagright(unsigned char start, unsigned char stop)
{
    /* Send SCROLL diagonal right command  */
    if(ssd_write_cmd( SSD1306_SET_VERTICAL_SCROLL_AREA) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display DIAGONAL SCROLL RIGHT Command Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_1 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( SSD1306_LCDHEIGHT) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_2 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( SSD1306_VERTICAL_AND_RIGHT_HORIZONTAL_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Cmd Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_3 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( start) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_4 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_5 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( stop) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_6 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x01) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_5 Passed\r\n");
#endif
    }

    /* Send SCROLL Activate command  */
    if(ssd_write_cmd( SSD1306_ACTIVATE_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("SCROLL Activate Command Passed\r\n");
#endif
    }
}

/****************************************************************
 * Function Name : startscrolldiagleft
 * Description   : Activate a diagonal scroll for rows start
 *                 through stop
 * Returns       : NONE.
 * Params        : @start: Start location
 *                 @stop: Stop location
 * HINT.         : the display is 16 rows tall. To scroll the whole
 *                 display, run: display.scrollright(0x00, 0x0F)
 ****************************************************************/
void startscrolldiagleft(unsigned char start, unsigned char stop)
{
    /* Send SCROLL diagonal right command  */
    if(ssd_write_cmd( SSD1306_SET_VERTICAL_SCROLL_AREA) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Display DIAGONAL SCROLL RIGHT Command Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_1 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( SSD1306_LCDHEIGHT) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_2 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( SSD1306_VERTICAL_AND_LEFT_HORIZONTAL_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("Cmd Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_3 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( start) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_4 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x00) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_5 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( stop) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_6 Passed\r\n");
#endif
    }

    if(ssd_write_cmd( 0x01) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("DIAG_SR Param_5 Passed\r\n");
#endif
    }

    /* Send SCROLL Activate command  */
    if(ssd_write_cmd( SSD1306_ACTIVATE_SCROLL) == I2C_TWO_BYTES)
    {
#ifdef SSD1306_DBG
        pr_info("SCROLL Activate Command Passed\r\n");
#endif
    }

}

/****************************************************************
 * Function Name : stopscroll
 * Description   : Stop scrolling
 * Returns       : NONE.
 * Params        : NONE.
 ****************************************************************/
void stopscroll(void)
{
    if(ssd_write_cmd( SSD1306_DEACTIVATE_SCROLL) == I2C_TWO_BYTES)
    {
        pr_info("De-activate SCROLL Command Passed\r\n");
        return
    }
    pr_info("De-activate SCROLL Command Passed Failed\r\n");
}

/****************************************************************
 * Function Name : invertDisplay
 * Description   : Invert or Normalize the display
 * Returns       : NONE.
 * Params        : @i: 0x00 to Normal and 0x01 for Inverting
 ****************************************************************/
void invertDisplay(unsigned char i)
{
    if (i)
    {
        if(ssd_write_cmd( SSD1306_INVERTDISPLAY) == I2C_TWO_BYTES)
        {
            pr_info("Display Inverted - Passed\r\n");
        }
        else
        {
            pr_info("Display Inverted - Failed\r\n");
            
        }
    }
    else
    {
        if(ssd_write_cmd( SSD1306_NORMAL_DISPLAY) == I2C_TWO_BYTES)
        {
            pr_info("Display Normal - Passed\r\n");
        }
        else
        {
            pr_info("Display Normal - Failed\r\n");
            
        }
    }
}

/*----------------------------------------------------------------------------
 * BITMAP API's
 ----------------------------------------------------------------------------*/

/****************************************************************
 * Function Name : drawBitmap
 * Description   : Draw a bitmap
 * Returns       : NONE
 * Params        : @x: X Co-ordinate
 *                 @y: Y Co-ordinate
 *                 @bitmap: bitmap to display
 *                 @w: Width
 *                 @h: height
 *                 @color: Pixel color
 ****************************************************************/
void drawBitmap(short x, short y, const unsigned char bitmap[], short w, short h, short color)
{
    short byteWidth = 0, j = 0, i = 0;
    unsigned char byte = 0;
    byteWidth = (w + 7) / 8; // Bitmap scanline pad = whole byte

    for(j=0; j<h; j++, y++)
    {
        for(i=0; i<w; i++)
        {
            if(i & 7)
                byte <<= 1;
            else
                byte   = pgm_read_byte(&bitmap[j * byteWidth + i / 8]);
            if(byte & 0x80)
                drawPixel(x+i, y, color);
        }
    }
}

/*----------------------------------------------------------------------------
 * TEXT AND CHARACTER HANDLING API's
 ----------------------------------------------------------------------------*/

/****************************************************************
 * Function Name : setCursor
 * Description   : Sets the cursor on f(x,y)
 * Returns       : NONE.
 * Params        : @x - X-Cordinate
 *                 @y - Y-Cordinate
 ****************************************************************/
void setCursor(short x, short y) 
{
    cursor_x = x;
    cursor_y = y;
}

/****************************************************************
 * Function Name : getCursorX
 * Description   : Get cursor at X- Cordinate
 * Returns       : x cordinate value.
 ****************************************************************/
short getCursorX(void) 
{
    return cursor_x;
}

/****************************************************************
 * Function Name : getCursorY
 * Description   : Get cursor at Y- Cordinate
 * Returns       : y cordinate value.
 ****************************************************************/
short getCursorY(void) 
{
    return cursor_y;
}

/****************************************************************
 * Function Name : setTextSize
 * Description   : Set text size
 * Returns       : @s - font size
 ****************************************************************/
void setTextSize(unsigned char s) 
{
    textsize = (s > 0) ? s : 1;
}

/****************************************************************
 * Function Name : setTextColor
 * Description   : Set text color
 * Returns       : @c - Color
 ****************************************************************/
void setTextColor(short c) 
{
    // For 'transparent' background, we'll set the bg
    // to the same as fg instead of using a flag
    textcolor = textbgcolor = c;
}

/****************************************************************
 * Function Name : setTextWrap
 * Description   : Wraps the text
 * Returns       : @w - enable or disbale wrap
 ****************************************************************/
void setTextWrap(unsigned char w) 
{
    wrap = w;
}

/****************************************************************
 * Function Name : getRotation
 * Description   : Get the rotation value
 * Returns       : NONE.
 ****************************************************************/
unsigned char getRotation(void)
{
    return _rotation;
}

/****************************************************************
 * Function Name : fillRect
 * Description   : Fill the rectangle
 * Returns       : NONE
 * Params        : @x: Starting X Co-ordinate
 *                 @y: Starting Y Co-ordinate
 *                 @w: Width in pixels
 *                 @h: Height in pixels
 *                 @color: Pixel color
 ****************************************************************/
void fillRect(short x, short y, short w, short h, short color)
{
    short i = 0;
    for (i=x; i<x+w; i++)
    {
        writeFastVLine(i, y, h, color);
    }
}

/****************************************************************
 * Function Name : drawChar
 * Description   : Draw a character
 * Returns       : NONE
 * Params        : @x: X Co-ordinate
 *                 @y: Y Co-ordinate
 *                 @c: Character
 *                 @size: Scaling factor
 *                 @bg: Background color
 *                 @color: Pixel color
 ****************************************************************/
void drawChar(short x, short y, unsigned char c, short color, short bg, unsigned char size)
{
    unsigned char line = 0, *bitmap = NULL, w = 0, h = 0, xx = 0, yy = 0, bits = 0, bit = 0;
    char i = 0, j = 0, xo = 0, yo = 0;
    short bo = 0, xo16 = 0, yo16 = 0;
    GFXglyphPtr glyph;
    if(!gfxFont)
    {
        // 'Classic' built-in font
        if((x >= _width) || (y >= _height) || ((x + 6 * size - 1) < 0) || ((y + 8 * size - 1) < 0))
            return;

        // Handle 'classic' charset behavior
        if(!_cp437 && (c >= 176))
            c++;

        // Char bitmap = 5 columns
        for(i=0; i<5; i++ )
        {
            line = pgm_read_byte(&ssd1306_font5x7[c * 5 + i]);
            for(j=0; j<8; j++, line >>= 1)
            {
                if(line & 1)
                {
                    if(size == 1)
                        drawPixel(x+i, y+j, color);
                    else
                        fillRect(x+i*size, y+j*size, size, size, color);
                }
                else if(bg != color)
                {
                    if(size == 1)
                        drawPixel(x+i, y+j, bg);
                    else
                        fillRect(x+i*size, y+j*size, size, size, bg);
                }
            }
        }

        // If opaque, draw vertical line for last column
        if(bg != color)
        {
            if(size == 1)
                writeFastVLine(x+5, y, 8, bg);
            else
                fillRect(x+5*size, y, size, 8*size, bg);
        }

    }
    // Custom font
    else
    {
        // Character is assumed previously filtered by write() to eliminate
        // newlines, returns, non-printable characters, etc.  Calling
        // drawChar() directly with 'bad' characters of font may cause mayhem!

        c -= (unsigned char)pgm_read_byte(&gfxFont->first);
        glyph  = &(((GFXglyphT *)pgm_read_pointer(&gfxFont->glyph))[c]);
        bitmap = (unsigned char *)pgm_read_pointer(&gfxFont->bitmap);
        bo = pgm_read_word(&glyph->bitmapOffset);
        w  = pgm_read_byte(&glyph->width);
        h  = pgm_read_byte(&glyph->height);
        xo = pgm_read_byte(&glyph->xOffset);
        yo = pgm_read_byte(&glyph->yOffset);

        if(size > 1)
        {
            xo16 = xo;
            yo16 = yo;
        }

        // Todo: Add character clipping here

        // NOTE: THERE IS NO 'BACKGROUND' COLOR OPTION ON CUSTOM FONTS.
        // THIS IS ON PURPOSE AND BY DESIGN.  The background color feature
        // has typically been used with the 'classic' font to overwrite old
        // screen contents with new data.  This ONLY works because the
        // characters are a uniform size; it's not a sensible thing to do with
        // proportionally-spaced fonts with glyphs of varying sizes (and that
        // may overlap).  To replace previously-drawn text when using a custom
        // font, use the getTextBounds() function to determine the smallest
        // rectangle encompassing a string, erase the area with fillRect(),
        // then draw new text.  This WILL unfortunately 'blink' the text, but
        // is unavoidable.  Drawing 'background' pixels will NOT fix this,
        // only creates a new set of problems.  Have an idea to work around
        // this (a canvas object type for MCUs that can afford the RAM and
        // displays supporting setAddrWindow() and pushColors()), but haven't
        // implemented this yet.
        for(yy=0; yy<h; yy++)
        {
            for(xx=0; xx<w; xx++)
            {
                if(!(bit++ & 7))
                {
                    bits = pgm_read_byte(&bitmap[bo++]);
                }
                if(bits & 0x80)
                {
                    if(size == 1)
                    {
                        drawPixel(x+xo+xx, y+yo+yy, color);
                    }
                    else
                    {
                        fillRect(x+(xo16+xx)*size, y+(yo16+yy)*size,size, size, color);
                    }
                }
                bits <<= 1;
            }
        }
    } // End classic vs custom font
}


/****************************************************************
 * Function Name : write
 * Description   : Base function for text and character handling
 * Returns       : 1
 * Params        : @c: Character
 ****************************************************************/
short oled_write(unsigned char c)
{
    unsigned char first = 0, w = 0, h = 0;
    short xo = 0;
    GFXglyphPtr glyph;
    if(!gfxFont)
    {
        // 'Classic' built-in font
        if(c == '\n')
        {
            // Newline?
            cursor_x  = 0;                     // Reset x to zero,
            cursor_y += textsize * 8;          // advance y one line
        }
        else if(c != '\r')
        {
            // Ignore carriage returns
            if(wrap && ((cursor_x + textsize * 6) > _width))
            {
                // Off right?
                cursor_x  = 0;                 // Reset x to zero,
                cursor_y += textsize * 8;      // advance y one line
            }
            drawChar(cursor_x, cursor_y, c, textcolor, textbgcolor, textsize);
            cursor_x += textsize * 6;          // Advance x one char
        }

    }
    else
    {
        // Custom font
        if(c == '\n')
        {
            cursor_x  = 0;
            cursor_y += (short)textsize *(unsigned char)pgm_read_byte(&gfxFont->yAdvance);
        }
        else if(c != '\r')
        {
            first = pgm_read_byte(&gfxFont->first);
            if((c >= first) && (c <= (unsigned char)pgm_read_byte(&gfxFont->last)))
            {
                glyph = &(((GFXglyphT*)pgm_read_pointer(&gfxFont->glyph))[c - first]);
                w     = pgm_read_byte(&glyph->width);
                h     = pgm_read_byte(&glyph->height);
                if((w > 0) && (h > 0))
                {
                    // Is there an associated bitmap?
                    xo = (char)pgm_read_byte(&glyph->xOffset); // sic
                    if(wrap && ((cursor_x + textsize * (xo + w)) > _width))
                    {
                        cursor_x  = 0;
                        cursor_y += (short)textsize *(unsigned char)pgm_read_byte(&gfxFont->yAdvance);
                    }
                    drawChar(cursor_x, cursor_y, c, textcolor, textbgcolor, textsize);
                }
                cursor_x += (unsigned char)pgm_read_byte(&glyph->xAdvance) * (short)textsize;
            }
        }
    }
    return 1;
}

/****************************************************************
 * Function Name : print
 * Description   : Base function for printing strings
 * Returns       : No. of characters printed
 * Params        : @buffer: Ptr to buffer containing the string
 *                 @size: Length of the string.
 ****************************************************************/
short print(const unsigned char *buffer, short size)
{
    short n = 0;
    while(size--)
    {
        if(oled_write(*buffer++))
        {
            n++;
        }
        else
        {
            break;
        }
    }
    return (n);
}

/****************************************************************
 * Function Name : print_str
 * Description   : Print strings
 * Returns       : No. of characters printed
 * Params        : @strPtr: Ptr to buffer containing the string
 ****************************************************************/
short print_str(const unsigned char *strPtr)
{
    return print(strPtr, strlen(strPtr));
}

/****************************************************************
 * Function Name : println
 * Description   : Move to next line
 * Returns       : No. of characters printed
 * Params        : NONE.
 ****************************************************************/
short println(void)
{
    return print_str("\r\n");
}

/****************************************************************
 * Function Name : print_strln
 * Description   : Print strings and move to next line
 * Returns       : No. of characters printed
 * Params        : @strPtr: Ptr to buffer containing the string
 ****************************************************************/
short print_strln(const unsigned char *strPtr)
{
    short n = 0;
    n = print(strPtr, strlen(strPtr));
    n += print_str("\r\n");
    return (n);
}

/*----------------------------------------------------------------------------
 * NUMBERS HANDLING API's
 ----------------------------------------------------------------------------*/

/****************************************************************
 * Function Name : printNumber
 * Description   : Base function to print unsigned numbers
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber(unsigned long n, unsigned char base)
{
    unsigned long m = 0;
    char c = 0;
    char buf[8 * sizeof(long) + 1]; // Assumes 8-bit chars plus zero byte.
    char *str = &buf[sizeof(buf) - 1];

    *str = '\0';

    if(base < 2)
    {
        base = 10;
    }

    do
    {
        m = n;
        n /= base;
        c = m - base * n;
        *--str = c < 10 ? c + '0' : c + 'A' - 10;
    }
    while(n);
    return print_str(str);
}

/****************************************************************
 * Function Name : printNumber_UL
 * Description   : Print unsigned long data types
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_UL(unsigned long n, int base)
{
    if(base == 0)
    {
        return oled_write(n);
    }

    return printNumber(n, base);
}

/****************************************************************
 * Function Name : printNumber_UL_ln
 * Description   : Print unsigned long & advance to next line
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_UL_ln(unsigned long num, int base)
{
    short n = 0;
    n = printNumber(num, base);
    n += println();
    return (n);
}

/****************************************************************
 * Function Name : printNumber_UI
 * Description   : Print unsigned int data types
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_UI(unsigned int n, int base)
{
    return printNumber((unsigned long) n, base);
}

/****************************************************************
 * Function Name : printNumber_UI_ln
 * Description   : Print unsigned int & advance to next line
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_UI_ln(unsigned int n, int base)
{
    short a = 0;
    a = printNumber((unsigned long) n, base);
    a += println();
    return (a);
}

/****************************************************************
 * Function Name : printNumber_UC
 * Description   : Print unsigned char data types
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_UC(unsigned char b, int base)
{
    return printNumber((unsigned long) b, base);
}

/****************************************************************
 * Function Name : printNumber_UC_ln
 * Description   : Print unsigned char & advance to next line
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_UC_ln(unsigned char b, int base)
{
    short n = 0;
    n = printNumber((unsigned long) b, base);
    n += println();
    return (n);
}

/****************************************************************
 * Function Name : printNumber_L
 * Description   : Print Long data types
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_L(long n, int base)
{
    int t = 0;
    if(base == 0)
    {
        return oled_write(n);
    }
    else if(base == 10)
    {
        if(n < 0)
        {
            t = oled_write('-');
            n = -n;
            return printNumber(n, 10) + t;
        }
        return printNumber(n, 10);
    }
    else
    {
        return printNumber(n, base);
    }
}

/****************************************************************
 * Function Name : printNumber_UC_ln
 * Description   : Print long & advance to next line
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_L_ln(long num, int base)
{
    short n = 0;
    n = printNumber_L(num, base);
    n += println();
    return n;
}

/****************************************************************
 * Function Name : printNumber_I
 * Description   : Print int data types
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_I(int n, int base)
{
    return printNumber_L((long) n, base);
}

/****************************************************************
 * Function Name : printNumber_I_ln
 * Description   : Print int & advance to next line
 * Returns       : No. of characters printed
 * Params        : @n: Number
 *                 @base: Base e.g. HEX, BIN...
 ****************************************************************/
short printNumber_I_ln(int n, int base)
{
    short a = 0;
    a = printNumber_L((long) n, base);
    a += println();
    return a;
}

/****************************************************************
 * Function Name : draw_college_logo
 * Description   : Draw logo
 * Returns       : NONE
 * Params        : NONE
 ****************************************************************/
void draw_college_logo(void)
{
    setTextSize(1);
    setTextColor(WHITE);
    setCursor(10,0);
    drawBitmap(0, 0, college_logo, 64, 64, WHITE);
    Display();
    msleep(10);
}

/****************************************************************
 * Function Name : print_Thanks
 * Description   : Print Thanks
 * Returns       : NONE
 * Params        : NONE
 ****************************************************************/
void print_Thanks(void)
{
    setTextSize(1);
    setTextColor(WHITE);
    setCursor(1,0);
    print_strln("NIT WARANGAL M.Tech");
    println();
    println();
    print_strln("Author:Raj Mahto");
    println();
    println();
    print_strln("Thank You");
}

/****************************************************************
 * Function Name : dispaly_logo
 * Description   : Display NIT Warangal Logo
 * Returns       : 0
 * Params        : NONE
 ****************************************************************/
void dispaly_logo(void)
{
    draw_college_logo();
    msleep(1000);
    clearDisplay();
    print_Thanks();
    Display();
}