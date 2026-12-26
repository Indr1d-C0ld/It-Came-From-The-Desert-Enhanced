# Le mod di Segnale 57

*[English below](#mods-for-segnale-57)*

Una mod è una cartella di soli dati: parole, immagini, suoni, musica, obiettivi, colori, orari, caratteri. Niente codice, quindi non può fare danni. Si gestiscono nel gioco, con **F8** o dal menu.

## In cinque minuti

1. **F8**, poi **E**: nasce `mia-mod`, vuota, già tua.
2. **G**, *Studia il gioco*: a sinistra i generi, al centro i pezzi, a destra l'anteprima. **Invio** copia il pezzo scelto nella tua mod.
3. **J** apre la cartella. Si modifica la copia con il programma che si preferisce.
4. **F9** rilegge dal disco. Se qualcosa non torna si leggono file, riga e motivo.
5. **Invio** accende la mod. Il gioco si ricostruisce e la partita resta dov'era.

Gli originali non si toccano mai. Durante un minigioco le mod non si possono cambiare.

## Dove stanno

| Cartella | Contenuto |
|---|---|
| `mod/` nel gioco | le quattro mod comprese, che fanno da esempio |
| `mod/` accanto ai salvataggi | le tue (su Linux `~/.local/share/Melchior/Segnale57/mod/`) |
| `mod/ordine.txt` | quali sono accese e in che ordine; `+` accesa, `-` spenta |
| `mod/cestino/` | quelle tolte e le versioni sostituite: per riaverne una si riporta fuori la cartella |
| `esportate/` | i pacchi `.segnale57` fatti con **R** |

Se due mod cambiano la stessa cosa **vince la più in basso** nell'elenco; frecce sinistra e destra la spostano. Una mod tua con la stessa sigla di una compresa ne prende il posto.

## Com'è fatta

```
mia-mod/
  mod.txt
  testi/luogo.tsv
  immagini/fondo/3.bmp
  suoni/click.wav
  musica/<nome>.wav
  obiettivi/miei.tsv
  colori/interfaccia.txt
  regole/valle.txt
  caratteri/t16.psf
```

La sigla è il nome della cartella: minuscole, cifre e trattini, da 2 a 32. `mod.txt`:

```
nome = Giro turistico
name = Sightseeing
autore = Scenario 12
versione = 1.0
descrizione = Che cosa cambia, in una o due frasi.
description = What it changes, in a sentence or two.
richiede = altra-mod, un'altra-ancora
```

`richiede` è facoltativo: accendendo la mod si accendono anche quelle. I file di testo sono in UTF-8; le righe che cominciano con `#` sono commenti.

| Genere | Regole |
|---|---|
| **testi/\*.tsv** | `chiave ⇥ italiano ⇥ inglese`, tutte e due le lingue. Solo chiavi che esistono; bastano le righe che cambiano. Un tasto si scrive col nome di partenza fra graffe, `{G}` o `{Spazio}`: il gioco mette quello assegnato |
| **immagini/\*\*.bmp** | 256 colori, senza compressione, stesse misure. Si possono cambiare i colori della tavolozza, non quanti sono. Il colore trasparente resta quello. Alcune prendono i colori dalla scena: lì contano solo i numeri |
| **suoni/\*.wav** | PCM a 8 o 16 bit, mono o stereo, 4000–96000 Hz, al massimo 30 secondi |
| **musica/\*.wav** | come i suoni, fino a 32 MB. Ricomincia da capo e vale per tutte e due le versioni |
| **obiettivi/\*.tsv** | come [`data/obiettivi.tsv`](../data/obiettivi.tsv). La riga `@` sceglie una delle nove categorie col suo nome italiano. Una chiave nuova si aggiunge, una esistente si sostituisce |
| **colori/\*.txt** | `nome #rrggbb`, uno dei tredici colori dell'interfaccia per riga |
| **regole/\*.txt** | `strade 75`: durata dei viaggi in percento, 50–200. `luogo 33 7 22`: orari di apertura, con almeno quattro ore in mezzo; dopo mezzanotte si scrive 1–6 |
| **caratteri/\*.psf** | PSF 2 con tabella Unicode, delle stesse misure di t14, t16 e t24 |

Limiti: 2000 file, 32 MB l'uno, 256 MB in tutto.

**Regole e partite separate.** Una mod che cambia orari o strade cambia il gioco: partita, annali e obiettivi vanno in file a parte, diversi per ogni combinazione di regole. Spegnendola si ritrova la partita di prima.

## Se qualcosa va storto

- Una mod con un errore resta spenta e lo spiega in rosso. In giallo ci sono gli avvisi, che non la fermano.
- Se il gioco si interrompe mentre carica le mod, la volta dopo parte con tutte ferme e dice quali erano accese. **F9** riprova.

## Darla agli altri

**R** scrive un pacco `.segnale57`, che è un normale ZIP. Per installarlo basta trascinarlo sulla finestra del gioco, come una cartella. Metteteci **solo cose vostre**: le copie degli originali appartengono ai titolari di *It Came from the Desert*.

## Gli esempi

| Mod | Mostra come si cambiano |
|---|---|
| `fosfori-ambra` | i colori dell'interfaccia |
| `ferramenta` | i suoni |
| `giro-turistico` | parole e obiettivi |
| `strade-buone` | orari e strade |

---

# Mods for Segnale 57

A mod is a folder of plain data: words, pictures, sounds, music, achievements, colours, opening hours, fonts. No code, so it can do no harm. Manage them in the game with **F8** or from the menu.

## In five minutes

1. **F8**, then **E**: `mia-mod` is created, empty and yours.
2. **G**, *Study the game*: kinds on the left, parts in the middle, preview on the right. **Enter** copies the chosen part into your mod.
3. **J** opens the folder. Edit the copy with any program you like.
4. **F9** reads the disk again. If something is wrong you get the file, line and reason.
5. **Enter** switches the mod on. The game rebuilds itself and your game stays where it was.

Originals are never touched. Mods can't be changed during a minigame.

## Where they live

| Folder | Contents |
|---|---|
| `mod/` in the game | the four bundled mods, which serve as examples |
| `mod/` next to your saves | yours (on Linux `~/.local/share/Melchior/Segnale57/mod/`) |
| `mod/ordine.txt` | which are on, and in what order; `+` on, `-` off |
| `mod/cestino/` | removed mods and replaced versions: move a folder back out to restore it |
| `esportate/` | the `.segnale57` packages made with **R** |

When two mods change the same thing **the lowest in the list wins**; left and right arrows move it. A mod of yours with the same id as a bundled one takes its place.

## What's inside

The folder name is the id: lowercase letters, digits and hyphens, 2 to 32. The layout and `mod.txt` are shown above: `nome`/`name`, `autore` (author), `versione`, `descrizione`/`description` and the optional `richiede` (requires), which switches those mods on too. Text files are UTF-8; lines starting with `#` are comments.

| Kind | Rules |
|---|---|
| **testi/\*.tsv** | `key ⇥ Italian ⇥ English`, both languages. Existing keys only; keep just the lines you change. Write a key by its default name in braces, `{G}` or `{Space}`: the game shows the assigned one |
| **immagini/\*\*.bmp** | 256 colours, uncompressed, same size. You may change palette colours, not how many there are. The transparent colour stays the same. Some pictures take their colours from the scene: only the numbers matter there |
| **suoni/\*.wav** | 8 or 16-bit PCM, mono or stereo, 4000–96000 Hz, 30 seconds at most |
| **musica/\*.wav** | same, up to 32 MB. It loops, and replaces both versions |
| **obiettivi/\*.tsv** | like [`data/obiettivi.tsv`](../data/obiettivi.tsv). The `@` line picks one of the nine categories by its Italian name. A new key is added, an existing one is replaced |
| **colori/\*.txt** | `name #rrggbb`, one of the thirteen interface colours per line |
| **regole/\*.txt** | `strade 75`: travel time in percent, 50–200. `luogo 33 7 22`: opening hours, at least four hours apart; past midnight write 1–6 |
| **caratteri/\*.psf** | PSF 2 with a Unicode table, same size as t14, t16 and t24 |

Limits: 2000 files, 32 MB each, 256 MB in total.

**Rules and separate games.** A mod that changes hours or roads changes the game: save, records and achievements go to separate files, one set per combination of rules. Switch it off and you find your previous game again.

## If something goes wrong

- A mod with an error stays off and explains it in red. Warnings, in yellow, don't stop it.
- If the game stops while loading mods, next time it starts with all of them held back and tells you which were on. **F9** tries again.

## Sharing

**R** writes a `.segnale57` package, an ordinary ZIP. To install one, drop it onto the game window; a folder works too. Include **only your own work**: copied originals belong to the owners of *It Came from the Desert*.
