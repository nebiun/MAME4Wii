/* MAME4WII
 *
 */
#include <grrlib.h>

#define M4W_HOME			"sd:/mame4wii"
#define M4W_HOMEUSB			"usb:/mame4wii"
#define	M4W_LIBS			"libs"
#define M4W_LOGDIR			"logs"
#define M4W_CRASHDIR		"crash"
#define	M4W_ROMS			"roms"
#define	M4W_SNAP			"snap"
#define	M4W_CFG				"cfg"
#define	M4W_NVRAM			"nvram"
#define M4W_BYDESC	1
#define M4W_BYROM	2

#define M4W_TEXT_HEIGHT		20

#define M4W_POPUP_BKR_COLOR	0x3999CFFF		// Azzurro mame
#define M4W_TEXT_COLOR		0xFFFFFFFF		// Bianco
#define M4W_GAMES_COLOR		0x00FF00FF		// Verde
#define M4W_NOTWORK_COLOR	0x0000FFFF		// Blu
#define M4W_CRASH_COLOR		0xFF0000FF		// Rosso
#define M4W_CURRENT_COLOR	0xFFFFFFFF		// Bianco
#define M4W_MISSING_COLOR	0xFFA500FF		// Arancione
#define M4W_NOLIB_COLOR		0xFFFF00FF		// Giallo
#define M4W_SELECT_COLOR	0x00FFFFFF		// Ciano (azzurro)

#define M4W_FLAGS_WORKING		0x00000000
#define M4W_FLAGS_ROMMISSING	0x00000001
#define M4W_FLAGS_NOTWORKING	0x00000002
#define M4W_FLAGS_DOLMISSING	0x00000004
#define M4W_FLAGS_TOOBIG		0x00000008
#define M4W_FLAGS_CHECKED		0x00000010
#define M4W_FLAGS_CRASHED		0x00000020
#define M4W_FLAGS_BADSOUND		0x00000040
#define M4W_FLAGS_NEEDCHD		0x00000080
#define M4W_FLAGS_ROMONUSB		0x00000100
#define M4W_FLAGS_DOLONUSB		0x00000200
#define M4W_FLAGS_PNGONUSB		0x00000400
#define M4W_FLAGS_PNGONSD		0x00000800
#define M4W_FLAGS_DIAL			0x00010000
#define M4W_FLAGS_DBLJOY2WAY	0x00020000
#define M4W_FLAGS_DBLJOY4WAY	0x00040000
#define M4W_FLAGS_DBLJOY8WAY	0x00080000
#define M4W_FLAGS_JOY2WAY		0x00100000
#define M4W_FLAGS_JOY4WAY		0x00200000
#define M4W_FLAGS_JOY8WAY		0x00400000
#define M4W_FLAGS_LIGHTGUN		0x00800000
#define M4W_FLAGS_PADDLE		0x01000000
#define M4W_FLAGS_PEDAL			0x02000000
#define M4W_FLAGS_STICK			0x04000000
#define M4W_FLAGS_TRACKBALL		0x08000000
#define M4W_FLAGS_VDBLJOY2WAY	0x10000000
#define M4W_FLAGS_VJOY2WAY		0x20000000
#define M4W_FLAGS_VDIAL			0x40000000
// IPT_POSITIONAL seawolf,spcenctr,sspeedr,seawolf2
// IPT_POSITIONAL_V dogpatch
// IPT_PADDLE_V destroyr
// solo tasti: cshift,fieldday,recordbr,neckneck,trackfld,hyperspt,88games,canyon
//             asteroid,astdelux,runaway,toobin,goldmedl,hotpinbl,galspnbl,speedbal
//             mole,d9final,gcpinbal,ripribit,cfarm,bmcbowl,pkscram,pasha2

#define M4W_CONTROL_SINGLEJOY	(M4W_FLAGS_JOY2WAY|M4W_FLAGS_JOY4WAY|M4W_FLAGS_JOY8WAY|M4W_FLAGS_VJOY2WAY)
#define M4W_CONTROL_DOUBLEJOY	(M4W_FLAGS_DBLJOY2WAY|M4W_FLAGS_DBLJOY4WAY|M4W_FLAGS_DBLJOY8WAY| M4W_FLAGS_VDBLJOY2WAY)

#define M4W_CONTROL_JOY			(M4W_CONTROL_SINGLEJOY|M4W_CONTROL_DOUBLEJOY)
#define M4W_CONTROL_DIAL		(M4W_FLAGS_DIAL|M4W_FLAGS_VDIAL)
#define M4W_CONTROL_LIGHTGUN	(M4W_FLAGS_LIGHTGUN)
#define M4W_CONTROL_PADDLE		(M4W_FLAGS_PADDLE)	
#define M4W_CONTROL_PEDAL		(M4W_FLAGS_PEDAL)		
#define M4W_CONTROL_STICK		(M4W_FLAGS_STICK)		
#define M4W_CONTROL_TRACKBALL   (M4W_FLAGS_TRACKBALL)
	
#define M4W_RUNNABLE(x)		(((x) & (M4W_FLAGS_ROMMISSING|M4W_FLAGS_DOLMISSING)) == 0)  
#define M4W_HASSNAP(x)		(((x) & (M4W_FLAGS_PNGONUSB|M4W_FLAGS_PNGONUSB)) == 0) 

typedef struct {
	const char *rom;
	const char *desc;
	const char *exe;
	u32 flags;
} game_entry_t;

extern void m4w_debug(const char *format, ...);
extern game_entry_t *initGamelist(int *n_games);
extern game_entry_t *searchPattern(const char *pattern, int type);
extern int check_game(game_entry_t *p);
extern void print_ttf(int x, int y, const u32 color, const char *format, ...);
extern void show_logo(void);
