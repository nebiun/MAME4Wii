/**
 * BootHomebrew.c
 *
 * Motore di lancio per homebrew Wii (.dol / .elf).
 * Estratto da USB Loader GX Enhanced.
 *
 * Interfaccia pubblica: RunDol(path, argc, argv)
 *
 * Flusso:
 *  1. Carica il binario nel buffer a EXECUTE_ADDR (0x92000000)
 *  2. Copia app_booter.bin a BOOTER_ADDR (0x93000000)
 *  3. Costruisce la struttura __argv a ARGS_ADDR (0x93200000)
 *  4. Disconnette i Wiimote e chiude WPAD
 *  5. Imposta lo stub HBC per il "return to"
 *  6. Salta al booter che esegue il .dol/.elf
 */

#include <gccore.h>
#include <ogcsys.h>
#include <wiiuse/wpad.h>
#include <stdio.h>
#include <string.h>
#include <ogc/machine/processor.h>

#include "../include/lstub.h"
#include "app_booter_bin.h"

/* -------------------------------------------------------------------------
 * Layout di memoria
 * ------------------------------------------------------------------------- */
#define EXECUTE_ADDR  ((u8 *)0x92000000)
#define BOOTER_ADDR   ((u8 *)0x93000000)
#define ARGS_ADDR     ((u8 *)0x93200000)

#define MAX_ARGS      32
#define MAX_ARG_LEN   512

typedef void (*entrypoint)(void);

extern void __exception_closeall(void) __attribute__((weak));

/* -------------------------------------------------------------------------
 * Versione
 * ------------------------------------------------------------------------- */
const char *get_hblauncher_version(void)
{
    return "7.0";
}

/* -------------------------------------------------------------------------
 * Rilevamento formato binario
 * ------------------------------------------------------------------------- */
static int IsDollZ(const u8 *buf)
{
    return (buf[0x100] == 0x3C);
}

static int IsSpecialELF(const u8 *buf)
{
    return (*(const u32 *)buf == 0x7F454C46 && buf[0x24] == 0);
}

/* -------------------------------------------------------------------------
 * Costruzione della struttura __argv
 * ------------------------------------------------------------------------- */
static void SetupARGV(int argc, const char **argv)
{
    struct __argv *args = (struct __argv *)ARGS_ADDR;
    char *cmdline = (char *)ARGS_ADDR + sizeof(struct __argv);
    u32 i, pos, stringlength;

    memset(args, 0, sizeof(struct __argv));
    args->argvMagic = ARGV_MAGIC;

    stringlength = 1;
    for (i = 0; i < (u32)argc; i++)
        stringlength += (u32)strlen(argv[i]) + 1;

    args->length      = stringlength;
    args->commandLine = cmdline;

    pos = 0;
    for (i = 0; i < (u32)argc; i++)
    {
        u32 slen = (u32)strlen(argv[i]) + 1;
        memcpy(cmdline + pos, argv[i], slen);
        pos += slen;
    }
    cmdline[stringlength - 1] = '\0';

    args->argc     = (u32)argc;
    args->argv     = &args->commandLine;
    args->endARGV  = args->argv + 1;

    DCFlushRange(ARGS_ADDR, sizeof(struct __argv) + stringlength);
}

/* -------------------------------------------------------------------------
 * RunAppbooter — cuore del lancio
 * ------------------------------------------------------------------------- */
static int RunAppbooter(u8 *buffer, u32 size, int argc, const char **argv)
{
    entrypoint entry;
    u32 level, i;

    /* --- 1. Ricarica IOS 58 --- */
    if (IOS_GetVersion() != 58)
        IOS_ReloadIOS(58);

    /* --- 2. Flush cache del binario homebrew --- */
    DCFlushRange(buffer, size);
    ICInvalidateRange(buffer, size);

    /* --- 3. Installa app_booter.bin --- */
    memcpy(BOOTER_ADDR, app_booter_bin, app_booter_bin_size);
    DCFlushRange(BOOTER_ADDR, app_booter_bin_size);
    ICInvalidateRange(BOOTER_ADDR, app_booter_bin_size);

    entry = (entrypoint)BOOTER_ADDR;

    /* --- 4. Costruisce argv (solo DOL/ELF standard) --- */
    if (!IsDollZ(buffer) && !IsSpecialELF(buffer))
        SetupARGV(argc, argv);

    /* --- 5. Stub HBC --- */
    loadStub();
    Set_Stub(returnTo(0));

    /* --- 6. Disconnetti Wiimote, chiudi WPAD, poi SYS_SHUTDOWN --- */
    for (i = 0; i < WPAD_MAX_WIIMOTES; i++)
    {
        if (WPAD_Probe(i, NULL) >= 0)
            WPAD_Disconnect(i);
    }
    WPAD_Shutdown();

    SYS_ResetSystem(SYS_SHUTDOWN, 0, 0);
    level = IRQ_Disable();
    if (__exception_closeall)
        __exception_closeall();
    entry();
    IRQ_Restore(level);

    return 0;
}

/* -------------------------------------------------------------------------
 * API pubblica
 * ------------------------------------------------------------------------- */

/**
 * Carica un file .dol o .elf dal filesystem e lo avvia.
 *
 * @param path  Percorso del file (es. "sd:/apps/mioapp/boot.dol")
 * @param argc  Numero di argomenti in argv (0 = nessun argomento extra)
 * @param argv  Argomenti da passare al programma. argv[0] è convenzionalmente
 *              il path dell'eseguibile: se NULL o argc==0, viene usato path.
 * @return      -1 se il file non può essere aperto; altrimenti non ritorna.
 */
int RunDol(const char *path, int argc, const char **argv)
{
    static u8  *buffer = (u8 *)0x92000000;
    static char argv0_buf[MAX_ARG_LEN];

    /* Argomenti locali: argv[0] = path se non fornito */
    const char **effective_argv = argv;
    int          effective_argc = argc;

    static const char *default_argv[1];

    if (argc <= 0 || argv == NULL)
    {
        strncpy(argv0_buf, path, MAX_ARG_LEN - 1);
        argv0_buf[MAX_ARG_LEN - 1] = '\0';
        default_argv[0]  = argv0_buf;
        effective_argv   = default_argv;
        effective_argc   = 1;
    }

    /* Carica il file */
    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;

    fseek(f, 0, SEEK_END);
    u32 filesize = (u32)ftell(f);
    rewind(f);

    if (fread(buffer, 1, filesize, f) != filesize)
    {
        fclose(f);
        return -1;
    }
    fclose(f);

    return RunAppbooter(buffer, filesize, effective_argc, effective_argv);
}
