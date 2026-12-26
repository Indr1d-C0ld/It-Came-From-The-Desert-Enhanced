# Segnale 57

**Italiano** · [English](README.en.md) · [Scaricare](https://github.com/Indr1d-C0ld/Segnale-57/releases/latest) · [Guida alle mod](docs/MOD.md) · [Ricerca tecnica](docs/RESEARCH.md) · [Licenza](LICENSE)

[![Versione](https://img.shields.io/github/v/release/Indr1d-C0ld/Segnale-57?label=versione&color=c85a44)](https://github.com/Indr1d-C0ld/Segnale-57/releases/latest) ![C++20](https://img.shields.io/badge/C%2B%2B-20-3c4a78) ![SDL3](https://img.shields.io/badge/SDL-3-3c4a78) ![Windows, Debian, Linux](https://img.shields.io/badge/Windows%20%C2%B7%20Debian%20%C2%B7%20Linux-x86--64-7a3352) ![GPL-3.0](https://img.shields.io/badge/licenza-GPL--3.0-6d4c5c)

Nevada, 1951. Una meteora cade nel deserto vicino a Lizard Breath, e qualcosa comincia a scavare. Hai quindici giorni per capire che cosa, convincere un paese che non ti crede e fermarlo.

**Segnale 57** è un tributo non ufficiale a *It Came from the Desert* (Cinemaware, 1989): un motore nuovo in **C++20 e SDL3**, 960 × 540 pixel a 256 colori, che riparte da quella storia e la allarga. Il paese vive per conto suo, le strade hanno distanze vere, la colonia si adatta a come giochi. In italiano e in inglese, senza rete.

![La chiamata di Louie](docs/immagini/chiamata.png)

> **Servono i dischi originali.** Il gioco non contiene i file di Cinemaware: la prima volta chiede i tre dischi della versione Amiga e ne ricava volti, fondali, suoni e musiche. [Come si fa](#il-primo-avvio).

| | |
|---|---|
| **La campagna** | tre atti, cinque contatti, sei anomalie, prove di fine atto, più finali, uno segreto |
| **La valle** | 36 luoghi con orari e lavori diversi, viaggi a minuti, 36 emergenze di KBUG, una colonia che si sposta |
| **Il paese** | 38 abitanti con umore, progetti, legami, segreti, visite serali e un epilogo ciascuno |
| **Sette minigiochi** | fuga dall'ospedale, sfida in auto, duello, incendio, biplano, convoglio, soccorso; più la discesa nel formicaio |
| **Musica** | 17 brani, gli spartiti Amiga originali e le sequenze DOS per la Roland MT-32 |
| **Registri** | annali, grafici, primati, album, ruolini e 286 obiettivi con la loro icona |
| **Regolazioni** | schermo, suono, 25 azioni riassegnabili, gamepad, velocità dal 25 al 200 per cento |
| **Mod** | file leggibili, 714 immagini da studiare e copiare dal gioco, quattro esempi compresi |

## Indice

- [Scaricare](#scaricare) · [Il primo avvio](#il-primo-avvio) · [Comandi](#comandi)
- Il gioco: [la valle](#la-valle-libera), [il paese](#il-paese), [la colonia](#la-colonia-si-adatta), [Neptune](#la-figlia-di-nettuno), [il formicaio](#nel-formicaio)
- I minigiochi: [ospedale](#allospedale), [Ice](#la-sfida-di-ice), [duello](#il-duello-al-drive-in), [incendio](#la-stanza-in-fiamme), [volo](#ali-sulla-valle), [convoglio](#fronte-di-sabbia), [soccorso](#la-strada-del-ritorno)
- [Musica, annali, obiettivi](#musica-annali-obiettivi) · [Impostazioni](#impostazioni-velocità-gamepad) · [Mod](#mod)
- [Compilare](#compilare) · [La ricetta](#la-ricetta-un-gioco-senza-i-file-del-gioco) · [Il motore](#che-cosa-cè-nel-motore-nuovo) · [Prove](#prove) · [Domande](#domande-frequenti) · [Diritti](#diritti)

## Scaricare

I pacchetti stanno nella pagina delle [release](https://github.com/Indr1d-C0ld/Segnale-57/releases/latest).

| Sistema | File | Come si avvia |
|---|---|---|
| Windows 10 (1903 o successivo) e 11, 64 bit | `segnale57-0.99.0-windows-x86_64.zip` | estrarre tutta la cartella, aprire `segnale57.exe` |
| Debian 13 e derivate, amd64 | `segnale57_0.99.0_amd64.deb` | `sudo apt install ./segnale57_0.99.0_amd64.deb` |
| Altri Linux recenti, x86-64 (glibc 2.38 o successiva) | `segnale57-0.99.0-linux-x86_64.tar.gz` | estrarre, avviare `./segnale57` |

`SHA256SUMS.txt` contiene le impronte. Il programma per Windows non ha una firma digitale: la prima volta può comparire l'avviso di SmartScreen.

## Il primo avvio

![La schermata che chiede i dischi](docs/immagini/primo-avvio.png)

Il gioco chiede i **tre dischi Amiga** di *It Came from the Desert*, versione inglese, in formato `.adf` da 901.120 byte. Vanno bene con qualunque nome, sciolti, in sottocartelle o dentro uno `.zip`.

1. Trascina la cartella sulla finestra, oppure premi **Scegli la cartella**.
2. I tre dischetti si riempiono man mano che vengono riconosciuti.
3. Premi **Gioca**. Si fa una volta sola, in un paio di secondi.

I file **`.MID` della versione DOS** sono facoltativi: se stanno nella stessa cartella si hanno anche quelle musiche, altrimenti resta la versione Amiga.

Altri due modi: una cartella chiamata `originali` accanto al programma, che viene letta da sola, oppure da terminale:

```bash
./segnale57 --importa /percorso/dei/dischi
```

I dischi si riconoscono dal contenuto, con l'impronta SHA-256:

| Disco | SHA-256 dell'immagine `.adf` |
|---|---|
| 1 | `5197cba52b42d6736685a48cd2a86f7d663bcd073c56b123647aa5463b017e69` |
| 2 | `c82c939c52708965b43ab944efe0d258010f4e5cf77bd838499dc9f171d224be` |
| 3 | `8c41a158f49dda7465484342633afde8799c467534e2ca9fd0e26db822e74060` |

Niente esce dal computer. Partite, impostazioni, mod e risorse ricavate stanno in `~/.local/share/Melchior/Segnale57/` su Linux e in `%APPDATA%\Melchior\Segnale57` su Windows. Se una versione nuova cambia la ricetta, il gioco ritrova da solo i dischi dove stavano l'ultima volta.

## Comandi

| Tasto | Azione |
|---|---|
| 1–9, frecce e Invio, mouse | scegli |
| M o Tab | carta della valle |
| K, C, R | radio KBUG, marcia della colonia, registro della valle |
| P | il paese: gente, legami, nastri, voci, incendi, prove, ombre, giornale |
| J | taccuino: fiducia, risposte escluse, diario (↑ ↓ per sfogliarlo) |
| H | nascondi il pannello e guarda la scena |
| L | italiano / inglese |
| F1 | come si gioca |
| F2, F3, F4 | obiettivi, annali e statistiche, musica e suoni |
| F5 / F9 | salva / carica |
| F8 | mod |
| F10 | impostazioni, anche a metà di un minigioco |
| F11 | schermo intero |
| Esc | menu |

| | |
|---|---|
| ![Difesa dell'acquedotto](docs/immagini/difesa.png) | ![Mappa](docs/immagini/mappa.png) |
| ![Mira](docs/immagini/mira.png) | ![Anomalia](docs/immagini/anomalia.png) |
| ![Taccuino](docs/immagini/taccuino.png) | ![Finale](docs/immagini/finale.png) |
| ![Il minatore del pozzo nove](docs/immagini/minatore.png) | ![La camera della regina](docs/immagini/regina.png) |
| ![Risveglio al Melville](docs/immagini/risveglio.png) | ![La quarta bobina](docs/immagini/quarta-bobina.png) |

### La valle libera

Ogni turno vale cinque ore. Puoi usare una delle scelte del copione, che chiude il turno, oppure salire sul camion e girare i trentasei luoghi della valle a minuti. Quello che fai in giro resta fatto in tutti e due i casi.

![La carta: strada da deviare, emergenze, luoghi occupati](docs/immagini/valle.png)

| Che cosa | Come funziona |
|---|---|
| **Viaggi** | Le distanze sono vere, i luoghi hanno orari. Ogni giorno sabbia, mezzi fermi, piene o detriti rallentano una zona: se conviene, la carta propone una deviazione |
| **Lavori** | Ogni luogo ha il suo, diverso dagli altri, oppure una ricerca di ricambi. Una volta per atto |
| **Officina mobile** | Con due ricambi e un'ora: una carica, un distretto rinforzato o il campo base da cui parti ogni mattina |
| **Persone** | I cinque contatti hanno la loro giornata e li vedi viaggiare. Puoi collaborare, o dare loro un passaggio |
| **KBUG** | Ogni giorno una o due emergenze, trentasei in tutto. La squadra di turno ne raggiunge una sola: puoi deviarla una volta, o andarci tu. Dove non arriva nessuno, il giorno dopo il luogo è chiuso |
| **Elmer** | Il giorno 9 una formica lo insegue sul cono sud-ovest. Se lo salvi, dal giorno dopo prepara taniche: un getto lungo nel nido, o un generatore che rinforza un distretto |
| **Colonia** | Ogni giorno una colonna parte da un luogo e punta a un altro. Alle 18 una ronda prova a fermarla: servono fiducia, cariche o una barricata. Puoi liberare i luoghi occupati e piazzare un'esca per decidere dove andrà domani |

| Tasto | Azione |
|---|---|
| Frecce o clic | scegli un luogo; un secondo clic parte |
| G | prossimo luogo che conta oggi |
| 1–9, E e Invio | esegui una voce, scorri le voci |
| Spazio | torna a dove sei; se ci sei già, aspetta cinque minuti |
| K | radio KBUG: chiamate, ronda e dove sono gli altri |
| C | marcia della colonia |
| R | registro |

In centro i luoghi sono fitti: la carta apre una lente. La seconda pagina dell'aiuto (F1, poi M) spiega le insegne.

Il **registro** conta viaggi, ore al volante, lavori, emergenze, ronde e luoghi liberati, giorno per giorno. Il **passaporto della valle** raccoglie i 36 luoghi, i 36 lavori e le 36 emergenze risolte di persona, e resta fra una partita e l'altra.

| | |
|---|---|
| ![In viaggio](docs/immagini/valle-viaggio.png) | ![La marcia della colonia](docs/immagini/valle-colonia.png) |
| ![Dusty legge le chiamate di KBUG](docs/immagini/kbug.png) | ![Elmer e la sua tanica](docs/immagini/elmer.png) |
| ![Il registro e il passaporto](docs/immagini/registro-valle.png) | ![La lente sul centro](docs/immagini/valle-sera.png) |

### Il paese

Trentotto persone vivono nella valle per conto loro: hanno orari, umore, energia, un progetto da finire, qualcuno di caro e qualcuno che non sopportano. La sera ognuna ricorda che cosa è successo, e il giorno dopo si comporta di conseguenza. Il tasto P apre nove pagine; premuto ancora, passa alla successiva.

![Norma nella pagina della gente](docs/immagini/gente.png)

| Pagina | Che cosa c'è |
|---|---|
| **Gente** | Volto, posizione, umore, impegno di oggi, progetto, amici, rivali e ricordi di ognuno. Con chi è dove sei tu puoi parlare o lavorare. J gira la scheda sulla **pista personale** |
| **Legami** | I dieci rapporti fra i cinque contatti, da rottura a complicità, e i favori in sospeso. Decidono quanta fiducia serve perché la riserva copra la seconda chiamata del giorno |
| **Nastri** | In ogni atto due contatti danno versioni opposte di una registrazione. Puoi credere a uno in onda, cercare la prova e riunirli, o lasciare che decidano loro |
| **Voci** | Quello che si racconta in giro: il fatto, chi lo racconta, in quale versione e da chi l'ha saputo |
| **Roghi** | Il centralino dei volontari: che cosa brucia, quanto, chi c'è e se ce la farà senza di te |
| **Turni** | Otis, Ruth e Iris, che lavorano di notte dove può scoppiare un incendio: chi manca, chi aspetta notizie, che cosa resta |
| **Prove** | I fascicoli nati dalle visite: fotografia, lettera, alibi, oggetto, e a chi consegnarlo |
| **Ombre** | Le tre inchieste sulle scorte sparite, impaginate come il giornale che ne parla |
| **Giornale** | Il *Lizard Breath Star* del mattino, con i fatti della giornata, le fotografie e i piccoli annunci. Gli arretrati restano consultabili |

- **Ascoltare** solleva l'umore e ti affida un biglietto, da consegnare in tre giorni alla persona con cui i rapporti sono tesi.
- **Dare una mano** fa avanzare il progetto. Insieme all'ascolto porta a un **segreto**: puoi tacere fino alla sera dopo e ricevere un ricambio, o riferirlo a chi non dovrebbe saperlo e perdere quella persona per sempre.
- **La scia di un nastro** diventa la seconda chiamata di KBUG del mattino dopo. Quello che si recupera può chiarire il nastro successivo, oppure aprire una galleria sul radar del nido: in quel livello il radar mostra tutte le formiche.
- **Le piste personali.** Ognuno ha un oggetto da recuperare, nascondere o consegnare, e un giorno per incontrare qualcuno. L'indizio, in un luogo della valle, dice quando; la confidenza dice con chi. Sapere tutte e due le cose aiuta a farla finire in un patto invece che in una rottura. Chi fallisce può anticipare la pista di altri.
- **Il passaparola.** I fatti girano di bocca in bocca, e chi vuole male a qualcuno li racconta monchi o rovesciati, anche su di te: l'opinione che ne nasce ti avvicina o ti chiude le porte. Puoi chiedere la fonte, verificare sul posto, chiarire a quattr'occhi o informare tutti da KBUG.
- **Gli incendi di quartiere.** Una volta per atto brucia la radio, il giornale o il laboratorio, ognuno con i suoi arredi. Hai tempo fino alle 21 per entrare, avvisare i volontari o isolare la rete; altrimenti tocca a chi è lì, se ha abbastanza coraggio. Una stanza perduta chiude per un giorno e rende più grave il prossimo incendio.
- **Le visite.** Chi ti conosce un po' può invitarti a casa per le 21, e poi di nuovo. Sul tavolo ci sono un diario, una fotografia e una lettera, e il tempo basta per due. Il diario avvicina e consola, la fotografia vale come l'indizio della sua pista, la lettera riavvicina due persone. Ognuno ha la sua stanza, una pagina di diario, un oggetto caro e un ritratto alla parete: se i due si vogliono male, il vetro è incrinato.
- **Le prove.** Da ogni visita nasce un fascicolo. La fotografia e la lettera danno due luoghi e due orari: in mezzo c'è una strada, e tocca a te dire se i tempi tornano. Quello che manca si trova allo Star, chiedendolo o intercettando la posta. L'oggetto, recuperato, può aiutare la ronda attraverso Wells, tornare a chi l'ha perso o, se l'alibi è falso, servire per un ricatto.
- **Le ombre.** Tre volte sparisce un carico della ronda e qualcuno fa un nome. Il registro del cancello dice quale camion è uscito, la copia carbone chi lo guidava: insieme mostrano se il testimone protegge un parente, un collega o un amore nascosto. Puoi pubblicare il nome o mediare in privato. Intanto un abitante indaga per conto suo, e se aspetti troppo il caso si chiude senza di te.
- **Ciò che resta di noi.** Se un incendio divora la stanza senza preavviso, chi era di turno manca all'appello. Hai un giorno per cercare di persona o mandare una squadra; a volte ci va chi gli vuole bene. Chi resta attraversa il lutto, può dare la colpa a qualcuno e un giorno riprende il suo progetto. Nella casa vuota c'è un oggetto con il segreto di un'altra persona: puoi mantenere la promessa o venderlo allo Star.
- **Il tempo e il carattere.** KBUG annuncia mattina, pomeriggio e sera: sereno, vento, polvere, temporale. Il maltempo si vede dalle finestre e ritarda le partenze. Ogni persona ha tensione, coraggio e cuore, che cambiano con ciò che le succede e decidono chi rinuncia, chi soccorre, chi telefona.
- **Tornare.** Alla seconda visita la stanza è cambiata: una valigia accanto alla porta, la cenere sui vetri, un nastro nero, una tacca per ogni sera. Quello che non hai letto è ancora lì, oppure si resta ad ascoltare.
- **Dopo il coprifuoco.** Alle 21 puoi uscire su Main Street. Dietro le finestre accese qualcuno si incontra di nascosto. Il centralino dà nomi e orari; puoi avvisare, pedinare, origliare, e poi tacere o raccontare tutto allo Star. L'auto beve benzina, a piedi si va piano e in un vicolo ci sono le formiche. Chi fa tardi si alza tardi.
- **Che ne è stato di loro.** A partita finita ogni persona ha il suo epilogo, scritto da quello che le è successo.
- **Il peso delle brutte giornate.** Chi ne ha passata una la porta con sé finché qualcuno non gli dà una mano. Parenti e colleghi telefonano, due vecchie fiamme si incontrano di nascosto, e chi se ne accorge si offende.
- Se una chiamata resta scoperta ma lì c'è già qualcuno, può pensarci lui o lei.

| | |
|---|---|
| ![I legami fra i cinque contatti](docs/immagini/legami.png) | ![Un nastro conteso e la sua scia](docs/immagini/nastri.png) |
| ![Il Lizard Breath Star](docs/immagini/giornale.png) | ![Un biglietto affidato da Lee Reed](docs/immagini/biglietto.png) |
| ![Chi racconta il litigio, e da chi l'ha saputo](docs/immagini/voci.png) | ![La pista personale di Ice](docs/immagini/pista.png) |
| ![Il centralino: brucia la radio](docs/immagini/centralino.png) | ![Dentro la redazione in fiamme](docs/immagini/redazione.png) |
| ![Una sera a casa di Ben](docs/immagini/visita.png) | ![Una sera a casa del sergente Price](docs/immagini/visita-price.png) |
| ![Main Street dopo il coprifuoco, sotto il temporale](docs/immagini/notte.png) | ![Il segreto di Mac, dalla finestra di KBUG](docs/immagini/notte-segreto.png) |
| ![La stanza di Otis il giorno dopo la notizia](docs/immagini/turno-otis.png) | ![La camera oscura di Ruth](docs/immagini/turno-ruth.png) |
| ![La seconda sera a casa di Bert](docs/immagini/ritorno.png) | ![Il taccuino notturno](docs/immagini/taccuino-notte.png) |
| ![Il fascicolo di Mac: i tempi tornano](docs/immagini/prove.png) | ![L'inchiesta sulla benzina sparita](docs/immagini/ombre.png) |

### La colonia si adatta

Alla fine dei giorni 5 e 10 la colonia misura la città, sommando i punti dei tre distretti (dodici al massimo).

| Punti | La colonia | Raid dei cinque giorni dopo |
|---|---|---|
| da 9 a 12 | in forza | un danno in più, fino a 3; uno sciame può sfondare anche se il raid è stato fermato |
| da 5 a 8 | come prima | come prima |
| fino a 4 | debole | un danno in meno, mai sotto 1 |

L'avviso sta accanto all'attacco della sera. Una partita cominciata prima della 0.98.0 continua con le regole di allora.

![Il giorno 6 con la colonia in forza](docs/immagini/colonia.png)

La regola viene da una misura. `engine/strumenti/equilibrio.cpp` fa giocare le stesse pellicole a quattro tipi di giocatore, dal distratto all'esperto, ognuno con e senza la valle libera. Prima chi giocava bene non vedeva quasi mai la seconda incursione, e con lei il minigioco del soccorso:

| Giocatore, con la valle | Soccorsi per partita, prima | dopo |
|---|---:|---:|
| distratto | 2,3 | 2,5 |
| normale | 1,3 | 2,4 |
| attento | 0,6 | 2,2 |
| esperto | 0,3 | 2,0 |

Sono 300 partite simulate per ogni tipo. Gli esiti dei minigiochi e della discesa sono estratti a sorte secondo l'abilità, quindi le percentuali dei finali valgono solo come confronto fra due versioni delle regole. Come se la cava una persona vera è ancora da provare.

### La figlia di Nettuno

La mattina del quinto giorno Jackie, a casa del Doc, chiede un passaggio alla sede della Società di Nettuno. L'uomo con i cavallucci marini in testa è suo padre, Billy Bob. Le scene usano i dialoghi del 1989, che finora il gioco non mostrava, con i filmati originali dei quattro personaggi.

| Giorno | Che cosa si sceglie | Conseguenza |
|---|---|---|
| 5 | **la chiave** della porta di servizio | Jackie scappa da sola e il giorno 7 è a casa tua |
| 5 | **il liquido** colato dal capanno | la mattina dopo Wells ne ricava una carica e si fida di più, ma Jackie resta dentro |
| 6, solo con il liquido | affrontare Billy Bob, o andarsene | se vinci Jackie esce con te; se perdi finisci al Melville; in ogni caso, senza vittoria, va cercata alla cava |
| 7 | ascoltare Jackie | si esclude una frequenza del secondo atto; se è alla cava ci vuole tutta la mattina |

Nessuna scena consuma tempo, tranne la cava. Chi rimanda perde l'occasione: ogni scelta vale per un giorno solo. Il coltello di Billy Bob segue le regole del duello con Ice, in una sala vista dall'alto con il tridente intarsiato nel pavimento, e si salva anche a metà.

Se Jackie ha parlato, uno dei tre nastri contesi si può chiarire con la sua parola (*Chiedi a Jackie*, mezz'ora). In paese si sparge la voce che è tornata, o che manca, e l'epilogo la ricorda. Il referto di Wells è una regola nostra: nel prototipo il campione serviva soltanto a un dossier che qui non c'è. Una partita cominciata prima della 0.99.0 prosegue senza questo episodio.

| | |
|---|---|
| ![Billy Bob nella sala dei Neptuniani](docs/immagini/nettuno.png) | ![La chiave o il liquido](docs/immagini/nettuno-scelta.png) |
| ![Il coltello di Billy Bob](docs/immagini/nettuno-lama.png) | ![Billy Bob senza la tunica](docs/immagini/nettuno-bob.png) |

### All'ospedale

Se una delle prime tre notti fa danni, il quarto giorno ti svegli al Melville. Puoi restare a letto e perdere la mattina, oppure scappare: prendi il pass di Judy, scendi le scale, esci a sud. Il kit del pronto soccorso è facoltativo e ripara un punto nel distretto più debole.

![La fuga dal Melville: le torce mostrano dove vanno le pattuglie](docs/immagini/ospedale.png)

| Tasto | Azione |
|---|---|
| Frecce o WASD, clic su un incrocio vicino | muoviti |
| Spazio | aspetta una mossa |
| G | biglietto di Judy: indica l'incrocio giusto, tre volte |
| P o Esc | pausa, salvataggio, resta a letto |

Le pattuglie si muovono solo quando ti muovi tu. Un incrocio rosso è quello dove ti fermano; al secondo fermo si torna a letto fino alle 15. Dal menu, **Minigiochi liberi** apre una fuga di prova che non tocca la campagna.

### La sfida di Ice

La mattina dei giorni 6, 9, 10, 11, 12 e 14, se la strada attraversa il territorio degli Hellcats, fra le scelte compare **Sfida Ice**. Le due auto si corrono incontro. Quando si toccano devi essere nella fascia verde: allora sterza lui.

![La sfida: lancetta nella fascia verde, vento da destra, Ice che lampeggia](docs/immagini/sfida.png)

| Tasto | Azione |
|---|---|
| Frecce o A/D, i due pulsanti a schermo | sterza, tenendo premuto o a piccoli tocchi |
| Spazio | frena, finché Ice è lontano |
| P o Esc | pausa |

| Esito | Conseguenza |
|---|---|
| Ice sterza | una carica in più (massimo quattro) e un punto in meno al raid di oggi |
| Freni | perdi la mattina: si riprende alle 15 |
| Schianto | ti svegli al Melville, e puoi scappare in tempo per salvare la mattina |

Il vento spinge di lato, l'auto scivola e la fascia si stringe a ogni sfida. Ice ricorda com'è andata le altre volte e lo dice alla radio. Alla fine un grafico mostra la traiettoria, il tempo in linea, i controsterzi e il margine. Il taccuino segna tutti gli esiti; tre vittorie cambiano la sua scena nel finale. La corsa dura al massimo dieci secondi e non si salva a metà. In **Minigiochi liberi** c'è la serie di sei sfide.

| | |
|---|---|
| ![Ice sterza](docs/immagini/sterzata.png) | ![Lo schianto](docs/immagini/schianto.png) |

### Il duello al drive-in

Dal giorno dopo la prima corsa, la mattina, fra le scelte compare **Affronta Ice**. Si combatte una volta sola. Ogni scambio si sceglie una mossa: la difesa giusta lascia l'avversario scoperto e ti ridà fiato.

![Il duello: un affondo a segno fra i fari delle due auto](docs/immagini/duello.png)

| Tasto | Mossa | Effetto |
|---|---|---|
| 1, ← o → | schivata | evita l'affondo |
| 2 o ↓ | parata | ferma il fendente |
| 3 o ↑ | affondo | costa 2 di fiato, toglie 3 |
| 4 o Spazio | fendente | costa 1 di fiato, toglie 1 |
| P o Esc | pausa | salvataggio, ritirata |

Tre ritmi: **a turni**, **a tempo** (2,8 secondi per rispondere) e **a occhio**, dove la mossa non è scritta e va letta dalle mani dell'avversario.

| Esito | Conseguenza |
|---|---|
| Vinci | Ken si fida di più e il raid di oggi è annullato |
| Perdi | ti svegli ferito al Melville |
| Parità dopo 18 scambi, o ritirata | perdi la mattina: si riprende alle 15 |

Alla fine un riepilogo conta colpi, difese, contrattacchi e ritardi, scambio per scambio. L'esito resta nel taccuino e cambia l'epilogo. Il duello si salva anche a metà. In **Minigiochi liberi** ci sono quattro rivali: Nick, Eddie, Billy Bob e Ice, ognuno con le sue sequenze, i suoi colori e le sue battute.

| | |
|---|---|
| ![Ice al tappeto](docs/immagini/tappeto.png) | ![Il riepilogo](docs/immagini/riepilogo.png) |

### La stanza in fiamme

Dal secondo giorno, le mattine in cui hai meno di quattro cariche, fra le scelte compare **Esamina il campione**. Biff ha una pietra che scotta. Puoi avvertirlo, salvare il suo quaderno o tornare indietro senza perdere nulla.

![L'incendio: acqua sullo zoccolo, schiuma sul campione, fumo che sale](docs/immagini/incendio.png)

| Scelta | Focolai | Se spegni tutto | Se perdi |
|---|---|---|---|
| Avverti Biff | 2 | una carica in più | ti svegli intossicato al Melville |
| Salva il quaderno | 4 | una carica e un punto di fiducia di Biff | ti svegli intossicato al Melville |

| Tasto | Azione |
|---|---|
| 1-8 o clic | getto su quella zona; arriva dopo due turni |
| Spazio | attendi un turno, o spara con la mira libera |
| F | acqua o schiuma |
| E | stacca la corrente |
| G | ventola: a destra, a sinistra, spenta |
| M | mira guidata o libera (frecce, o mouse e clic) |
| R | a turni o in tempo reale |
| P o Esc | pausa, salvataggio, fuga |

Il calore non deve arrivare a 20. Il fumo fitto nasconde i numeri: la ventola lo porta via, ma il fuoco corre più in fretta sottovento. Quando la presa è in corto l'acqua dà la scossa, e tre scosse chiudono la partita. La schiuma non conduce e protegge la zona, ma le cariche sono tre.

Il rapporto finale mostra getti a segno, scosse, fumo massimo, il calore turno per turno e che cosa resta di ogni mobile. L'esito resta nel taccuino e cambia l'epilogo. L'incendio si salva anche a metà. In **Minigiochi liberi** ci sono sei allarmi, da tre a otto focolai.

| | |
|---|---|
| ![Il fumo fitto nasconde i numeri](docs/immagini/fumo.png) | ![Il rapporto finale](docs/immagini/rapporto.png) |

### Ali sulla valle

Una volta per atto, nei giorni in cui un distretto rischia danni, fra le scelte compare **Vola con Louie**. Non consuma tempo. Si decolla dal piazzale del drive-in, si fotografa una colonna di formiche in marcia e si torna con il carburante che c'è.

![In volo sopra la colonna di formiche](docs/immagini/volo.png)

Ogni settore costa 1 unità di carburante, 3 dove soffiano le raffiche. Il serbatoio basta per la rotta migliore, con due unità di margine. Se consegni le foto, il rapporto e il taccuino mostrano quale distretto sarà attaccato nei tre giorni seguenti e con quanti danni. Le promesse fatte ai contatti possono ancora cambiare quei piani.

| Tasto | Azione |
|---|---|
| Frecce o clic | un settore alla volta; alla cloche ← → virano e ↑ ↓ danno gas |
| Mouse tenuto premuto | alla cloche, l'aereo segue il puntatore |
| R | a settori o alla cloche, anche in volo |
| Spazio | fotografa |
| F | quota bassa, media, alta |
| G | mostra la rotta migliore sul radar |
| M | carta della valle |
| J | album |
| E, H | nel volo libero: ora del giorno e vento |
| P o Esc | pausa, salvataggio, abbandono |

L'**album** raccoglie 27 luoghi della valle e la colonna di formiche, con un voto da una a tre stelle: contano distanza, quota e ali dritte. Resta fra una partita e l'altra. In **Minigiochi liberi** il volo libero apre tutta la valle, senza carburante: 60 × 60 settori, dall'alba alla notte, e dalla carta si raggiunge qualunque punto con un clic.

Le foto valgono anche un jet in più per il convoglio dello stesso atto, quindi conviene volare prima di schierare i carri.

| | |
|---|---|
| ![La città di notte, dal volo libero](docs/immagini/volo-notte.png) | ![Main Street fotografata a bassa quota](docs/immagini/volo-foto.png) |
| ![Il rapporto con i prossimi attacchi](docs/immagini/volo-rapporto.png) | ![Louie offre il biplano](docs/immagini/louie.png) |

### Fronte di sabbia

Una volta per atto, nei giorni in cui un distretto rischia danni, **Schiera i carri** porta tre carri della Guardia a tenere la strada finché passa un convoglio. Costa un turno della giornata.

![Una cannonata sulla linea Nord, durante una tempesta](docs/immagini/convoglio.png)

La battaglia dura otto turni, con un ordine per turno. Un carro colpisce la formica più vicina della sua linea; un jet abbatte tutte quelle di una linea, ma ce ne sono due, o tre con le foto di Louie. Poi le formiche avanzano: quelle sotto la barra rossa mordono e tolgono 10 dei 25 punti di corazza. Le frecce sul bordo destro dicono da dove arrivano i rinforzi; con la tempesta spuntano più vicini.

Con tutti i carri salvi il raid della notte è annullato. Con un carro perduto fa un danno in meno. Con due carri perduti, o con la ritirata, passa.

| Tasto | Azione |
|---|---|
| 1–3 | spara il carro Nord, Centro o Sud |
| 4–6 | manda un jet sulla linea |
| ↑ ↓ o mouse, Spazio o clic | sceglie la linea, dà l'ordine |
| F | cannone o jet |
| G | il sergente consiglia l'ordine migliore |
| R | a turni, o in tempo reale: sette secondi per ordine, poi i carri sparano da soli |
| J | ruolino dei carri |
| P o Esc | pausa, salvataggio, ritirata |

I nove carri, tre per zona, hanno nome, sergente e una storia. Il **ruolino** conta battaglie, formiche, morsi e perdite di ciascuno, resta fra una partita e l'altra, e chi viene perduto torna con un numero in più. Il rapporto finale dice anche quanti carri si potevano salvare. In **Minigiochi liberi** si scelgono zona, tempo, ora del giorno e da zero a tre jet.

| | |
|---|---|
| ![Il convoglio passa](docs/immagini/convoglio-passa.png) | ![Un jet di notte sull'acquedotto](docs/immagini/convoglio-notte.png) |
| ![Il rapporto](docs/immagini/convoglio-rapporto.png) | ![Il ruolino dei nove carri](docs/immagini/carri.png) |

### La strada del ritorno

Quando un raid fa danni, uno sciame può superare la prima linea, al massimo una volta per atto. Il giorno dopo minaccia un secondo distretto, e un contatto è rimasto là. **Soccorri** ti porta sul posto: lo raggiungi a piedi, lo riporti al furgone. Non costa turni.

![Biff ha acceso i fari e segue il Doc verso il furgone](docs/immagini/soccorso.png)

Quattro formiche si muovono solo quando ti muovi tu. Da lontano non ti vedono; una volta agganciate non mollano più, e portano una barra rossa. Hai tre ferite, due razzi che le attirano per nove passi e ottanta passi prima del buio. Le frecce intorno al Doc diventano rosse dove verresti morso.

Se torni in due, la fiducia sale di uno e il distretto è salvo. Se fallisci, rinunci o non vai, la sera perde un punto.

| Tasto | Azione |
|---|---|
| Frecce o clic sul campo | cammina; tenendo premuto continua, ma si ferma prima di un morso |
| Spazio | lascia un razzo |
| U | aspetta un passo |
| G | mostra una via che riporta a casa |
| R | a passi, o in tempo reale: se stai fermo, loro no |
| J | le firme sul sedile |
| P o Esc | pausa, salvataggio, rinuncia |

Ognuno dei cinque è rimasto fuori per un motivo suo, con il suo mezzo accanto, e una volta raggiunto aiuta a modo suo:

| Contatto | Aiuto |
|---|---|
| Dusty | la portante della radio stordisce le formiche per cinque passi |
| Louie | un razzo in più, dal cruscotto del biplano |
| Ken | il primo morso non conta |
| Biff | accende i fari: le formiche perdono la pista e vedono la metà |
| Wells | una fiala di feromone le attira per dieci passi, e i razzi durano di più |

Il rapporto disegna sulla mappa l'andata e il ritorno, con razzi e morsi. **Le firme sul sedile** contano uscite, ritorni, passi migliori, razzi e ferite di ciascuno, e restano fra una partita e l'altra. In **Minigiochi liberi** si scelgono zona, contatto, ora, tempo e da due a sei formiche.

| | |
|---|---|
| ![Il rapporto](docs/immagini/soccorso-rapporto.png) | ![Le firme sul sedile](docs/immagini/firme.png) |
| ![Di notte, con la torcia](docs/immagini/soccorso-notte.png) | ![La chiamata](docs/immagini/soccorso-chiamata.png) |

### Nel formicaio

L'ultima notte, **Entra nel nido** apre due livelli da giocare. Ogni prova superata vale una vita, due getti e sei secondi di fuga; ogni promessa mantenuta un getto in più dal minatore.

| Tasto | Azione |
|---|---|
| Frecce o WASD, clic su scena, radar o carta | muoviti |
| G | segui la pista verso la meta, o fermati |
| Spazio | lanciafiamme, verso la formica più vicina |
| F | getto lungo o breve (metà combustibile, metà portata) |
| E | scendi, innesca la carica, soccorri, risali |
| R | deviazione: il minatore al primo livello, la radio al secondo |
| M | carta del livello |
| P o Esc | pausa, salvataggio, ritirata |

Si può salvare in qualunque punto. Ogni mattina il gioco salva anche da solo, in un file a parte. Perdere il primo piano della finestra mette in pausa. Tutti i tasti qui sopra, tranne Esc, Invio e i numeri, si possono cambiare, e i suggerimenti nel gioco seguono quelli scelti. Tre nastri registrati, il minatore salvo e la radio accesa aprono il finale segreto.

### Musica, annali, obiettivi

**Musica (F4).** Ci sono i diciassette brani del gioco, ognuno nelle due versioni originali. Quella Amiga legge gli spartiti Aegis Sonix con i loro strumenti campionati; quella DOS suona le sequenze scritte per il Roland MT-32 con timbri sintetizzati dal motore. *Generic 3* esiste solo su Amiga. Il brano segue la scena: colonia, fattorie, Elmer, Ida, ospedale, duelli, notte. La pagina ha cinque volumi (generale, musica, effetti, motore, ambiente), la scelta della versione, quando suonare, il ritorno alle impostazioni di partenza e un giradischi con forma d'onda e livelli dei quattro canali. Ogni voce ha una spiegazione, vale subito e si salva.

**Annali (F3).** Cinque schede:

- *Questa pellicola*: sei grafici giorno per giorno, fra cui distretti, danni della notte, fiducia, emergenze, minuti al volante e umore del paese. Con il mouse si legge lo stesso giorno in tutti;
- *Tutte le pellicole*: data, finale, notti, distretti, fiducia, nastri, punti, tempo;
- *Totali e primati*: la somma di tutto e il meglio in una sola pellicola;
- *Minigiochi*: prove, riuscite, serie e primati;
- *Il tuo tempo*: quanto ne è passato in ogni parte del gioco.

I conti si ricavano dallo stato della partita: ricaricare un salvataggio non conta due volte, e una pellicola lasciata a metà e poi ripresa resta una sola.

**Obiettivi (F2).** Sono 286 in nove categorie, da bronzo a platino, ognuno con la sua icona in pixel art, 48 × 48. La galleria mostra come si ottengono, a che punto sei e i quattro più vicini. L'avviso compare durante il gioco e aspetta se copre una pagina. Stanno in [`data/obiettivi.tsv`](data/obiettivi.tsv), un file leggibile con le istruzioni in testa: si aggiungono o si cambiano obiettivi, nomi, soglie e icone senza ricompilare. Un errore viene segnalato con il numero della riga.

| | |
|---|---|
| ![Obiettivi](docs/immagini/obiettivi.png) | ![Le icone](docs/immagini/icone.png) |
| ![Questa pellicola, giorno per giorno](docs/immagini/annali.png) | ![Totali e primati](docs/immagini/totali.png) |
| ![Musica e suoni](docs/immagini/musica.png) | ![Un obiettivo raggiunto](docs/immagini/avviso.png) |

### Impostazioni, velocità, gamepad

**F10** apre sei pagine, con trentotto voci e i tasti. Ogni voce ha una spiegazione, vale subito e si salva; una pagina, o tutto, si riporta com'era.

- **Schermo.** L'immagine riempie la finestra: in proporzione, stirata o a multipli interi. I punti possono essere puliti (bordi uguali a qualunque grandezza), netti o morbidi. Ci sono righe da monitor a tubo, luminosità, contrasto, colori (a zero diventa un film in bianco e nero del 1951), toni di mezzo, una correzione per chi confonde certi colori, sincronia e limite dei quadri.
- **Suono.** Un volume per ogni famiglia, versione della musica, mono, suono in secondo piano.
- **Tastiera e gamepad.** Venticinque azioni, due tasti ciascuna più uno del gamepad. Un tasto già preso passa alla nuova azione, e il gioco dice a chi l'ha tolto. Sul gamepad la levetta destra muove il puntatore e il grilletto destro clicca; vibrazione e zona morta si regolano.
- **Gioco.** Velocità dal 25 al 200 per cento: cambia solo il ritmo, mai le regole. Le prove in tempo reale fatte al rallentatore finiscono negli annali per conto loro, fuori da primati, serie e obiettivi. Salvataggio automatico mai, ogni mattina o dopo ogni scelta.
- **Interfaccia.** Alto contrasto, durata degli avvisi, mirino, puntatore, movimento fluido.

| | |
|---|---|
| ![Le impostazioni dello schermo](docs/immagini/impostazioni.png) | ![I tasti](docs/immagini/tasti.png) |
| ![Colori a zero: un film del 1951](docs/immagini/bianconero.png) | ![Le mod, con una da correggere](docs/immagini/mod.png) |
| ![Studia il gioco](docs/immagini/studio.png) | ![Con i fosfori ambra](docs/immagini/ambra.png) |

### Mod

![Le mod nel gioco](docs/immagini/en/mods.png)

**F8** apre le mod: cartelle di soli dati che cambiano parole, immagini, suoni, musica, obiettivi, colori, orari e caratteri. *Studia il gioco* mostra ogni pezzo, 714 immagini comprese, e lo copia nella propria mod con un tasto. Un errore viene spiegato con file, riga e motivo, e la mod resta spenta. Si esportano in un solo file e si installano trascinandole sulla finestra. Quelle che cambiano le regole hanno partite e annali separati. Quattro esempi stanno in [`mod`](mod), la guida in italiano e in inglese in [`docs/MOD.md`](docs/MOD.md).

## Compilare

Servono un compilatore C++20 (provato con g++ 14), CMake 3.25, Ninja e SDL3 3.2 o successiva. Su Debian 13:

```bash
sudo apt install g++ cmake ninja-build libsdl3-dev
```

```bash
git clone https://github.com/Indr1d-C0ld/Segnale-57.git
```

```bash
cd Segnale-57 && ./gioca.sh
```

`gioca.sh` compila la prima volta e avvia. Se i dischi stanno in una cartella `pre_assets` dentro il repository, `engine/costruisci.sh` ne ricava subito le risorse in `data/estratti`; altrimenti le chiede il gioco. La cartella è esclusa da Git.

| Comando | Che cosa fa |
|---|---|
| `engine/costruisci.sh` | compila in `engine/build` |
| `engine/costruisci.sh --prove` | compila e lancia le [prove](#prove); servono i dischi |
| `tools/pacchetto.sh` | costruisce i pacchetti per Linux, Debian e Windows, con le impronte |
| `segnale57 --seme N` | comincia la pellicola numero N, da 0 a 999999 |

`tools/pacchetto.sh` cerca SDL3 in `tools/deps/sysroot`; per Windows usa llvm-mingw e la SDL3 per MinGW, con le posizioni spiegate in [`tools/windows.cmake`](tools/windows.cmake).

## La ricetta: un gioco senza i file del gioco

Il motore usa materiale di due provenienze: il nostro e quello di Cinemaware. Il primo si può distribuire, il secondo no. [`data/ricetta.bin`](data/ricetta.bin), 4,8 MB, li tiene separati.

- È una lista di istruzioni di due soli tipi: *scrivi questi byte* e *copia tanti byte da quel punto dei dischi*.
- I byte scritti per intero sono i nostri: gli interni, i ritratti e gli oggetti disegnati per il progetto, i testi, le tabelle.
- Tutto il resto è una copia, quindi senza i dischi non esiste. I fondali originali, per esempio, sono 2,2 MB, e di loro la ricetta contiene 2.578 byte di intestazioni e giunture.

Il gioco legge i dischi da solo, senza strumenti esterni: archivio ZIP, file system OFS dell'Amiga con le somme di controllo, archivi del gioco, compressione LZW, figure a piani di bit con compressione RLE, campioni 8SVX. Calcola anche la rete dei passaggi dei sei labirinti. Alla fine confronta l'impronta del risultato: deve essere identico, byte per byte, a quello da cui la ricetta è nata.

Il codice sta in [`engine/grafica/origini.cpp`](engine/grafica/origini.cpp), lo strumento che scrive la ricetta in [`engine/strumenti/ricetta.cpp`](engine/strumenti/ricetta.cpp).

## Che cosa c'è nel motore nuovo

La campagna dell'episodio **La quarta bobina**: tre atti, cinque contatti con le loro storie in due tempi, sei anomalie, le prove di fine atto, i finali, la difesa con il mirino, salvataggio, effetti sonori originali. La mattina al Melville viene da *Turno di notte*: quattro diagnosi possibili secondo ciò che è successo prima, due piani, due pattuglie. La sfida con Ice viene da *Polvere e cromo*. Dell'incendio ci sono sia le scelte del quaderno sia la mira libera, corrente, fumo e schiuma. La discesa usa i sei labirinti originali, con le regole di *Radio Buio* e il getto dosato della *Riserva di Elmer*.

| Cartella | Contenuto |
|---|---|
| [`engine/nucleo`](engine/nucleo) | Regole della campagna. Deterministiche: seme e scelte bastano a ricostruire la partita |
| [`engine/grafica`](engine/grafica) | Tela indicizzata, caratteri, archivio delle risorse, interprete dei filmati MovE |
| [`engine/app`](engine/app) | Gioco senza SDL, finestra SDL3, banco di prova, fotografie |
| [`engine/strumenti`](engine/strumenti) | La ricetta, il simulatore di partite, l'estrattore usato durante lo sviluppo |
| [`engine/piattaforma`](engine/piattaforma) | Icona, file per Debian e per Windows |
| [`data`](data) | Obiettivi, guida, caratteri, ricetta |
| [`mod`](mod) | Le mod comprese, da usare come esempio |
| [`enhanced`](enhanced) | I sorgenti del prototipo HTML/JavaScript, episodi fino al 042: fanno da riferimento per le prove |
| [`analysis`](analysis) | Gli script del reverse engineering delle versioni Amiga e DOS; i risultati in [`docs/RESEARCH.md`](docs/RESEARCH.md) |
| [`tools`](tools) | I pacchetti |

I fondali originali sono 320 × 200. Il motore li triplica con Scale3x, che arrotonda le diagonali senza inventare colori, e calcola luce, retino e notte a risoluzione piena. Nel formicaio il terreno è ricalcolato alla risoluzione piena: pareti e sassi hanno un rilievo che la lampada illumina di taglio, e la roccia fa ombra.

All'ospedale le due piante originali sono mostrate pixel per pixel, con neon, torce e luce che si ferma ai muri. Il prototipo HTML le disegna scambiate fra i due piani, e i percorsi attraversano una parete: qui ogni piano ha la sua.

Sulla strada, abitacolo, montagne e auto di Ice sono dell'originale; cielo, asfalto, sabbia, pali e cactus sono calcolati a risoluzione piena, con una luce diversa per ogni sfida. Il rombo del motore è sintetizzato. Nel prototipo HTML le strisce dell'asfalto scorrono al contrario: qui vengono verso di te.

Al drive-in i duellanti sono le figure originali, ingrandite quattro volte con Scale2x. Piazzale, auto e fari sono calcolati: ogni faro proietta le ombre vere dei due corpi. Due teste sollevate hanno i colori guasti nell'atlante, e al loro posto si usa quella ferma. La sala di Nettuno, con assi, intarsio, panche e luce di candele, è calcolata allo stesso modo.

In casa la stanza, la mano, il filmato della pietra e le fiamme sono dell'originale. Le fiamme alimentano un campo di calore calcolato pixel per pixel: da lì vengono lingue di fuoco, luce sulle pareti e faville. Fumo, acqua, schiuma, scariche, ventola ed estintore sono nuovi.

Dal biplano la valle è la mappa originale per intero, 19.200 × 12.000 pixel. Aereo e formiche sono dell'originale: il biplano è ingrandito otto volte e ruotato pixel per pixel, con le ali che si accorciano in virata. Nuvole e loro ombre, sabbia nel vento, traffico, uccelli, luci notturne e fotografie sono calcolati.

Nella battaglia del convoglio carri, jet, formiche, tane, esplosioni ed equipaggi sono dell'originale. Il terreno è un settore della mappa, triplicato. Camion, fari, bagliori, ombre e sabbia nel vento sono calcolati.

Sulla strada del ritorno terreno, formiche, biplano, fumo e razzi sono dell'originale. Le persone sono modellate e illuminate pixel per pixel, ognuna con i suoi abiti; furgoni, volante, generatore, casse, torcia e bagliori sono nuovi. L'aiuto dei contatti, l'attesa e il tempo reale non ci sono nel prototipo.

Nella valle la carta, i fondali, Elmer e Dusty sono dell'originale, come le frasi quotidiane di Dusty e quelle di Elmer sulle taniche. Il camion segue le strade disegnate, cercate sulla carta stessa; veicoli, polvere, colonne, insegne, lente e tramonto sono nuovi, come i ritratti dei luoghi e quello che si vede dal finestrino.

Nel paese ventisette volti sono dell'originale, con le loro bocche e i loro sguardi; gli altri undici vengono dal prototipo, ridotti a 48 colori. Le sette stanze delle visite, le tre del turno di notte, Main Street al buio e i trentotto oggetti vengono dal prototipo, riportati a 960 × 540 e a 256 colori; pioggia e polvere dietro i vetri, sagome alle finestre, luci tremolanti, segni degli eventi, cornici, ombre e scrivania dei fascicoli sono del motore. Il registratore è disegnato dal motore. Il giornale, con carta, testata e fotografie retinate, è nuovo, come il cerchio dei legami e il radar esteso.

I salvataggi ricordano quali episodi erano attivi. Una partita iniziata prima dell'ospedale, di Ice, del duello, dell'incendio, del volo, del convoglio, del soccorso, della valle, degli abitanti, del passaparola, delle visite, delle uscite notturne o di Neptune prosegue senza. L'album delle fotografie, il ruolino dei carri, le firme e il passaporto stanno in quattro file a parte, accanto al salvataggio, come gli annali con gli obiettivi (`.annali`), le scelte di ascolto (`.ascolto`), le impostazioni (`.impostazioni`) e il salvataggio automatico (`.auto`).

## Prove

```bash
engine/costruisci.sh --prove
```

Quindici prove su diciannove confrontano il motore con il prototipo JavaScript. Leggono le tabelle di ricerca ricavate dagli originali (`analysis/research` ed `enhanced/timetable.json`), che qui non ci sono: le produce la compilazione del tag [`v0.42.0`](https://github.com/Indr1d-C0ld/Segnale-57/tree/v0.42.0) con le proprie copie Amiga e DOS. Senza, si saltano da sole; quelle sull'applicazione chiedono solo i dischi Amiga.

- **confronto_js** gioca 3.300 partite a caso, divise in parti uguali fra ventiquattro gruppi di episodi (da nessuno a tutti, abitanti compresi), in C++ e con il JavaScript originale e confronta l'intero stato dopo ogni scelta, comprese quelle da rifiutare. Un controllo più ampio su 32.000 partite (1.615.269 scelte) era risultato identico prima della valle; con la valle, 8.800 partite (854.902 passi) sono identiche, e con gli abitanti altre 9.000 (1.168.712 passi), e con piste, incendi e voci altre 5.400 (779.681 passi). Con visite, prove e inchieste, 1.050 partite (164.033 passi) sono identiche; con turni, clima e notti altre 1.200 (206.021 passi).
- **confronto_riserva** confronta 1.000 partite guidate verso Elmer, con taniche e generatori, che a caso si incontrano di rado: 63.100 passi identici.
- **confronto_paese** confronta 500 partite guidate verso gente, legami e nastri. Come le altre, ripete ogni scelta nel JavaScript originale e confronta l'intero stato.
- **confronto_voci** confronta 300 partite guidate verso piste, incendi e passaparola. Un controllo su 1.500 partite (371.980 passi) è risultato identico.
- **confronto_visite** confronta 300 partite guidate verso inviti, fascicoli e inchieste. Un controllo su 400 partite (102.080 passi) è risultato identico.
- **confronto_notti** confronta 300 partite guidate verso turni di notte, seconde visite e uscite dopo il coprifuoco. Un controllo su 500 partite (175.094 passi) è risultato identico.
- **confronto_nettuno** confronta 500 partite guidate verso Jackie e Billy Bob, in tutte le svolte dell'episodio. Un controllo su 300 partite (77.157 passi) è risultato identico.
- **confronto_discesa** fa lo stesso con 32 spedizioni nel formicaio, guidate da un pilota che ogni tanto sbaglia. Un controllo su 200 spedizioni (1.314.046 passi) è risultato identico.
- **confronto_ospedale** confronta 3.000 fughe mossa per mossa e controlla che da ogni partenza esista una via, con e senza kit. Un controllo su 40.000 fughe (892.684 mosse) è risultato identico.
- **confronto_sfida** confronta 1.500 corse passo per passo e controlla che ognuna si possa vincere. Un controllo su 12.000 corse (2.765.807 passi) è risultato identico.
- **confronto_lame** confronta 5.000 duelli scambio per scambio. Un controllo su 40.000 duelli (400.865 scambi) è risultato identico.
- **confronto_incendio** confronta 1.500 incendi passo per passo, con ordini a caso e ordini prudenti. Un controllo su 20.000 incendi (5.038.816 passi) è risultato identico, e il pilota prudente li spegne sempre, da uno a otto focolai.
- **confronto_volo** confronta 3.000 voli mossa per mossa, sulla rotta migliore o a caso. Un controllo su 20.000 voli (437.266 mosse) è risultato identico, e sulla rotta migliore si rientra sempre.
- **confronto_fronte** confronta 6.000 battaglie del convoglio ordine per ordine. Un controllo su 40.000 battaglie (301.275 ordini) è risultato identico, e con gli ordini migliori si salvano tutti e tre i carri in 39.987 casi; negli altri 13, tutti con due jet e tempesta, se ne salvano due.
- **confronto_soccorso** confronta 3.000 soccorsi passo per passo. Un controllo su 20.000 soccorsi (642.534 passi) è risultato identico. In più cerca la via di casa da 1.539 partenze, con le regole del prototipo e con ognuno dei cinque contatti: c'è sempre.
- **pagine** controlla che le 286 icone siano tutte diverse, che nomi e descrizioni stiano nel riquadro in due lingue, che gli annali di 40 partite interrotte e riprese tornino con lo stato e si rileggano uguali, e che ogni brano suoni e finisca. Cerca apposta le mosse rare legate agli obiettivi e clicca sui pulsanti di una schermata appena chiusa, che non devono più rispondere.
- **opzioni** controlla che ogni impostazione si scriva, si rilegga e sia spiegata, che l'immagine riempia la finestra nei tre modi, che riassegnare un tasto funzioni nel gioco, che aprire le impostazioni fermi un minigioco, che il rallentatore non tocchi i primati e che il salvataggio automatico si riprenda.
- **ingresso** prova il primo avvio: file rovinati, dischi uno alla volta e tutti insieme, con e senza i MIDI; le risorse ricostruite devono essere uguali byte per byte a quelle estratte.
- **mod** copia tutti i pezzi del gioco in una mod e verifica che, accesa, non cambi niente; la esporta e la reinstalla; prova tredici mod rovinate, trecento pacchi con byte a caso e uno che cerca di scrivere fuori posto; accende e spegne gli esempi controllando che la partita resti.
- **interfaccia** gioca 60 partite passando da tasti e clic, disegna ogni schermata, salva e ricarica, e verifica che i caratteri abbiano tutte le lettere dei testi.

## Testi

Gli 857 testi in italiano e in inglese sono stati riletti tutti. Le correzioni stanno in `engine/strumenti/correzioni.tsv`: `estrai.mjs` le applica da solo e si ferma se una non trova più il suo testo.

## Tabella di marcia

Ogni tappa porta un gruppo di episodi del prototipo e lo confronta con il JavaScript prima di aggiungere novità.

1. ✅ Nucleo, scena, mappa, taccuino: *La quarta bobina*
2. ✅ Discesa nel formicaio: minatore, radio, regina, fuga, finale segreto
3. Minigiochi: ✅ ospedale, ✅ Ice, ✅ duello, ✅ incendio, ✅ biplano, ✅ convoglio, ✅ soccorso
4. ✅ Valle libera: viaggi a minuti, KBUG, carburante, colonia
5. ✅ I 38 abitanti: ✅ vita quotidiana, legami, nastri, giornale; ✅ indagini personali, incendi di quartiere, passaparola; ✅ visite, prove, inchieste; ✅ eredità, clima, uscite notturne
6. ✅ Musica (i MIDI DOS e gli spartiti Amiga), annali e statistiche, obiettivi con icone
7. ✅ Impostazioni, modi dello schermo, velocità, tasti e gamepad, mod
8. ✅ Bilanciamento misurato con partite simulate, rilettura dei testi del gioco
9. ✅ *La figlia di Nettuno*: tre giorni con Jackie e Billy Bob
10. Prove con giocatori veri; ascolto delle musiche a confronto con gli originali

## Il prototipo

Questo repository ospitava *It Came From the Desert Enhanced*, un'edizione HTML/JavaScript costruita sui dati originali e arrivata all'episodio 042. È stata il banco su cui sono nate le regole, e il motore C++ si confronta ancora con lei. La si ritrova intera, con le istruzioni per costruirla, nel tag [`v0.42.0`](https://github.com/Indr1d-C0ld/Segnale-57/tree/v0.42.0).

## Domande frequenti

**«Questi dischi non sono quelli dell'edizione che il gioco conosce».** Una delle immagini è diversa da quelle nella [tabella](#il-primo-avvio): un'altra lingua, una copia modificata o un salvataggio scritto sul disco. Serve un'immagine integra.

**Basta la versione DOS?** No: la grafica e i suoni vengono da quella Amiga. Dalla DOS si prendono soltanto le musiche.

**Dove trovo i dischi?** Qui no, e nemmeno nelle segnalazioni. Serve la propria copia.

**Come si cambia lingua?** Con **L** in qualunque momento. La prima volta il gioco segue la lingua del sistema.

**Una mod blocca il gioco.** Al secondo avvio il gioco le tiene tutte ferme e dice quale era accesa.

**Qualcosa non va.** Apri una [segnalazione](https://github.com/Indr1d-C0ld/Segnale-57/issues) con versione, sistema, numero della pellicola, giorno e che cosa hai fatto. Non allegare dischi né risorse estratte.

## Che cosa manca

- La versione per Windows è provata con Wine, non ancora su un Windows vero.
- Il gamepad è provato con eventi simulati, le musiche a confronto con gli originali non sono ancora state riascoltate da qualcuno.
- La difficoltà è misurata con partite simulate: i pareri di chi gioca sono i benvenuti.

## Diritti

Segnale 57 è un progetto indipendente di [Indr1d-C0ld](https://github.com/Indr1d-C0ld), senza legami con Cinemaware o con chi ne detiene i diritti. *It Came from the Desert*, la sua ambientazione, la grafica, i suoni e le musiche appartengono ai rispettivi titolari; qui compaiono soltanto nelle schermate che illustrano il gioco.

- Codice e materiale nostro: [GPL-3.0](LICENSE). Codice, testi e grafica nuova sono stati realizzati con l’assistenza dell’IA.
- Caratteri: Terminus Font di Dimitar Toshkov Zhekov, [SIL OFL 1.1](data/caratteri/LICENZA.txt).
- I pacchetti contengono SDL3 (licenza zlib) e, per Linux, sndio (ISC); le licenze sono nella cartella `licenze`.
