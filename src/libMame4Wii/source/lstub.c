/**
 * lstub.c
 *
 * Gestione dello stub HBC per il meccanismo "return to".
 * Estratto da USB Loader GX Enhanced (originale di giantpune).
 *
 * Lo stub viene caricato a 0x80001800 prima del lancio dell'homebrew.
 * Quando l'homebrew termina, il Wii usa lo stub per tornare al canale
 * configurato (HBC, UNEO, menu di sistema, ecc.).
 */

#include <string.h>
#include <ogcsys.h>
#include <malloc.h>
#include <stdio.h>
#include <gccore.h>

#include "../include/lstub.h"

/* Header generato da bin2o sul file data/stub.bin.
 * Dichiara: extern const u8 stub_bin[]; extern const u32 stub_bin_size; */
#include "stub_bin.h"

/* -------------------------------------------------------------------------
 * Elenco dei title ID noti verso cui tornare (in ordine di priorità)
 * ------------------------------------------------------------------------- */
#define TID_UNEO    0x00010001554E454FULL   /* UNEO  — forwarder universale  */
#define TID_ULNR    0x00010001554C4E52ULL   /* ULNR  — forwarder alternativo */
#define TID_IDCL    0x000100014944434CULL   /* IDCL  — forwarder alternativo */
#define TID_OHBC    0x000100014F484243ULL   /* HBC   — versione attuale      */
#define TID_LULZ    0x000100014C554C5AULL   /* HBC   — versione "LULZ"       */
#define TID_107     0x00010001AF1BF516ULL   /* HBC   — versione 1.0.7        */
#define TID_JODI    0x000100014A4F4449ULL   /* HBC   — versione "JODI"       */
#define TID_HAXX    0x0001000148415858ULL   /* HBC   — versione "HAXX"       */
#define TID_SYSMENU 0x100000002ULL          /* Menu di sistema Wii           */

/* -------------------------------------------------------------------------
 * Verifica se un title è installato via ES
 * ------------------------------------------------------------------------- */

static int TitleExists(u64 tid)
{
    u32 views = 0;
    return (ES_GetNumTicketViews(tid, &views) >= 0 && views > 0);
}

/* -------------------------------------------------------------------------
 * Implementazione pubblica
 * ------------------------------------------------------------------------- */

void loadStub(void)
{
    char *stubLoc = (char *)0x80001800;
    memcpy(stubLoc, stub_bin, stub_bin_size);
    DCFlushRange(stubLoc, stub_bin_size);
}

u8 hbcStubAvailable(void)
{
    const char *sig = (const char *)0x80001804;
    return (strncmp(sig, "STUBHAXX", 8) == 0) ? 1 : 0;
}

s32 Set_Stub(u64 reqID)
{
    char *stub;

    if (!hbcStubAvailable())
        return 0;

    if (!TitleExists(reqID))
        return -69;

    stub = (char *)0x80002662;

    stub[0]  = (char)((u8)(reqID >> 56));  /* TITLE_7 */
    stub[1]  = (char)((u8)(reqID >> 48));  /* TITLE_6 */
    stub[4]  = (char)((u8)(reqID >> 24));  /* TITLE_3 */
    stub[5]  = (char)((u8)(reqID >> 16));  /* TITLE_2 */
    stub[8]  = (char)((u8)(reqID >> 40));  /* TITLE_5 */
    stub[9]  = (char)((u8)(reqID >> 32));  /* TITLE_4 */
    stub[12] = (char)((u8)(reqID >> 8));   /* TITLE_1 */
    stub[13] = (char)((u8)(reqID));        /* byte basso */

    DCFlushRange(stub, 0x10);
    return 1;
}

u64 returnTo(int onlyHBC)
{
    if (!onlyHBC)
    {
        if (TitleExists(TID_UNEO)) return TID_UNEO;
        if (TitleExists(TID_ULNR)) return TID_ULNR;
        if (TitleExists(TID_IDCL)) return TID_IDCL;
    }

    if (TitleExists(TID_OHBC)) return TID_OHBC;
    if (TitleExists(TID_LULZ)) return TID_LULZ;
    if (TitleExists(TID_107))  return TID_107;
    if (TitleExists(TID_JODI)) return TID_JODI;
    if (TitleExists(TID_HAXX)) return TID_HAXX;

    return TID_SYSMENU;
}
