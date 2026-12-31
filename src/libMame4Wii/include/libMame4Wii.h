/**
 * @file  hblauncher.h
 * @brief hb_launcher — API pubblica
 *
 * Unico header da includere per usare la libreria.
 *
 * Uso tipico:
 * @code
 *   #include <hblauncher.h>
 *
 *   // Lancia con argomenti espliciti
 *   const char *args[] = { "sd:/apps/mioapp/boot.dol", "counter=1" };
 *   RunDol("sd:/apps/mioapp/boot.dol", 2, args);
 *
 *   // Lancia senza argomenti extra (argv[0] = path automatico)
 *   RunDol("sd:/apps/mioapp/boot.dol", 0, NULL);
 * @endcode
 *
 * Estratto da USB Loader GX Enhanced.
 */

#ifndef _LIBMAME4WII_H_
#define _LIBMAME4WII_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Carica un file .dol o .elf dal filesystem e lo avvia.
 *
 * Il path viene sempre passato come argv[0]. Gli argomenti in argv
 * vengono passati al programma nell'ordine fornito.
 *
 * Se argc <= 0 o argv == NULL, viene costruito automaticamente un
 * argv contenente solo il path come argv[0].
 *
 * @param path  Percorso completo del file (es. "sd:/apps/mioapp/boot.dol")
 * @param argc  Numero di elementi in argv
 * @param argv  Array di stringhe degli argomenti (argv[0] = path per convenzione)
 * @return      -1 se il file non può essere aperto; altrimenti non ritorna.
 */
int RunDol(const char *path, int argc, const char **argv);

/**
 * Restituisce la stringa di versione della libreria (es. "7.0").
 */
const char *get_hblauncher_version(void);

/** Title ID: UNEO forwarder (priorità massima nel "return to") */
#define HBL_TID_UNEO    0x00010001554E454FULL
/** Title ID: ULNR forwarder */
#define HBL_TID_ULNR    0x00010001554C4E52ULL
/** Title ID: IDCL forwarder */
#define HBL_TID_IDCL    0x000100014944434CULL
/** Title ID: HBC versione attuale */
#define HBL_TID_HBC     0x000100014F484243ULL
/** Title ID: HBC versione "LULZ" */
#define HBL_TID_LULZ    0x000100014C554C5AULL
/** Title ID: HBC versione 1.0.7 */
#define HBL_TID_HBC107  0x00010001AF1BF516ULL
/** Title ID: HBC versione "JODI" */
#define HBL_TID_JODI    0x000100014A4F4449ULL
/** Title ID: HBC versione "HAXX" */
#define HBL_TID_HAXX    0x0001000148415858ULL
/** Title ID: Menu di sistema Wii */
#define HBL_TID_SYSMENU 0x0000000100000002ULL

#define MAME4WII_OPTIONS		"mame4wii.ini"
#define MAME4WII_RESERVEDCODE	0xC0DE

typedef struct {
	uint16_t reserved;
	uint8_t n_inputs;		/* Number of joy/wiimote to manage */ 
	uint8_t f_gamecube_pad;	/* Replaces Wiimote/Nunchuck input with the GameCube PAD. Wiimote is automatically disabled. */
	uint8_t f_wiimote_joy;	/* Simulates rotational axes for vector-based games (e.g., Asteroids) using the Wiimote’s directional pad instead of requiring the Nunchuck. */
	uint8_t f_nunchuck_joy;	/* Maps all controls to the Nunchuck and disables Wiimote input. */
	uint8_t f_ir_pointer;	/* Disable Wiimote IR input */
} mame4wii_opt_t;

extern mame4wii_opt_t *mame4wii_opt_load(void);
extern int mame4wii_opt_save(void);


#ifdef __cplusplus
}
#endif

#endif /* _LIBMAME4WII_H_ */
