#ifndef USER_IOCTL_INTERFACE_H_
#define USER_IOCTL_INTERFACE_H_

#define MAX_LOGO_SIZE  			255

typedef enum guitype_t
{
	BLANK_CIRCLE = 0,
	FILLED_CIRCLE,
	BLANK_RECTANGLE,
	FILLED_RECTANGLE,
	TEXT,
	LOGO,
} t_guitype;

typedef struct  rect_t
{
	short x;
	short y;
	short w;
	short h;
	short color;
} t_rect;

typedef struct logo_t
{
	unsigned char logo_cursor_x;
	unsigned char logo_cursor_y;
	unsigned char logo_size;
	unsigned char logo_color;
	unsigned int  logo_buf_size;
	unsigned char logo_buf[MAX_LOGO_SIZE];
} t_logo;

typedef struct text_t
{
	unsigned char text_cursor_x;
	unsigned char text_cursor_y;
	unsigned char text_size;
	unsigned char text_color;
	unsigned char buf_size;
	unsigned char buffer[64];
} t_text;

typedef union shape_t
{
	t_text text;
	t_rect rect;
	t_logo logo;
} t_shape;

typedef struct shape_type_t
{
	t_guitype	gui_type;
	t_shape 	shape;
} shape_type_t;

#endif /* USER_IOCTL_INTERFACE_H_ */