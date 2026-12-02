#include "screen.h"
#include "texts.h"
#include <c64/vic.h>
#include <c64/memmap.h>
#include <string.h>

// Eigene Zeichen: Code, dann 8 Bytes Muster
static const u8 glyphs[] = {
	CH_AE_LOWER, 0x66, 0x00, 0x3c, 0x06, 0x3e, 0x66, 0x3e, 0x00,
	CH_OE_LOWER, 0x66, 0x00, 0x3c, 0x66, 0x66, 0x66, 0x3c, 0x00,
	CH_UE_LOWER, 0x66, 0x00, 0x66, 0x66, 0x66, 0x66, 0x3e, 0x00,
	CH_SZ,       0x3c, 0x66, 0x66, 0x6c, 0x66, 0x66, 0x6c, 0x60,
	CH_AE_UPPER, 0x66, 0x18, 0x3c, 0x66, 0x7e, 0x66, 0x66, 0x00,
	CH_OE_UPPER, 0x66, 0x3c, 0x66, 0x66, 0x66, 0x66, 0x3c, 0x00,
	CH_UE_UPPER, 0x66, 0x00, 0x66, 0x66, 0x66, 0x66, 0x3c, 0x00,
	CH_WALL,     0xfe, 0xfe, 0xfe, 0x00, 0xef, 0xef, 0xef, 0x00,
	CH_FLOOR,    0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00,
	CH_PLAYER,   0x18, 0x18, 0x7e, 0x5a, 0x18, 0x3c, 0x24, 0x66,
	CH_MONSTER,  0x3c, 0x7e, 0x5a, 0x7e, 0x66, 0x3c, 0x5a, 0xa5,
	CH_ELITE,    0x5a, 0x7e, 0x3c, 0x5a, 0x7e, 0x66, 0x3c, 0xa5,
	CH_JOURNAL,  0x7c, 0x46, 0x7e, 0x42, 0x5a, 0x42, 0x5a, 0x7e,
	CH_EXIT,     0x7e, 0x42, 0x42, 0x4a, 0x42, 0x42, 0x42, 0x7e,
	CH_TRAP,     0x00, 0x00, 0x24, 0x24, 0x66, 0x66, 0xff, 0xff,
	CH_HLINE,    0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00,
	CH_VLINE,    0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18,
	CH_CORNER_TL, 0x00, 0x00, 0x00, 0x1f, 0x1f, 0x18, 0x18, 0x18,
	CH_CORNER_TR, 0x00, 0x00, 0x00, 0xf8, 0xf8, 0x18, 0x18, 0x18,
	CH_CORNER_BL, 0x18, 0x18, 0x18, 0x1f, 0x1f, 0x00, 0x00, 0x00,
	CH_CORNER_BR, 0x18, 0x18, 0x18, 0xf8, 0xf8, 0x00, 0x00, 0x00,
	CH_HEART,    0x00, 0x66, 0xff, 0xff, 0x7e, 0x3c, 0x18, 0x00,
	CH_DIE_FRAME, 0xff, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0xff,
};

static u16 row_offset[SCREEN_H];

void scr_init(void)
{
	for (u8 y = 0; y < SCREEN_H; y++)
		row_offset[y] = y * SCREEN_W;

	// Zeichensatz „Klein-/Großschrift“ aus dem ROM ins RAM kopieren …
	__asm { sei }
	char pla = mmap_set(MMAP_CHAR_ROM);
	memcpy(CHARSET, (u8 *)0xd800, 2048);
	mmap_set(pla);
	__asm { cli }

	// … und die eigenen Zeichen darüberlegen
	for (u16 i = 0; i < sizeof(glyphs); i += 9)
		memcpy(CHARSET + glyphs[i] * 8, glyphs + i + 1, 8);

	scr_clear();
	vic.color_border = COL_BLACK;
	vic.color_back = COL_BLACK;
	vic_setmode(VICM_TEXT, (char *)SCREEN, (char *)CHARSET);
}

void scr_clear(void)
{
	memset(SCREEN, ' ', SCREEN_W * SCREEN_H);
	memset(COLORRAM, COL_BLACK, SCREEN_W * SCREEN_H);
}

void scr_put(u8 x, u8 y, u8 code, u8 color)
{
	u16 at = row_offset[y] + x;
	SCREEN[at] = code;
	COLORRAM[at] = color;
}

void scr_fill(u8 x, u8 y, u8 w, u8 h, u8 code, u8 color)
{
	for (u8 j = 0; j < h; j++)
	{
		u16 at = row_offset[y + j] + x;
		memset(SCREEN + at, code, w);
		memset(COLORRAM + at, color, w);
	}
}

u8 scr_text(u8 x, u8 y, const u8 * text, u8 color)
{
	u16 at = row_offset[y] + x;
	while (*text != TXT_END && x < SCREEN_W)
	{
		SCREEN[at] = *text++;
		COLORRAM[at] = color;
		at++;
		x++;
	}
	return x;
}

u8 scr_number(u8 x, u8 y, u16 value, u8 color)
{
	u8 digits[5];
	u8 n = 0;
	do
	{
		digits[n++] = '0' + value % 10;
		value /= 10;
	} while (value);
	while (n)
		scr_put(x++, y, digits[--n], color);
	return x;
}

u8 scr_text_length(const u8 * text)
{
	u8 n = 0;
	while (text[n] != TXT_END)
		n++;
	return n;
}

void scr_text_centered(u8 y, const u8 * text, u8 color)
{
	scr_text((SCREEN_W - scr_text_length(text)) / 2, y, text, color);
}

u8 scr_wrap(u8 x, u8 y, u8 w, const u8 * text, u8 color)
{
	u8 lines = 0;
	while (*text != TXT_END)
	{
		// So viele Wörter wie möglich in die Zeile
		u8 len = 0, last_space = 0;
		bool newline = false;
		while (text[len] != TXT_END && len < w)
		{
			if (text[len] == TXT_NEWLINE)
			{
				newline = true;
				break;
			}
			if (text[len] == ' ')
				last_space = len;
			len++;
		}
		if (!newline && text[len] != TXT_END && text[len] != ' ' && text[len] != TXT_NEWLINE && last_space > 0)
			len = last_space;

		if (y + lines < SCREEN_H)
		{
			u16 at = row_offset[y + lines] + x;
			for (u8 i = 0; i < len; i++)
			{
				SCREEN[at + i] = text[i];
				COLORRAM[at + i] = color;
			}
		}
		lines++;
		text += len;
		while (*text == ' ')
			text++;
		if (*text == TXT_NEWLINE)
			text++;
	}
	return lines;
}

void scr_box(u8 x, u8 y, u8 w, u8 h, u8 color)
{
	scr_fill(x, y, w, h, ' ', color);
	scr_fill(x + 1, y, w - 2, 1, CH_HLINE, color);
	scr_fill(x + 1, y + h - 1, w - 2, 1, CH_HLINE, color);
	scr_fill(x, y + 1, 1, h - 2, CH_VLINE, color);
	scr_fill(x + w - 1, y + 1, 1, h - 2, CH_VLINE, color);
	scr_put(x, y, CH_CORNER_TL, color);
	scr_put(x + w - 1, y, CH_CORNER_TR, color);
	scr_put(x, y + h - 1, CH_CORNER_BL, color);
	scr_put(x + w - 1, y + h - 1, CH_CORNER_BR, color);
}

// ---------------------------------------------------------------------------

#define TEXT_BUFFER_SIZE 400
u8 text_buffer[TEXT_BUFFER_SIZE];
static u16 buffer_length;

void buf_reset(void)
{
	buffer_length = 0;
	text_buffer[0] = TXT_END;
}

void buf_char(u8 code)
{
	if (buffer_length < TEXT_BUFFER_SIZE - 1)
	{
		text_buffer[buffer_length++] = code;
		text_buffer[buffer_length] = TXT_END;
	}
}

void buf_text(const u8 * text)
{
	while (*text != TXT_END)
		buf_char(*text++);
}

void buf_number(u16 value)
{
	u8 digits[5];
	u8 n = 0;
	do
	{
		digits[n++] = '0' + value % 10;
		value /= 10;
	} while (value);
	while (n)
		buf_char(digits[--n]);
}
