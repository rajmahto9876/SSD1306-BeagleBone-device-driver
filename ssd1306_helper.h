#ifndef SSD1306_OLED_H_
#define SSD1306_OLED_H_

/* Lib's */
#include "user_ioctl_interface.h"

/* Find Min and Max - MACROS */
#define MIN(a,b) (((a)<(b))?(a):(b))
#define MAX(a,b) (((a)>(b))?(a):(b))

/* I2C Address of SSD1306 */
#define SSD1306_OLED_ADDR                                          0x3C
#define DISPLAY_BUFF_SIZE                                          (SSD1306_LCDWIDTH*SSD1306_LCDHEIGHT/8)

/* COLOR MACROS */
#define WHITE                                                      1
#define BLACK                                                      0
#define INVERSE                                                    2

/* Number output format */
#define DEC                                                        10
#define HEX                                                        16
#define OCT                                                         8
#define BIN                                                         2
#define DEFAULT                                                     0

/*D/C# bit is '0' indicating that following
 * byte is a command. '1' is for data
 */
#define SSD1306_CNTRL_CMD                                          0x00
#define SSD1306_CNTRL_DATA                                         0x40

#define I2C_TWO_BYTES                                              2
/*-----------------------Enable the WxL of the Display ---------------------------*/
#define SSD1306_128_64
//#define SSD1306_128_32
//#define SSD1306_96_16
/*--------------------------------------------------------------------------------*/

/* LCD HxW i.e. 64x128 || WxL i.e. 128x64 */
#if defined SSD1306_128_64
#define SSD1306_LCDWIDTH                                           128
#define SSD1306_LCDHEIGHT                                          64
#endif
#if defined SSD1306_128_32
  #define SSD1306_LCDWIDTH                                         128
  #define SSD1306_LCDHEIGHT                                        32
#endif
#if defined SSD1306_96_16
  #define SSD1306_LCDWIDTH                                         96
  #define SSD1306_LCDHEIGHT                                        16
#endif

/* SSD1306 Commands */
#define SSD1306_DISPLAY_OFF                                        0xAE
#define SSD1306_SET_DISP_CLK                                       0xD5
#define SSD1306_SET_MULTIPLEX                                      0xA8
#define SSD1306_SET_DISP_OFFSET                                    0xD3
#define SSD1306_SET_DISP_START_LINE                                0x40// | 0x00)
#define SSD1306_CONFIG_CHARGE_PUMP                                 0x8D
#define SSD1306_SET_MEM_ADDR_MODE                                  0x20
#define SSD1306_SEG_REMAP                                          (0xA0 | 0x01)               //Rotate 180 Degrees
#define SSD1306_SET_COMSCANDEC                                     0xC8
#define SSD1306_SET_COMPINS                                        0xDA
#define SSD1306_SET_CONTRAST                                       0x81
#define SSD1306_SET_PRECHARGE                                      0xD9
#define SSD1306_SET_VCOMDETECT                                     0xDB
#define SSD1306_DISPLAYALLON_RESUME                                0xA4
#define SSD1306_NORMAL_DISPLAY                                     0xA6
#define SSD1306_DISPLAYON                                          0xAF
#define SSD1306_SET_COL_ADDR                                       0x21
#define SSD1306_PAGEADDR                                           0x22
#define SSD1306_INVERT_DISPLAY                                     0x01
#define SSD1306_NORMALIZE_DISPLAY                                  0x00

/* SDD1306 Scroll Commands */
#define SSD1306_SET_VERTICAL_SCROLL_AREA                           0xA3
#define SSD1306_ACTIVATE_SCROLL                                    0x2F
#define SSD1306_DEACTIVATE_SCROLL                                  0x2E
#define SSD1306_RIGHT_HORIZONTAL_SCROLL                            0x26
#define SSD1306_LEFT_HORIZONTAL_SCROLL                             0x27
#define SSD1306_VERTICAL_AND_RIGHT_HORIZONTAL_SCROLL               0x29
#define SSD1306_VERTICAL_AND_LEFT_HORIZONTAL_SCROLL                0x2A
#define SSD1306_INVERTDISPLAY                                      0xA7

/* SSD1306 Configuration Commands */
#define SSD1306_DISPCLK_DIV                                        0x80
#define SSD1306_MULT_64                                            0x3F
#define SSD1306_DISP_OFFSET_VAL                                    0x00
#define SSD1306_COL_START_ADDR                                     0x00                          //Reset to = 0
#define SSD1306_COL_END_ADDR                                       (SSD1306_LCDWIDTH - 1)        //Reset to = 127
#define SSD1306_PG_START_ADDR                                      0x00
#define SSD1306_PG_END_ADDR                                        7
#define SSD1306_CHARGE_PUMP_EN                                     0x14
#define SSD1306_CONFIG_COM_PINS                                    0x12                         //Enable COM left to right Re-map
#define SSD1306_CONTRAST_VAL                                       0xCF                         //207
#define SSD1306_PRECHARGE_VAL                                      0xF1
#define SSD1306_VCOMH_VAL                                          0x40
#define SSD1306_MULT_DAT                                           (SSD1306_LCDHEIGHT - 1)
#define SSD1306_HOR_MM                                             0x00

/*SSD1306 Display API's */
void clearDisplay(void);
void ssd1306_Init_Seq(void);
void Display(void);
void Init_Col_PG_addrs(unsigned char col_start_addr, unsigned char col_end_addr,
                       unsigned char pg_start_addr, unsigned char pg_end_addr);

void setRotation(unsigned char x);
void startscrollright(unsigned char start, unsigned char stop);
void startscrollleft(unsigned char start, unsigned char stop);
void startscrolldiagright(unsigned char start, unsigned char stop);
void startscrolldiagleft(unsigned char start, unsigned char stop);
void stopscroll(void);
void setCursor(short x, short y);
short getCursorX(void);
short getCursorY(void);
unsigned char getRotation(void);
void invertDisplay(unsigned char i);

/*SSD1306 Graphics Handling API's */
void drawBitmap(short x, short y, const unsigned char bitmap[], short w, short h, short color);
short oled_write(unsigned char c);

/*SSD1306 Text and Character Handling API's */
void setTextSize(unsigned char s);
void setTextColor(short c);
void setTextWrap(unsigned char w);
void drawChar(short x, short y, unsigned char c, short color, short bg, unsigned char size);
short print_str(const unsigned char *strPtr);
short println(void);
short print_strln(const unsigned char *strPtr);

/*SSD1306 Number Handling API's */
short printNumber(unsigned long n, unsigned char base);
short printNumber_UL(unsigned long n, int base);
short printNumber_UL_ln(unsigned long num, int base);
short printNumber_UI(unsigned int n, int base);
short printNumber_UI_ln(unsigned int n, int base);
short printNumber_UC(unsigned char b, int base);
short printNumber_UC_ln(unsigned char b, int base);
short printNumber_L(long n, int base);
short printNumber_L_ln(long num, int base);
short printNumber_I(int n, int base);
short printNumber_I_ln(int n, int base);

void dispaly_logo(void);
void print_Text(shape_type_t *shape);
void print_logo(shape_type_t *pShape);


int ssd_write_cmd(int cmd);
int ssd1306_write_data_multi(char *data, int size);
int ssd1306_write_data(int data);
#endif /* SSD1306_OLED_H_ */

