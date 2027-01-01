# libMame4Wii

Libreria statica C/C++ per Wii usata da MAME4Wii. Contiene il codice necessario
per avviare binari DOL/ELF, gestire il ritorno ai canali Homebrew e salvare le
opzioni specifiche di MAME4Wii.

## Contenuto della directory

```text
libMame4Wii/
├── include/
│   ├── libMame4Wii.h    Header principale per MAME4Wii
│   ├── BootHomebrew.h   API di lancio dei programmi
│   └── lstub.h          API dello stub HBC
├── source/
│   ├── BootHomebrew.c   Lettura DOL/ELF e lancio con app_booter
│   ├── lstub.c          Installazione e configurazione dello stub HBC
│   └── mame4wii_opt.c   Caricamento e salvataggio delle opzioni
├── data/
│   ├── app_booter.bin   Booter binario generato per PPC
│   └── stub.bin         Stub per il ritorno ai canali Wii
├── build/
│   └── *.o, *.d, *.h     File intermedi generati dal build
├── Makefile
└── README.md
```

Il risultato del build viene copiato in `lib/libMame4Wii.a`. Il Makefile contiene
anche i target `install` e `uninstall` per devkitPPC/libogc.

## Funzionalità

### Avvio di DOL/ELF

`RunDol()` legge un file DOL o ELF, lo copia a `0x92000000`, installa
`app_booter.bin` a `0x93000000` e trasferisce il controllo al booter.
La struttura `__argv` viene costruita a `0x93200000` per i formati DOL/ELF
standard.

Prima del salto vengono eseguite queste operazioni:

1. ricaricamento di IOS 58 quando necessario;
2. flush e invalidazione delle cache;
3. installazione dello stub HBC;
4. selezione di un title ID valido per il ritorno;
5. disconnessione dei Wiimote e arresto di WPAD;
6. reset/shutdown del sistema e avvio del booter.

Il formato è considerato speciale in due casi:

- DollZ: firma `0x3C` a offset `0x100`;
- ELF speciale: intestazione ELF con campo `e_entry` pari a zero.

Per questi formati non viene costruita la struttura `__argv`.

### Argomenti

Quando `argc <= 0` o `argv == NULL`, `RunDol()` crea automaticamente un
`argv[0]` contenente il percorso del file. Quando vengono forniti argomenti,
vengono passati così come sono e il chiamante deve preparare il proprio
`argv`, come avviene nel menu di MAME4Wii.

```c
#include <libMame4Wii.h>

const char *args[2];
args[0] = "mame4wii";
args[1] = "rom.zip";

int result = RunDol("sd:/apps/mame4wii/boot.dol", 2, args);
```

Se `RunDol()` restituisce `-1`, il file non è stato aperto o letto
correttamente. Un avvio riuscito normalmente non torna al chiamante.

### Ritorno all'Homebrew Channel

Lo stub viene copiato a `0x80001800`. `returnTo()` cerca il primo title ID
installato nel seguente ordine:

1. UNEO;
2. ULNR;
3. IDCL;
4. HBC, HBC "LULZ", HBC 1.0.7, "JODI" o "HAXX";
5. Menu di sistema Wii.

Con `onlyHBC != 0`, `returnTo()` ignora UNEO, ULNR e IDCL e considera soltanto
le varianti HBC.

### Opzioni MAME4Wii

Le opzioni vengono salvate nel file `mame4wii.ini`, nella directory di lavoro
corrente. Alla prima apertura viene creato un file con i valori predefiniti.

```c
mame4wii_opt_t *options = mame4wii_opt_load();

options->n_inputs        = 2;
options->f_gamecube_pad  = 0;
options->f_wiimote_joy   = 1;
options->f_nunchuck_joy  = 0;
options->f_ir_pointer    = 1;

int result = mame4wii_opt_save();
```

Campi disponibili:

| Campo | Significato |
|-------|-------------|
| `reserved` | Firma interna `0xC0DE`; deve essere invariata |
| `n_inputs` | Numero di Wiimote/joypad da gestire |
| `f_gamecube_pad` | Sostituisce Wiimote/Nunchuck con GameCube PAD |
| `f_wiimote_joy` | Usa il D-pad del Wiimote per assi rotazionali |
| `f_nunchuck_joy` | Assegna tutti i controlli al Nunchuck |
| `f_ir_pointer` | Abilita/disabilita l'input IR del Wiimote |

`mame4wii_opt_save()` restituisce `0` in caso di successo e `-1` in caso di
errore. Se `reserved` non è `0xC0DE`, imposta `errno` a `EINVAL`.

## API pubblica

Includere `libMame4Wii.h` per l'interfaccia principale.

```c
int RunDol(const char *path, int argc, const char **argv);
const char *get_hblauncher_version(void);

mame4wii_opt_t *mame4wii_opt_load(void);
int mame4wii_opt_save(void);
```

La versione restituita da `get_hblauncher_version()` è `7.0`.

Le API legacy più specifiche sono dichiarate separatamente:

```c
// BootHomebrew.h
int  BootHomebrew(const char *filepath);
int  BootHomebrewFromMem(void);
int  CopyHomebrewMemory(u8 *data, u32 pos, u32 len);
void AddBootArgument(const char *argv);
void AddBootArgumentN(const char *argv, unsigned int size);
void FreeHomebrewBuffer(void);

// lstub.h
void loadStub(void);
u8   hbcStubAvailable(void);
s32  Set_Stub(u64 reqID);
u64  returnTo(int onlyHBC);
```

Le costanti Title ID disponibili in `libMame4Wii.h` sono:

- `HBL_TID_UNEO`
- `HBL_TID_ULNR`
- `HBL_TID_IDCL`
- `HBL_TID_HBC`
- `HBL_TID_LULZ`
- `HBL_TID_HBC107`
- `HBL_TID_JODI`
- `HBL_TID_HAXX`
- `HBL_TID_SYSMENU`

## Layout di memoria

| Indirizzo | Contenuto |
|-----------|-----------|
| `0x80001800` | Stub HBC |
| `0x92000000` | DOL/ELF caricato da eseguire |
| `0x93000000` | `app_booter.bin` |
| `0x93200000` | Struttura `__argv` |

## Build

Prerequisiti:

- devkitPPC;
- libogc;
- `DEVKITPPC` impostato nell'ambiente.

```bash
make
make clean
make install
make uninstall
```

`make` produce `libMame4Wii.a` nella directory `lib/`. `make clean` rimuove
`build/`, gli archivi generati e `lib/`. `make install` copia la libreria e
`include/libMame4Wii.h` negli standard directory portlib Wii.
