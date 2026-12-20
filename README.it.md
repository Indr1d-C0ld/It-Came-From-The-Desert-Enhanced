# It Came From the Desert Enhanced

**Segnale 57 · Edizione 042 · Le voci della notte**

[English](README.md) · [Ricerca tecnica](docs/RESEARCH.md) · [Licenza GPLv3](LICENSE)

![La strada verso il deserto al tramonto](enhanced/scena.png)

Una meteora attraversa il cielo. Alla radio qualcuno racconta che il terreno ha cominciato a muoversi. E quando scende la notte a Lizard Breath, due persone che avrebbero dovuto trovarsi ai lati opposti del paese accendono la luce nella stessa stanza.

Questa reinterpretazione indipendente del gioco di Cinemaware ti concede quindici giorni per affrontare l'invasione delle formiche giganti. Ogni partita ha un numero di pellicola. Se lo conservi puoi rigiocare la stessa situazione iniziale prendendo decisioni diverse.

> La pubblicazione contiene i sorgenti della nuova versione, la grafica creata per il progetto e gli strumenti di estrazione. Per costruire il gioco completo servono le copie Amiga e DOS compatibili. Il repository esclude i dischi commerciali, i dati estratti, il copione tradotto integrale e gli HTML compilati.

## Le voci della notte

![Il centro del paese dopo il coprifuoco](docs/images/notte042.png)

Seleziona **Dopo il coprifuoco** durante la giornata per uscire alle 21. Puoi cambiare idea o aggiungere l'uscita a una visita serale. Ogni documento consultato a casa di qualcuno costa venti minuti. Se resti a casa, gli altri abitanti possono comunque incontrarsi.

Nel quartiere notturno puoi spostarti fra pensione, redazione dello *Star*, pub e radio KBUG. Le finestre al piano superiore seguono arrivi e partenze. Chiama il centralino per scoprire un itinerario. Avvisare una persona può far saltare l'appuntamento e incrinare la fiducia di chi aspetta.

A piedi risparmi benzina, ma polvere e temporali rallentano gli spostamenti. Per origliare servono quindici minuti. Se hai pedinato la persona dall'inizio puoi ascoltare senza farti vedere. Se arrivi direttamente alla finestra, rischi di essere scoperto. Una volta ascoltata la conversazione puoi mantenerla riservata oppure riferirla al giornale. Pubblicare costa fiducia e può aiutare la ronda del giorno successivo.

Dalle 22:40 la stanchezza riduce di mezz'ora il tempo libero del mattino. Dalle 23:30 la penalità sale a un'ora. Fuggire dalle formiche o farsi sorprendere può portarla fino a due ore. Rientra entro mezzanotte. Il taccuino conserva orari e conversazioni.

## Gli abitanti

Il paese ospita 38 residenti con orari, relazioni, progetti e segreti. Uno stesso incontro può portare a un patto o a una rottura. Il bollettino KBUG mostra le previsioni alle 9, alle 15 e alle 21 e segnala le partenze rinviate.

Nelle sette ambientazioni domestiche puoi raccogliere prove, confrontare alibi e tornare ad ascoltare qualcuno che ha bisogno di aiuto. In tua assenza gli abitanti possono verificare il registro dei camion e decidere se pubblicare un'accusa. Tre personaggi del turno di notte hanno anche una storia legata agli incendi.

| Otis e la bobina | Ruth e il negativo | Iris e l'erbario |
| --- | --- | --- |
| ![La casa di Otis](docs/images/ricordo040-0.png) | ![La camera oscura di Ruth](docs/images/ricordo040-1.png) | ![La serra di Iris](docs/images/ricordo040-2.png) |

La direzione artistica segue la pixel art VGA. I nuovi interni sono indicizzati a 320 × 200 e il panorama notturno a 480 × 270. L'illuminazione, le sagome e l'interfaccia si sovrappongono alle tavolozze da 256 colori.

## Compilazione locale

Ambiente verificato su Linux con Node.js 26, Python 3.13, QEMU 10 e Chromium. Servono Node.js 22 o successivo, npm, Python con venv e il comando `qemu-m68k` disponibile nel PATH. Ghidra e REA sono facoltativi per gli approfondimenti.

```bash
git clone https://github.com/Indr1d-C0ld/It-Came-From-The-Desert-Enhanced.git
cd It-Came-From-The-Desert-Enhanced
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
npm ci
```

Disponi le tue copie nella cartella locale esclusa da Git. Conserva maiuscole, sottocartelle e archivi ZIP originali. Ogni ZIP Amiga contiene una singola immagine OFS da 901.120 byte.

```text
pre_assets/
└── It Came From the Desert/
    ├── Amiga/
    │   ├── It Came from the Desert_Disk1.zip
    │   ├── It Came from the Desert_Disk2.zip
    │   └── It Came from the Desert_Disk3.zip
    └── desert/
        ├── SHELL.EXE
        ├── 2/
        └── …
```

Il [manifesto dei 243 file](analysis/inputs.tsv) indica nomi, dimensioni e impronte SHA-256. Un archivio ricompresso può avere un'impronta diversa. Usa copie affidabili e mantieni attive le asserzioni di Python. Il processo esegue alcuni frammenti di codice originale sotto QEMU.

```bash
python3 analysis/scripts/check_inputs.py
npm run build
xdg-open enhanced/LeVociDellaNotte.html
```

L'HTML risultante funziona offline. Salva e carica dallo stesso profilo del browser, senza spostare il file. I salvataggi della 042 sono separati da quelli delle versioni precedenti.

**Lingue.** Interfaccia e contenuti narrativi creati per questa edizione sono disponibili in italiano e inglese. I dialoghi importati dal gioco commerciale restano in inglese in assenza di una traduzione locale. Se possiedi un copione italiano compatibile, collocalo in `analysis/i18n/story.it.json` prima della compilazione. Deve mantenere la struttura di `analysis/research/story.json`.

## La prima visita

Con la pellicola **195707**, scegli Norma in **Gente del posto**, raggiungi lo *Star* e ascoltala. Fissa una visita alle 21, fai decollare un'esca e aspetta due volte. Seleziona **Esci dopo la visita**, esamina diario e fotografia, poi salutala. Alle 21:40 parti dalla pensione. Chiama il centralino e segui Nick.

## Verifiche e contributi

Dopo la compilazione usa `npm test` per il turno notturno, `npm run test:all` per le sette suite e `npm run research` per i cinque banchi m68000. Per Chromium il percorso predefinito è `/usr/bin/chromium`. Puoi modificarlo con `CHROMIUM_PATH`.

Nelle segnalazioni indica versione, pellicola, giorno, browser e sequenza delle azioni. Evita allegati con dischi, contenuti estratti, HTML compilati o percorsi personali.

Il gioco originale e l'ambientazione sono di Cinemaware. Questo è un progetto indipendente di [Indr1d-C0ld](https://github.com/Indr1d-C0ld). La nuova grafica comprende materiale generato con assistenza IA. I contributi originali del progetto sono distribuiti sotto [GPL versione 3](LICENSE), identificativo `GPL-3.0-only`. I materiali commerciali e gli strumenti di terzi restano dei rispettivi titolari.
