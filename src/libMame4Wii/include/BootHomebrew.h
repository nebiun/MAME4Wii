#ifndef _BOOTHOMEBREW_H_
#define _BOOTHOMEBREW_H_

#include <gctypes.h>

/**
 * Carica un file .dol o .elf dal filesystem e lo esegue.
 * Aggiunge automaticamente il filepath come primo argomento argv.
 * @param filepath  Percorso completo del file (es. "sd:/apps/mioapp/boot.dol")
 * @return          -1 se il file non può essere aperto, altrimenti non ritorna.
 */
int BootHomebrew(const char *filepath);

/**
 * Esegue il binario già presente nel buffer interno (caricato via CopyHomebrewMemory).
 * @return  -1 se il buffer è vuoto, altrimenti non ritorna.
 */
int BootHomebrewFromMem(void);

/**
 * Copia dati nel buffer homebrew a partire da un certo offset.
 * Da usare per caricare il binario a blocchi (es. da rete).
 * @param data  Puntatore al blocco di dati
 * @param pos   Offset nel buffer di destinazione
 * @param len   Dimensione del blocco
 * @return      1
 */
int CopyHomebrewMemory(u8 *data, u32 pos, u32 len);

/**
 * Aggiunge una stringa agli argomenti argv passati all'homebrew.
 * Il primo argomento è tipicamente il filepath dell'eseguibile.
 */
void AddBootArgument(const char *argv);

/**
 * Versione con lunghezza esplicita (per stringhe non null-terminated).
 */
void AddBootArgumentN(const char *argv, unsigned int size);

/**
 * Resetta il buffer homebrew e svuota la lista degli argomenti.
 * Chiamare prima di ricaricare un nuovo eseguibile.
 */
void FreeHomebrewBuffer(void);

#endif /* _BOOTHOMEBREW_H_ */
