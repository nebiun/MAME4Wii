#ifndef _LSTUB_H_
#define _LSTUB_H_

#include <gctypes.h>

/**
 * Imposta il title ID di "ritorno" nello stub HBC.
 * Viene chiamato dal launcher prima di avviare l'homebrew in modo che,
 * quando l'homebrew esce, il Wii torni al canale indicato.
 *
 * @param reqID  Title ID a 64 bit del canale di destinazione
 * @return       1 se riuscito, 0 se lo stub non è disponibile, -69 se il title non esiste
 */
s32 Set_Stub(u64 reqID);

/**
 * Carica lo stub HBC default in RAM a 0x80001800.
 * Per default punta a 0x00010001/UNEO.
 */
void loadStub(void);

/**
 * @return  1 se lo stub è disponibile, 0 altrimenti
 */
u8 hbcStubAvailable(void);

/**
 * Restituisce un title ID valido verso cui tornare dopo l'uscita dall'homebrew.
 * Priorità: UNEO → ULNR → IDCL → HBC (varie versioni) → System Menu
 *
 * @param onlyHBC  Se != 0, considera solo le varianti HBC (salta UNEO/ULNR/IDCL)
 * @return         Title ID a 64 bit
 */
u64 returnTo(int onlyHBC);

#endif /* _LSTUB_H_ */
