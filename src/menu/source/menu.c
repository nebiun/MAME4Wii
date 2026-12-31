/* MAME4WII
 *
 */

#include <grrlib.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <limits.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <ctype.h>
#include <wiiuse/wpad.h>
#include <ogc/pad.h>
#include <fat.h>
#include "font_ttf.h"
#include "mame4wii_png.h"
#include "keyb_png.h"
#include "gamepad_png.h"
#include "pointer_png.h"
#include "scroll_png.h"
#include "cursor_png.h"
#include "libMame4Wii.h"
#include "game_list.h"

#define M4W_MAX_INPUT		11
#define M4W_MAX_LINES		16
#define M4W_POSKEY_X		396
#define M4W_POSKEY_Y		168
#define M4W_DIMKEY_X		37
#define M4W_DIMKEY_Y		38
#define M4W_DIMBAR_Y		476.0
#define M4W_MAXLNAME		32

#define WHITE           RGBA(255, 255, 255, 255)
#define RED             RGBA(255, 0, 0, 255)
#define OPT_SELECTED	RGBA(255, 255, 255, 255)
#define OPT_ENABLED     RGBA(64, 160, 255, 255)
#define OPT_DISABLED    RGBA(160, 160, 160, 255)

#define DRWM_DFLT		-1		/* Posizione predefinita */
#define DRWM_DOWN		-2		/* Posizione più in basso possibile */

#define is_pressed(btn,code)	(((btn) & (code)) == (code))

#define M4W_BUTTON_A		(1u << 0)
#define M4W_BUTTON_B		(1u << 1)
#define M4W_BUTTON_UP		(1u << 2)
#define M4W_BUTTON_DOWN		(1u << 3)
#define M4W_BUTTON_LEFT		(1u << 4)
#define M4W_BUTTON_RIGHT	(1u << 5)
#define M4W_BUTTON_MINUS	(1u << 9)
#define M4W_BUTTON_OPTIONS	(1u << 6)
#define M4W_BUTTON_HELP		(1u << 7)
#define M4W_BUTTON_EXIT		(1u << 8)

#define M4W_WPAD_CONTROLLER		1
#define M4W_PAD_CONTROLLER		2


static GRRLIB_ttfFont *ttf_font;
static GRRLIB_texImg *logo;
static GRRLIB_ttfFont *winMsgfont = NULL;
static int winMsgSize=-1;

typedef struct {
	const char *str;
	int len;
} ttf_msg_t;

static char input_table[8][6] = {
	{ 0x15, 0x15, 0x15, 0x15, 0x15, 0x18 },
	{ '1', '2', '3', '4', '5', 0x08 },
	{ '6', '7', '8', '9', '0', '-' },
	{ 'A', 'B', 'C', 'D', 'E', 'F' },
	{ 'G', 'H', 'I', 'J', 'K', 'L' },
	{ 'M', 'N', 'O', 'P', 'Q', 'R' },
	{ 'S', 'T', 'U', 'V', 'W', 'X' },
	{ 'Y', 'Z', ':', '.', ' ', ' ' }
};

typedef struct {
	const char *name;
	const char *description;
	uint8_t flag;
	uint8_t old_flag;
} m4w_options;

static m4w_options options[] = {
	{ "Number of controllers", "Set the max number of controller/wiimote to manage", 0, 0 },
	{ "Switch to GameCube Controller", "Replaces Wiimote/Nunchuck input with the GameCube PAD. Wiimote is automatically disabled.", 0, 0 },
	{ "Rotation Emulation via D-Pad", "Simulates rotational axes for vector-based games (e.g., Asteroids) using the Wiimote’s directional pad instead of requiring the Nunchuck.", 0, 0 },
	{ "Nunchuck-Only Joystick Mode", "Maps all controls to the Nunchuck and disables Wiimote input.", 0, 0 },
	{ "Disable IR Pointer", "Disable Wiimote IR input.", 0, 0 }
};

static int menu_buttons(u32 *buttons, ir_t *ir)
{
	int controller;
	u32 pads_connected;

	if(buttons == NULL)
		return -1;

	*buttons = 0;

	WPAD_ScanPads();
	pads_connected = PAD_ScanPads();

	if(pads_connected & 1) {
		u32 gamecube = PAD_ButtonsDown(0);
		if(gamecube & PAD_BUTTON_A) *buttons |= M4W_BUTTON_A;
		if(gamecube & PAD_BUTTON_B) *buttons |= M4W_BUTTON_B;
		if(gamecube & PAD_BUTTON_UP) *buttons |= M4W_BUTTON_UP;
		if(gamecube & PAD_BUTTON_DOWN) *buttons |= M4W_BUTTON_DOWN;
		if(gamecube & PAD_BUTTON_LEFT) *buttons |= M4W_BUTTON_LEFT;
		if(gamecube & PAD_BUTTON_RIGHT) *buttons |= M4W_BUTTON_RIGHT;
		if(gamecube & PAD_TRIGGER_L) *buttons |= M4W_BUTTON_MINUS;
		if(gamecube & PAD_BUTTON_X) *buttons |= M4W_BUTTON_OPTIONS;
		if(gamecube & PAD_BUTTON_Y) *buttons |= M4W_BUTTON_HELP;
		if(gamecube & PAD_BUTTON_START) *buttons |= M4W_BUTTON_EXIT;
		controller = M4W_PAD_CONTROLLER;
	}
	else {
		u32 wiimote = WPAD_ButtonsDown(0);
		if(ir != NULL)
			WPAD_IR(0, ir);
		if(wiimote & WPAD_BUTTON_A) *buttons |= M4W_BUTTON_A;
		if(wiimote & WPAD_BUTTON_B) *buttons |= M4W_BUTTON_B;
		if(wiimote & WPAD_BUTTON_UP) *buttons |= M4W_BUTTON_UP;
		if(wiimote & WPAD_BUTTON_DOWN) *buttons |= M4W_BUTTON_DOWN;
		if(wiimote & WPAD_BUTTON_LEFT) *buttons |= M4W_BUTTON_LEFT;
		if(wiimote & WPAD_BUTTON_RIGHT) *buttons |= M4W_BUTTON_RIGHT;
		if(wiimote & WPAD_BUTTON_MINUS) *buttons |= M4W_BUTTON_MINUS;
		if(wiimote & WPAD_BUTTON_HOME) *buttons |= M4W_BUTTON_EXIT;
		if(wiimote & WPAD_BUTTON_1) *buttons |= M4W_BUTTON_OPTIONS;
		if(wiimote & WPAD_BUTTON_2) *buttons |= M4W_BUTTON_HELP;
		controller = M4W_WPAD_CONTROLLER;
	}

	return controller;
}

static void _DrawRectangle(const int x, const int y, const int width, const int height, const u32 color, const bool filled)
{
	GRRLIB_Rectangle ((f32)x, (f32)y, (f32)width, (f32)height, color, filled);
}

void DrawRectangle(int x, int y, int width, int height, u32 color, int thickness)
{
	if(thickness == 0) {
		_DrawRectangle (x, y, width, height, color, true);
	}
	else {
		_DrawRectangle (x, y, width, thickness, color, true);
		_DrawRectangle (x, y+thickness, thickness, height-(2*thickness), color, true);
		_DrawRectangle (x+width-thickness, y+thickness, thickness, height-(2*thickness), color, true);
		_DrawRectangle (x, y+height-thickness, width, thickness, color, true);
	}
}

void print_ttf(int x, int y, const u32 color, const char *format, ...)
{
	char tmpbuf[256];
	va_list aptr;

	va_start(aptr, format);
	vsnprintf(tmpbuf,sizeof(tmpbuf), format, aptr);
	va_end(aptr);

	GRRLIB_PrintfTTF(x, y, ttf_font, tmpbuf, M4W_TEXT_HEIGHT, color);
}

void show_logo(void)
{
	GRRLIB_DrawImg(0,0,logo,0,1,1,0xffffffff);
}

static ttf_msg_t *buildPopupMsg(GRRLIB_ttfFont *font, int sz, int max, const char *fmt, ...)
{
	static char tmpbuf[512];
	static ttf_msg_t lines[20], *l;
	char *p1, *p2, *p3;
	va_list args;
	int max_w;

	if((font == NULL) || (sz <= 0))
		return NULL;

	winMsgfont = font;
	winMsgSize = sz;

	if(max == 0)
		max = rmode->fbWidth/4;
	max_w = rmode->fbWidth - (2 * max);

	va_start(args, fmt);
	vsnprintf(tmpbuf,sizeof(tmpbuf),fmt,args);
	va_end(args);

	p1 = tmpbuf;	// Inizio linea corrente
	p2 = tmpbuf;	// Cursore
	p3 = NULL;		// Ultimo spazio trovato
	l = lines;		// Indice linea

	while(*p2 != '\0') {
		int c,f;

		f = 0;
		if((*p2 == '|') || isspace((int)*p2)) {
			p3 = p2;
			if(*p2 == '|')
				f = 1;
		}
		c = *p2;
		*p2 = '\0';
		l->len = GRRLIB_WidthTTF(winMsgfont, p1, winMsgSize);
		*p2 = c;
		if((f == 1) || (l->len >= (max_w - winMsgSize))) {
			*p3 = '\0';
			l->str = p1;
			l->len = GRRLIB_WidthTTF(winMsgfont, l->str, winMsgSize);
			l++;
			p1 = p3 + 1;
		}
		p2++;
	}
	if(*p1 != '\0') {	/* Residuo */
		l->str = p1;
		l->len = GRRLIB_WidthTTF(winMsgfont, l->str, winMsgSize);
		l++;
	}
	l->str = NULL;

	return lines;
}

static void showPopupMsg(int x, int y, u32 txtColor, u32 bkgColor, ttf_msg_t *msg)
{
	ttf_msg_t *p;
	int l = 0;
	int max_w = 0;

	if((winMsgfont == NULL) || (winMsgSize <= 0))
		return;

	p = msg;
	while(p->str != NULL) {
		if(p->len > max_w)
			max_w = p->len;
		l++;
		p++;
	}
	if(l == 0)
		return;

	if(x == DRWM_DFLT)
		x = (rmode->fbWidth - max_w)/2;

	if(y == DRWM_DFLT)
		y = (rmode->viHeight - winMsgSize * l)/2;
	else if(y == DRWM_DOWN)
		y = rmode->viHeight - winMsgSize * (l+1) - 32;

	if(bkgColor != 0x0) {
		/* Creo il rettangolo di sfondo */
		DrawRectangle (x-2, y-2, 4+max_w, 4+winMsgSize * (l+1), bkgColor, 0);
		/* Creo il rettangolo di contorno */
		DrawRectangle (x-4, y-4, 8+max_w, 8+winMsgSize * (l+1), txtColor, 2);
	}

	p = msg;
	while(p->str != NULL) {
		GRRLIB_PrintfTTF(x + (max_w - p->len)/2, y + (winMsgSize/2),
		                 winMsgfont, p->str, winMsgSize, txtColor);
		y += winMsgSize;
		p++;
	}
}

static void show_game_config_delete_confirmation(const char *game_name)
{
	ttf_msg_t *msg;

	msg = buildPopupMsg(ttf_font, 20, 0,
	                    "Do you want to delete the configuration|for the game|%s?|Press A to confirm,|B to cancel",
	                    game_name);
	showPopupMsg(DRWM_DFLT, DRWM_DFLT, WHITE, M4W_POPUP_BKR_COLOR, msg);
}

static void get_interval(int current, int max, int *start, int *end)
{
	*start = current - M4W_MAX_LINES/2;
	*end = *start + M4W_MAX_LINES;
}

static void help(void)
{
	const int x = 10;
	u32 btn;

	do {
		int j;

		show_logo();
		j = 0;
		GRRLIB_PrintfTTF(x, logo->h + 4 + 24*j, ttf_font, "Colors meaning", 20, M4W_TEXT_COLOR);
		j += 2;
		GRRLIB_PrintfTTF(x+10, logo->h + 4 + 24*j, ttf_font, "* Game available", 20, M4W_GAMES_COLOR);
		j++;
		GRRLIB_PrintfTTF(x+10, logo->h + 4 + 24*j, ttf_font, "* Game not working in MAME4Wii (but you can try it...)", 20, M4W_NOTWORK_COLOR);
		j++;
		GRRLIB_PrintfTTF(x+10, logo->h + 4 + 24*j, ttf_font, "* Game already crashed", 20, M4W_CRASH_COLOR);
		j++;
		GRRLIB_PrintfTTF(x+10, logo->h + 4 + 24*j, ttf_font, "* Game ROM missing", 20, M4W_MISSING_COLOR);
		j++;
		GRRLIB_PrintfTTF(x+10, logo->h + 4 + 24*j, ttf_font, "* Game engine missing", 20, M4W_NOLIB_COLOR);
		j++;
		GRRLIB_PrintfTTF(x+10, logo->h + 4 + 24*j, ttf_font, "* Current game selected (Press A to start)", 20, M4W_CURRENT_COLOR);
		j += 3;
		GRRLIB_PrintfTTF(x, logo->h + 4 + 24*j, ttf_font, "Press B to return", 20, M4W_TEXT_COLOR);

		menu_buttons(&btn,NULL);

		GRRLIB_Render();

	} while(!is_pressed(btn, M4W_BUTTON_B));
}

static int set_options(void)
{
	const int sz = 30;
	u32 btn;
	GRRLIB_texImg *pointer;
	ir_t ir;
	int i;
	int selected_option = 0;
	int option_count = sizeof(options)/sizeof(*options);

	for(i=0; i<sizeof(options)/sizeof(*options); i++) {
		options[i].old_flag = options[i].flag;
	}

	pointer = GRRLIB_LoadTexture(pointer_png);
	GRRLIB_InitTileSet(pointer, 44, 52, 0);
	do {
		static ttf_msg_t *msg = NULL;
		const int x = 20;
		const int hint_size = 14;
		const int options_y = logo->h + 4 + hint_size + 6;
		int controller;

		show_logo();
		controller = menu_buttons(&btn, &ir);
		GRRLIB_PrintfTTF(x, logo->h + 4, ttf_font, "These options apply to the game you launch.", hint_size, M4W_TEXT_COLOR);

		for(i=0; i<sizeof(options)/sizeof(*options); i++) {
			int y;
			u32 width, color;
			char temp_str[64];

			if(i == 0) {
				color = OPT_ENABLED;
				snprintf(temp_str,sizeof(temp_str),"%s %d",options[i].name, options[i].flag);
			}
			else {
				color = (options[i].flag) ? OPT_ENABLED : OPT_DISABLED;
				strcpy(temp_str,options[i].name);
			}

			y = options_y + (sz+4)*i;

			width = GRRLIB_PrintfTTF(x, y, ttf_font, temp_str, sz, color);
			if(controller == M4W_WPAD_CONTROLLER &&
			        GRRLIB_PtInRect(x,y, width, sz, ir.x, ir.y) ) {
				msg = buildPopupMsg(ttf_font, sz/1.5, 0, options[i].description);
				color = OPT_SELECTED;
				selected_option = i;
			}
			else {
				msg = NULL;
			}
			if(i == selected_option)
				color = OPT_SELECTED;
			if(msg != NULL) {
				showPopupMsg(DRWM_DFLT, DRWM_DOWN, WHITE, M4W_POPUP_BKR_COLOR, msg);
			}
			GRRLIB_PrintfTTF(x, y, ttf_font, temp_str, sz, color);
		}
		GRRLIB_PrintfTTF(x, options_y + (sz+4) * (sizeof(options)/sizeof(*options) + 1), ttf_font, "Press B to return", 20, M4W_TEXT_COLOR);
		if(controller == M4W_WPAD_CONTROLLER)
			GRRLIB_DrawTile(ir.x, ir.y,pointer, 0, 1, 1, 0xFFFFFFFF, 0);

		if(is_pressed(btn, M4W_BUTTON_UP)) {
			selected_option--;
			if(selected_option < 0)
				selected_option = option_count - 1;
		}
		if(is_pressed(btn, M4W_BUTTON_DOWN)) {
			selected_option++;
			if(selected_option >= option_count)
				selected_option = 0;
		}

		if(is_pressed(btn, M4W_BUTTON_A)) {
			if(selected_option == 0) {
				options[selected_option].flag++;
				if(options[selected_option].flag > 4)
					options[selected_option].flag = 1;
			}
			else {
				options[selected_option].flag = 1 - options[selected_option].flag;
			}
			if(options[1].flag) {
				options[2].flag = 0;
				options[3].flag = 0;
				options[4].flag = 0;
			}
		}

		GRRLIB_Render();
	} while(!is_pressed(btn, M4W_BUTTON_B));

	GRRLIB_FreeTexture(pointer);

	for(i=0; i<option_count; i++) {
		if(options[i].old_flag != options[i].flag)
			return 1;
	}

	return 0;
}

int main(int argc, char *argv[])
{
	char img_path[PATH_MAX];
	char noimg_path[PATH_MAX];
	char pattern[M4W_MAX_INPUT+1] = { '\0' };
	GRRLIB_texImg *img = NULL;
	GRRLIB_texImg *keyb, *gpad, *pointer, *scroll, *cursor;
	game_entry_t *game_list;
	int resx = 640, resy = 480;
	ir_t ir;
	int n_games;
	int pattern_idx = 0;
	int current;
	int start, end;
	bool pointer_flag = true;
	bool show_delete_confirmation = false;
	int control_idx;
	mame4wii_opt_t *m4w_options;

	// Inizializza la grafica
	GRRLIB_Init();

	// inizializza i Wiimote
	WPAD_Init();

	//return data for wii remotes should contain Button Data, Accelerometer, and IR
	WPAD_SetDataFormat(WPAD_CHAN_ALL, WPAD_FMT_BTNS_ACC_IR);
	//set IR resolution to 640 width and 480 height
	WPAD_SetVRes(WPAD_CHAN_ALL, resx, resy);

	// Inizializza (anche) i controller Gamecube
	PAD_Init();

	ttf_font = GRRLIB_LoadTTF(font_ttf, font_ttf_size);
	logo = GRRLIB_LoadTexture(mame4wii_png);
	keyb = GRRLIB_LoadTexture(keyb_png);
	gpad = GRRLIB_LoadTexture(gamepad_png);
	scroll = GRRLIB_LoadTexture(scroll_png);
	cursor = GRRLIB_LoadTexture(cursor_png);
	pointer = GRRLIB_LoadTexture(pointer_png);
	GRRLIB_InitTileSet(pointer, 44, 52, 0);

	GRRLIB_FillScreen(RGBA(0x00,0x00,0x00,0x00));	// black;

	// Check default snap
	snprintf(noimg_path,sizeof(noimg_path),"%s/%s/nosnap.png",M4W_HOMEUSB,M4W_SNAP);
	if(access(noimg_path, R_OK) != 0) {
		snprintf(noimg_path,sizeof(noimg_path),"%s/%s/nosnap.png",M4W_HOME,M4W_SNAP);
	}

	current = 0;
	game_list = initGamelist(&n_games);
	if(argc > 1) {
		game_entry_t *game_found;

		game_found = searchPattern(argv[1],M4W_BYROM);
		if(game_found != NULL) {
			current = game_found - game_list;
		}
	}
	get_interval(current, n_games, &start, &end);

	m4w_options = mame4wii_opt_load();
	options[0].flag = m4w_options->n_inputs;
	options[1].flag = m4w_options->f_gamecube_pad;
	options[2].flag = m4w_options->f_wiimote_joy;
	options[3].flag = m4w_options->f_nunchuck_joy;
	options[4].flag = m4w_options->f_ir_pointer;

	while(1) {
		game_entry_t *game_found = NULL;
		u32 btn;
		int last;
		int input, slide;
		int controller;
		bool confirmation_active = show_delete_confirmation;
		bool selected_game = false;
		bool launch_game = false;

		controller = menu_buttons(&btn, &ir);
		last = current;
		input = 0;
		slide = 0;

		if(confirmation_active) {
			if(is_pressed(btn, M4W_BUTTON_A)) {
				char cfg_path[PATH_MAX];
				char nvram_path[PATH_MAX];
				
				/* Remove .cfg and .nv files */
				
				/* USB */
				snprintf(cfg_path,sizeof(cfg_path),"%s/%s/%s.cfg", M4W_HOMEUSB, M4W_CFG, game_list[current].rom);
				snprintf(nvram_path,sizeof(nvram_path),"%s/%s/%s.nv", M4W_HOMEUSB, M4W_NVRAM, game_list[current].rom);
				if(access(cfg_path,W_OK) == 0)
					unlink(cfg_path);
				if(access(nvram_path,W_OK) == 0)
					unlink(nvram_path);
				
				/* SD */
				snprintf(cfg_path,sizeof(cfg_path),"%s/%s/%s.cfg", M4W_HOME, M4W_CFG, game_list[current].rom);
				snprintf(nvram_path,sizeof(nvram_path),"%s/%s/%s.nv", M4W_HOME, M4W_NVRAM, game_list[current].rom);
				if(access(cfg_path,W_OK) == 0)
					unlink(cfg_path);
				if(access(nvram_path,W_OK) == 0)
					unlink(nvram_path);
				
				show_delete_confirmation = false;
			}
			else if(is_pressed(btn, M4W_BUTTON_B)) {
				show_delete_confirmation = false;
			}
		}
		else {
			// Input
			if(pointer_flag == true && controller == M4W_WPAD_CONTROLLER) {
				if( GRRLIB_PtInRect(M4W_POSKEY_X,M4W_POSKEY_Y, keyb->w, keyb->h, ir.x, ir.y) ) {
					for(int x=0; x<6; x++) {
						for(int y=0; y<8; y++) {
							if(GRRLIB_PtInRect(M4W_POSKEY_X+x*M4W_DIMKEY_X,M4W_POSKEY_Y+y*M4W_DIMKEY_Y, M4W_DIMKEY_X, M4W_DIMKEY_Y, ir.x, ir.y) ) {
								input = input_table[y][x];
							}
						}
					}
				}
			}

			if((pattern_idx > 0) && (input)) {
				game_found = searchPattern(pattern,M4W_BYDESC);
				if(game_found != NULL) {
					current = game_found - game_list;
				}
			}

			if(pointer_flag == true && controller == M4W_WPAD_CONTROLLER) {
				if(GRRLIB_PtInRect(M4W_POSKEY_X-scroll->w,0, scroll->w, 32, ir.x, ir.y) ) {
					slide--;
				}
				else if(GRRLIB_PtInRect(M4W_POSKEY_X-scroll->w,M4W_DIMBAR_Y-32, scroll->w, 32, ir.x, ir.y) ) {
					slide++;
				}
			}

			if(controller == M4W_WPAD_CONTROLLER && current >= start && current < end) {
				char selected_name[64];
				u32 width;
				int row = current - start;

				strncpy(selected_name, game_list[current].desc, sizeof(selected_name)-1);
				selected_name[sizeof(selected_name)-1] = '\0';
				selected_name[M4W_MAXLNAME] = '\0';
				width = GRRLIB_WidthTTF(ttf_font, selected_name, 20);
				selected_game = GRRLIB_PtInRect(4, logo->h + 4 + 24*row, width, 15, ir.x, ir.y);
			}

			if(is_pressed(btn, M4W_BUTTON_A)) {
				if(input) {
					switch(input) {
					case 0:
					case 0x15:
						break;
					case 0x08:
						if(pattern_idx > 0) {
							pattern_idx--;
							pattern[pattern_idx] = '\0';
						}
						break;
					case 0x18:
						pattern_idx=0;
						pattern[pattern_idx] = '\0';
						break;
					default:
						if(pattern_idx < M4W_MAX_INPUT) {
							pattern[pattern_idx] = input;
							pattern_idx++;
							pattern[pattern_idx] = '\0';
						}
						break;
					}
				}
				else if(slide != 0) {
					current += (M4W_MAX_LINES/2)*slide;
				}
				else if(controller == M4W_PAD_CONTROLLER ||
				       (controller == M4W_WPAD_CONTROLLER && (selected_game || pointer_flag == false))) {
					launch_game = true;
				}
			}

			if(is_pressed(btn, M4W_BUTTON_MINUS)) {
				if(controller == M4W_WPAD_CONTROLLER)
					pointer_flag = (pointer_flag == true) ? false : true;
			}

			if(launch_game) {
				char exe_path[PATH_MAX];
				const char *args[2];
				const int nargs=2;
				int err;

				if(! (game_list[current].flags & M4W_FLAGS_CHECKED))
					check_game(&game_list[current]);

				if(M4W_RUNNABLE(game_list[current].flags)) {
					// Run the .dol
					if(game_list[current].flags & M4W_FLAGS_DOLONUSB) {
						snprintf(exe_path,sizeof(exe_path),"%s/%s/%s",M4W_HOMEUSB, M4W_LIBS, game_list[current].exe);
					}
					else {
						snprintf(exe_path,sizeof(exe_path),"%s/%s/%s",M4W_HOME, M4W_LIBS, game_list[current].exe);
					}
					args[0] = "mame4wii";
					args[1] = game_list[current].rom;

#ifdef MAME4WII_LOADER_DEBUG
					while(1) {
						print_ttf(20, 100, M4W_TEXT_COLOR, "exe %s", exe_path);
						print_ttf(20, 130, M4W_TEXT_COLOR, "nargs %d", nargs);
						for(int i=0; i<nargs; i++) {
							print_ttf(20, 160+30*i, M4W_TEXT_COLOR, "args[%d] = %s", i, args[i]);
						}
						GRRLIB_Render();
					}
#endif
					GRRLIB_FillScreen(RGBA(0x00,0x00,0x00,0x00));	// black;
					print_ttf(20, 200, M4W_TEXT_COLOR, "Loading %s...", game_list[current].rom);
					GRRLIB_Render();

					for(int i=0; i<nargs; i++) {
						m4w_debug("arg[%d] = %s\n", i, args[i]);
					}
					err = RunDol(exe_path, nargs, args);
					if(err != 0) {
						m4w_debug("runDOL rtn = %d", err);
						print_ttf(20, 250, M4W_TEXT_COLOR, "runDOL rtn = %d", err);
						GRRLIB_Render();
						sleep(5);
					}
				}
			}

			// Se premiamo home usciamo dal ciclo
			if(is_pressed(btn, M4W_BUTTON_EXIT))
				break;
			else if(is_pressed(btn, M4W_BUTTON_UP)) {
				pattern_idx=0;
				pattern[pattern_idx] = '\0';
				current--;
			}
			else if(is_pressed(btn, M4W_BUTTON_DOWN)) {
				pattern_idx=0;
				pattern[pattern_idx] = '\0';
				current++;
			}
			else if(is_pressed(btn, M4W_BUTTON_LEFT)) {
				pattern_idx=0;
				pattern[pattern_idx] = '\0';
				current += M4W_MAX_LINES;
			}
			else if(is_pressed(btn, M4W_BUTTON_RIGHT)) {
				pattern_idx=0;
				pattern[pattern_idx] = '\0';
				current -= M4W_MAX_LINES;
			}
			else if(is_pressed(btn, M4W_BUTTON_OPTIONS)) {
				if(set_options() == 1) {
					m4w_options->n_inputs = options[0].flag;
					m4w_options->f_gamecube_pad = options[1].flag;
					m4w_options->f_wiimote_joy  = options[2].flag;
					m4w_options->f_nunchuck_joy = options[3].flag;
					m4w_options->f_ir_pointer   = options[4].flag;

					mame4wii_opt_save();
				}
			}
			else if(is_pressed(btn, M4W_BUTTON_HELP)) {
				help();
			}
			else if(is_pressed(btn, M4W_BUTTON_B) &&
			        (controller != M4W_WPAD_CONTROLLER || pointer_flag == false || selected_game)) {
				show_delete_confirmation = true;
			}
		}

		if(current >= n_games)
			current = 0;
		else if(current < 0)
			current = n_games-1;

		if(current != last) {
			get_interval(current, n_games, &start, &end);
			GRRLIB_FreeTexture(img);
			img = NULL;
		}

		show_logo();

		if(controller == M4W_WPAD_CONTROLLER) {
			GRRLIB_DrawImg(M4W_POSKEY_X,M4W_POSKEY_Y,keyb,0,1,1,0xffffffff);
			GRRLIB_DrawImg(M4W_POSKEY_X-scroll->w,0,scroll,0,1,1, (slide != 0) ? 0xffffffff : 0xffffff8f);
			GRRLIB_PrintfTTF(M4W_POSKEY_X+10, M4W_POSKEY_Y+10, ttf_font, pattern, 20,
			                 (game_found == NULL) ? M4W_CRASH_COLOR : M4W_GAMES_COLOR);
		}
		else if(controller == M4W_PAD_CONTROLLER) {
			GRRLIB_DrawImg(M4W_POSKEY_X,M4W_POSKEY_Y,gpad,0,1,1,0xffffffff);
			GRRLIB_PrintfTTF(M4W_POSKEY_X+8, M4W_POSKEY_Y+160, ttf_font, "A: Start game", 16, M4W_TEXT_COLOR);
			GRRLIB_PrintfTTF(M4W_POSKEY_X+8, M4W_POSKEY_Y+180, ttf_font, "B: Delete config", 16, M4W_TEXT_COLOR);
			GRRLIB_PrintfTTF(M4W_POSKEY_X+8, M4W_POSKEY_Y+200, ttf_font, "UP/DOWN: Select game", 16, M4W_TEXT_COLOR);
			GRRLIB_PrintfTTF(M4W_POSKEY_X+8, M4W_POSKEY_Y+220, ttf_font, "LEFT +16 / RIGHT -16", 16, M4W_TEXT_COLOR);
			GRRLIB_PrintfTTF(M4W_POSKEY_X+8, M4W_POSKEY_Y+240, ttf_font, "X: Options", 16, M4W_TEXT_COLOR);
			GRRLIB_PrintfTTF(M4W_POSKEY_X+8, M4W_POSKEY_Y+260, ttf_font, "Y: Help", 16, M4W_TEXT_COLOR);
			GRRLIB_PrintfTTF(M4W_POSKEY_X+8, M4W_POSKEY_Y+280, ttf_font, "START: Exit", 16, M4W_TEXT_COLOR);
		}
		GRRLIB_DrawImg(M4W_POSKEY_X-cursor->w,6+((M4W_DIMBAR_Y-24)/(n_games+1))*current,cursor,0,1,1, 0xffffffff);

		for(int i=start, j=0; i<end; i++, j++) {
			if((i >= 0) && (i < n_games)) {
				char cut_name[64];
				u32 width;
				u32 color;

				strncpy(cut_name, game_list[i].desc, sizeof(cut_name)-1);
#if 0
				sprintf(cut_name,"%x %s", game_list[i].flags, game_list[i].desc);
#endif
				cut_name[M4W_MAXLNAME] = '\0';	// Trunk the name, if needed

				if(! (game_list[i].flags & M4W_FLAGS_CHECKED))
					check_game(&game_list[i]);

				if(game_list[i].flags & M4W_FLAGS_CRASHED) {
					color = M4W_CRASH_COLOR;
				}
				else if(game_list[i].flags & M4W_FLAGS_ROMMISSING) {
					color = M4W_MISSING_COLOR;
				}
				else if(game_list[i].flags & M4W_FLAGS_DOLMISSING) {
					color = M4W_NOLIB_COLOR;
				}
				else if(game_list[i].flags & M4W_FLAGS_NOTWORKING) {
					color = M4W_NOTWORK_COLOR;
				}
				else if(game_list[i].flags & M4W_FLAGS_TOOBIG) {
					color = M4W_CRASH_COLOR;
				}
				else {
					color = M4W_GAMES_COLOR;
				}

				if(i == current)
					color = M4W_CURRENT_COLOR;

				width = GRRLIB_PrintfTTF(4, logo->h + 4 + 24*j, ttf_font, cut_name, 20, color);
				if(!confirmation_active && !show_delete_confirmation &&
				        pointer_flag == true && controller == M4W_WPAD_CONTROLLER) {
					if( GRRLIB_PtInRect(4,logo->h + 4 + 24*j, width, 15, ir.x, ir.y) ) {
						current = i;
						GRRLIB_FreeTexture(img);
						img = NULL;
					}
				}
			}
		}

		if(img == NULL) {
			if(game_list[current].flags & M4W_FLAGS_PNGONUSB)
				snprintf(img_path,sizeof(img_path),"%s/%s/%s.png", M4W_HOMEUSB, M4W_SNAP, game_list[current].rom);
			else if(game_list[current].flags & M4W_FLAGS_PNGONSD)
				snprintf(img_path,sizeof(img_path),"%s/%s/%s.png", M4W_HOME, M4W_SNAP, game_list[current].rom);
			else
				snprintf(img_path,sizeof(img_path),noimg_path);

			img = GRRLIB_LoadTextureFromFile(img_path);
		}
		GRRLIB_DrawImg(M4W_POSKEY_X,0,img,0,1,1,0xffffffff);

		if(game_list[current].flags & M4W_CONTROL_JOY)
			control_idx	= 1;
		else if(game_list[current].flags & M4W_CONTROL_DIAL)
			control_idx	= 4;
		else if(game_list[current].flags & M4W_CONTROL_LIGHTGUN)
			control_idx	= 3;
		else if(game_list[current].flags & M4W_CONTROL_PADDLE)
			control_idx	= 5;
		else if(game_list[current].flags & M4W_CONTROL_PEDAL)
			control_idx	= 6;
		else if(game_list[current].flags & M4W_CONTROL_STICK)
			control_idx	= 2;
		else if(game_list[current].flags & M4W_CONTROL_TRACKBALL)
			control_idx	= 7;
		else
			control_idx	= 8;

		GRRLIB_DrawTile(M4W_POSKEY_X,0,pointer, 0, 0.7, 0.7, 0xFFFFFFFF, control_idx);
		if(game_list[current].flags & M4W_FLAGS_BADSOUND) {
			const f32 icon_scale = 0.5f;
			const f32 icon_margin = 4.0f;
			const f32 icon_width = pointer->tilew * icon_scale;
			const f32 icon_height = pointer->tileh * icon_scale;
			f32 icon_x = M4W_POSKEY_X + img->w - icon_width - icon_margin;
			f32 icon_y = img->h - icon_height - icon_margin;

			if(icon_x + icon_width > rmode->fbWidth)
				icon_x = rmode->fbWidth - icon_width - icon_margin;

			GRRLIB_DrawTile(icon_x, icon_y, pointer, 0, icon_scale, icon_scale, 0xFFFFFFFF, 9);
		}

		//	print_ttf(20, 400, M4W_TEXT_COLOR, "input = %d idx = %d (%s)", input, pattern_idx, pattern);
		//	print_ttf(20, 400, M4W_TEXT_COLOR, "argc = %d argv = <%s>", argc, (argc > 1) ? argv[1] : "empty");
		if(!confirmation_active && !show_delete_confirmation &&
		        controller == M4W_WPAD_CONTROLLER && pointer_flag == true)
			GRRLIB_DrawTile(ir.x, ir.y,pointer, 0, 1, 1, (input || slide) ? 0xFF0000FF : 0xFFFFFFFF, 0);
		if(show_delete_confirmation)
			show_game_config_delete_confirmation(game_list[current].desc);
		GRRLIB_Render();  // Aggiorniamo lo schermo
	}

	GRRLIB_Exit(); // Rilasciamo la memoria

	exit(0);  // Usa exit per uscire dal programma (non usare return nel main)
}
