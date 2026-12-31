# hb_launcher — Homebrew Launcher (estratto da USB Loader GX Enhanced)

Libreria statica C per il lancio di file homebrew (`.dol` / `.elf`) su Wii,
estratta da USB Loader GX Enhanced.

## Struttura

```
hb_launcher/
├── include/
│   ├── BootHomebrew.h   — API pubblica di lancio
│   └── lstub.h          — API stub HBC (ritorno al canale dopo l'uscita)
├── source/
│   ├── BootHomebrew.c   — Motore di lancio principale (RunAppbooter)
│   └── lstub.c          — Stub HBC / meccanismo "return to"
├── data/
│   ├── app_booter.bin   — Booter PPC standalone (parsing DOL/ELF + jump)
│   └── stub.bin         — Stub HBC caricato a 0x80001800
├── lib/
│   └── libhblauncher.a  — Archivio statico prodotto dal build
└── Makefile
```

## Come funziona

```
BootHomebrew(path)  /  BootHomebrewFromMem()
        │
        └─► RunAppbooter()
                ├─ Ricarica IOS 58
                ├─ Flush cache del binario homebrew (0x92000000)
                ├─ Copia app_booter.bin a 0x93000000
                ├─ Costruisce struct __argv a 0x93200000 (DOL/ELF standard)
                ├─ loadStub() → copia stub.bin a 0x80001800
                ├─ Set_Stub(returnTo(0)) → configura il title di ritorno
                ├─ SYS_ResetSystem / IRQ_Disable / __exception_closeall
                └─ Salta a 0x93000000 → app_booter esegue il .dol/.elf
```

## Layout di memoria

| Indirizzo    | Contenuto                          |
|--------------|------------------------------------|
| `0x80001800` | stub HBC (`stub.bin`)              |
| `0x92000000` | binario homebrew da eseguire       |
| `0x93000000` | `app_booter.bin`                   |
| `0x93200000` | struttura `__argv`                 |

## API pubblica

### BootHomebrew.h

```c
// Carica un .dol/.elf dal filesystem e lo avvia.
// Aggiunge automaticamente il filepath come primo argomento argv.
int  BootHomebrew(const char *filepath);

// Avvia il binario già presente nel buffer interno (caricato via CopyHomebrewMemory).
int  BootHomebrewFromMem(void);

// Copia un blocco di dati nel buffer homebrew a partire dall'offset pos.
int  CopyHomebrewMemory(u8 *data, u32 pos, u32 len);

// Aggiunge un argomento argv (stringa null-terminated).
void AddBootArgument(const char *argv);

// Aggiunge un argomento argv con lunghezza esplicita.
void AddBootArgumentN(const char *argv, unsigned int size);

// Resetta il buffer homebrew e svuota la lista argomenti.
void FreeHomebrewBuffer(void);
```

### lstub.h

```c
// Carica stub.bin in RAM a 0x80001800.
void loadStub(void);

// Restituisce 1 se lo stub è disponibile (firma "STUBHAXX" a 0x80001804).
u8   hbcStubAvailable(void);

// Imposta il title ID di ritorno nello stub.
// Ritorna: 1 = ok, 0 = stub non disponibile, -69 = title non installato.
s32  Set_Stub(u64 reqID);

// Restituisce il primo title ID disponibile verso cui tornare.
// Priorità: UNEO → ULNR → IDCL → HBC (varie versioni) → System Menu.
// onlyHBC != 0 salta UNEO/ULNR/IDCL e considera solo le varianti HBC.
u64  returnTo(int onlyHBC);
```

## Formati supportati

- **DOL standard** — con costruzione di `__argv`
- **ELF standard** — con costruzione di `__argv`
- **DollZ** (DOL compresso, firma `0x3C` a offset `0x100`) — senza `__argv`
- **ELF speciale** (senza `e_entry`) — senza `__argv`

## Title ID di ritorno supportati

| Costante     | Title ID             | Descrizione                  |
|--------------|----------------------|------------------------------|
| `TID_UNEO`   | `0001000155 4E454F`  | UNEO forwarder (priorità 1)  |
| `TID_ULNR`   | `00010001554C4E52`   | ULNR forwarder               |
| `TID_IDCL`   | `000100014944434C`   | IDCL forwarder               |
| `TID_OHBC`   | `000100014F484243`   | HBC versione attuale         |
| `TID_LULZ`   | `000100014C554C5A`   | HBC versione "LULZ"          |
| `TID_107`    | `00010001AF1BF516`   | HBC versione 1.0.7           |
| `TID_JODI`   | `000100014A4F4449`   | HBC versione "JODI"          |
| `TID_HAXX`   | `0001000148415858`   | HBC versione "HAXX"          |
| `TID_SYSMENU`| `0000000100000002`   | Menu di sistema Wii          |

## Build

Prerequisiti:
- devkitPPC + libogc installati
- `DEVKITPPC` e `DEVKITPRO` impostati nell'ambiente MSYS2

```bash
make        # produce lib/libhblauncher.a
make clean  # rimuove build/ e lib/
```

## Integrazione nel proprio progetto

Nel Makefile del progetto aggiungere:

```makefile
LIBS    += -lhblauncher
LIBDIRS += <percorso>/hb_launcher/lib
INCLUDE += -iquote <percorso>/hb_launcher/include
```

## Dipendenze libogc

- `IOS_GetVersion`, `IOS_ReloadIOS`
- `DCFlushRange`, `ICInvalidateRange`
- `IRQ_Disable`, `IRQ_Restore`
- `SYS_ResetSystem`
- `ES_GetNumTicketViews`
- `__exception_closeall` (simbolo assembler interno libogc)

## Esempio: self-relaunch con contatore progressivo

L'homebrew legge il contatore da `argv[1]` (passato al lancio precedente),
lo incrementa, lo mostra a schermo e rilancia se stesso passando il nuovo valore.
Al primo avvio `argc < 2` quindi il contatore parte da 0.

```c
/*
 * main.c — esempio self-relaunch con contatore progressivo
 *
 * argv[0] = "sd:/apps/miaapp/boot.dol"  (aggiunto automaticamente da BootHomebrew)
 * argv[1] = "<n>"                        (contatore, passato esplicitamente)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <gccore.h>
#include <wiiuse/wpad.h>

#include <hblauncher.h>

#define APP_PATH  "sd:/apps/miaapp/boot.dol"

/* Inizializzazione minimale video + input */
static void *xfb = NULL;
static GXRModeObj *rmode = NULL;

static void init_video(void)
{
    VIDEO_Init();
    rmode = VIDEO_GetPreferredMode(NULL);
    xfb   = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
    console_init(xfb, 20, 20, rmode->fbWidth, rmode->xfbHeight,
                 rmode->fbWidth * VI_DISPLAY_PIX_SZ);
    VIDEO_Configure(rmode);
    VIDEO_SetNextFramebuffer(xfb);
    VIDEO_SetBlack(FALSE);
    VIDEO_Flush();
    VIDEO_WaitVSync();
}

int main(int argc, char *argv[])
{
    init_video();
    WPAD_Init();

    /* Legge il contatore dall'argomento precedente, oppure parte da 0 */
    int counter = (argc >= 2) ? atoi(argv[1]) : 0;

    printf("\n  hblauncher self-relaunch demo\n");
    printf("  --------------------------------\n");
    printf("  Contatore: %d\n\n", counter);
    printf("  [A]  Rilancia (counter = %d)\n", counter + 1);
    printf("  [HOME] Esci\n\n");

    while (1)
    {
        WPAD_ScanPads();
        u32 held = WPAD_ButtonsDown(0);

        if (held & WPAD_BUTTON_A)
        {
            /* Prepara il nuovo contatore come stringa */
            char count_str[16];
            snprintf(count_str, sizeof(count_str), "%d", counter + 1);

            /* argv[0] viene aggiunto automaticamente da BootHomebrew();
             * aggiungiamo solo il contatore come argv[1]             */
            AddBootArgument(count_str);

            /* Rilancia se stesso — da qui non si torna */
            BootHomebrew(APP_PATH);

            /* Raggiunto solo se BootHomebrew fallisce (file non trovato) */
            printf("  ERRORE: impossibile aprire %s\n", APP_PATH);
        }

        if (held & WPAD_BUTTON_HOME)
            break;

        VIDEO_WaitVSync();
    }

    return 0;
}
```

### Note

- `BootHomebrew()` aggiunge automaticamente `APP_PATH` come `argv[0]`;
  il contatore viene passato come `argv[1]` tramite `AddBootArgument()`.
- Il prefisso `counter=` rende il parsing robusto indipendentemente
  dall'ordine degli argomenti, che può variare tra launcher diversi.
- Prima del salto al booter, la libreria disconnette esplicitamente tutti
  i Wiimote e chiama `WPAD_Shutdown()` in modo che il processo rilanciato
  possa reinizializzare WPAD da zero con `WPAD_Init()`.
- Il chiamante deve attendere `WPAD_GetStatus() == WPAD_STATE_ENABLED`
  prima di leggere i tasti, perché `WPAD_Init()` è asincrono.
- Per contatori che sopravvivono a un power-off, salvare su SD.
