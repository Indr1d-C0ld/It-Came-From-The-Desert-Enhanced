#pragma once
// La campagna dei quindici giorni: stato, scelte possibili, conseguenze. Niente SDL, niente grafica, niente orologio:
// stesso seme e stesse scelte danno sempre la stessa partita. È la traduzione di campaign-core.js + serial.js + director.js
// (episodio «La quarta bobina»), confrontata passo per passo con il JavaScript da engine/test/confronto.sh.
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace nucleo {

inline constexpr int GIORNI = 15, LUOGHI = 40, ASSENTE = -30000, ABITANTI = 38;

// Il calendario originale: orario[giorno][luogo][0 = ore 9, 1 = ore 15], negativo se non c'è niente da scoprire, ASSENTE se il luogo quel giorno
// non esiste. Con le strade: minuti da un luogo all'altro, posto sulla carta e apertura
struct Orari {
  struct Posto { int x = 0, y = 0, apre = 0, chiude = 0; bool visibile = false; };
  std::array<std::array<std::array<int, 2>, LUOGHI>, GIORNI> giorni{};
  std::array<std::array<int, LUOGHI>, LUOGHI> minuti{};
  std::array<Posto, LUOGHI> posti{};
  const auto& operator[](std::size_t g) const { return giorni[g]; }
};

enum class Fase { giornata, prova, finale, conclusa };

// I numeri delle scelte sono gli stessi del JavaScript: restano validi nei salvataggi e nel confronto
enum Scelta : int {
  INDAGA = 0, PRESIDIA = 1, AIUTA = 2, RIFORNISCI = 3, RIPARA = 4, MINA = 5, TELEFONA = 6, ASPETTA = 7, MIRA = 8,
  RISPOSTA = 10,          // 10..14
  NIDO = 20, PONTE_AEREO = 21, BARRICATE = 22,
  NIDO_VINTO = 23, NIDO_PERSO = 24,                // esiti della discesa giocata; 25..27: vinta, con i soccorsi 1..3
  PATTO = 30,             // 30, 31
  RITORNO = 32,           // 32, 33
  REGISTRA = 40, CONTIENI = 41,
  RESTA = 50, EVASO = 51, EVASO_KIT = 52,          // il mattino al Melville: a letto, fuori, fuori con il kit
  ICE_STERZA = 60, HAI_CEDUTO = 61, IMPATTO = 62,  // gli esiti della sfida in auto
  CONVOGLIO_SALVO = 80, CONVOGLIO_FERITO = 81, CONVOGLIO_PERSO = 82,   // il fronte di sabbia: nessun carro perduto, uno, due o ritirata
  VOLO_RIUSCITO = 90, VOLO_PERSO = 91,             // la ricognizione col biplano di Louie
  SOCCORSO_RIUSCITO = 100, SOCCORSO_PERSO = 101,   // il contatto tagliato fuori: riportato a casa, o no
  LAMA_VINTA = 70, LAMA_PERSA = 71, LAMA_PARI = 72,   // gli esiti del duello al drive-in; pari anche chi si ritira
  FUOCO_SPENTO = 110, FUOCO_PERSO = 111,           // l'incendio in casa del Doc
  QUADERNO_SALVO = 112, QUADERNO_PERSO = 113,      // lo stesso, dopo essersi fermati a salvare il quaderno di Biff
  CHIAVE = 410, LIQUIDO, BOB_VINTO, BOB_FERISCE, BOB_LASCIATO, JACKIE_PARLA,      // la figlia di Nettuno (nettuno.cpp)
  // La valle libera (valle.cpp): si agisce fra un appuntamento e l'altro, a minuti
  VAI = 500,              // 501..539: il luogo
  LAVORA = 540, FRUGA = 541, BASE = 542, PREPARA = 543, RINFORZA = 544,   // 544..546: il distretto
  ASPETTA_ORA = 547, RIAGGANCIA = 548, SPEGNI = 549,
  DEVIA = 550, INTERVIENI = 551, COLLABORA = 553,  // 553..557: con chi
  ASPETTA_POCO = 558, ACCOMPAGNA = 560,            // 560..564: chi
  SALVA_ELMER = 565, SGOMBRA = 566, TANICA = 570, GENERATORE = 571,       // 571..573: il distretto
  RONDA_CARICA = 575, RONDA_MURO = 576, RONDA_ANNULLA = 577, LIBERA = 578, ESCA = 579,
  VAI_VIA = 600,          // 601..639: con una tappa, quando conviene
  // Legami, nastri e scia (legami.cpp)
  CAMBIA_RISERVA = 650, PARLATENE = 655,           // 650..654: con chi
  CERCA_PROVA = 660, DA_RAGIONE = 661, RIUNISCILI = 663, CHIEDI_JACKIE = 664, INDAGINE_LORO = 665, DECIDONO = 666, PROVA_NASTRO = 667,   // 661, 662: a chi; 665..667 non sono mosse
  AL_RADAR = 670, RECUPERA = 680,                  // + il nastro, 0..2
  // La gente (paese.cpp): + il numero dell'abitante, 0..37
  ASCOLTA = 800, DAGLI_UNA_MANO = 850, SEGRETO = 900, TRADISCI = 950, CONSEGNA = 1000,
  ROGO_SPENTO = 1100, ROGO_PERSO, AVVISA, ISOLA, RISCUOTI = 1500,
  // Le sere e le carte (inchieste.cpp)
  INVITA = 1600, GUARDA = 1700, SALUTA = 1703,     // GUARDA + 0 il diario, 1 la fotografia, 2 la lettera
  FASCICOLO = 100000, RISTAMPA = 0, CHIEDI_LETTERA, INTERCETTA, PRENDI, REGGE, NON_REGGE, A_WELLS, RESTITUISCI, RICATTA,      // FASCICOLO + 10 * abitante + che cosa
  // Il turno di notte, il tempo, le uscite (notti.cpp)
  ANCORA = 1704, ESCI = 1800, RIENTRA, IN_AUTO, A_PIEDI = 1806, ATTENDI = 1810, CENTRALINO, PEDINA, ORIGLIA, FAI_IL_PIENO = 1816, METTI_IN_GUARDIA = 1817, CUSTODISCI = 1820, RIVELA = 1830,      // IN_AUTO e A_PIEDI + la finestra, METTI_IN_GUARDIA, CUSTODISCI e RIVELA + il convegno
  LASCITO = 120000, CERCA_IN_CASA = 0, MANDA_SQUADRA, RACCOGLI, CONFORTA, MANTIENI, STAMPA,                    // LASCITO + 10 * chi + che cosa
  INCHIESTA = 110000, CANCELLO = 0, CARBONE, DOMANDA, PUBBLICA, MEDIA,                 // INCHIESTA + 10 * inchiesta + che cosa
  VOCE = 2000, CHIARISCI = 40, VERIFICA = 80, IN_ONDA = 81,                         // VOCE + 100 * notizia + abitante (chiedi la fonte), o + CHIARISCI + abitante, o + VERIFICA, o + IN_ONDA
};

enum class Fatto {
  indizio, presidio, centro, aiuto, cariche, riparazione, mine, attesa, silenzio, notte, verdetto, fine, patto, ritorno, bobina, ricovero, sfida, lama, incendio, volo, fronte, breccia, invasa, soccorso, valle, radio, strada, benzina, ronda, colonia,
  legame, nastro, scia, paese, vicino, rogo, voce, casa, nettuno, referto
};
const char* nome(Fatto f);        // il nome dell'evento nel JavaScript

struct Evento {
  int giorno, minuto;                              // minuto della giornata: 540 = le 9
  Fatto fatto;
  std::vector<int> dati;
};

struct Turno { int luogo, contatto, danno, zona, scadenza, indizio, tempesta, delta = 0; };
struct Filo { int chi; int via = -1, risposta = -1; bool aiutato = false; };
struct Taglio { int bobina, scelta; };
struct Viaggio { int da, a; };
struct Duello { int giorno, da, a, esito; };
struct Battaglia { int atto, giorno, zona, esito; };
struct Breccia { int atto, giorno, zona, chi, esito = 0; };                       // la seconda incursione; esito: 100, 101, 0 = nessuno si è mosso
struct Ricognizione { int atto, esito, giorno; };

// ---- La valle libera -----------------------------------------------------------------------------------------------

enum class Esito { attesa, tu, squadra, riserva, perso, vicino };
struct Bollettino {                                // le chiamate di KBUG di oggi
  std::array<std::array<int, 2>, 5> rotte{};       // dove sono i contatti, mattina e pomeriggio
  int squadra = -1, riserva = -1, chiuso = 0;      // chiuso: il luogo rimasto ieri senza aiuto
  std::vector<int> luoghi, storie, distretti;      // una o due emergenze
  std::vector<Esito> esiti;
  int arrivo = 0, scadenza = 0;                    // ore intere
  int precedenza = 0, perso = 0, incontrato = -1;
  bool crisi = false, arrivata = false, finito = false;
  bool cambiata = false, parlato = false, saldato = false;                                                  // la riserva: cambiata, riunita alla squadra, venuta per un favore
  int locale = -1, eco = -1;                       // l'abitante intervenuto da solo; il nastro da cui viene la seconda chiamata
};
struct Intralcio { int x = 0, y = 0, raggio = 0, tipo = 0, ritardo = 0, luogo = 0; bool sgombro = false; };   // sabbia, camion, guado, detriti
struct Tratta { int da = 0, a = 0, parte = 0, arriva = 0; };                                                // minuti della giornata
enum : int { TIENE = 1, CEDE = 2, ANNULLATA = 3 };                                                          // esiti di una ronda e di una colonna
struct Ronda { int giorno = 0, chi = 0, luogo = 0, livello = 0, serve = 0, forza = 0, prima = 0, esito = 0; bool carica = false, muro = false; };
struct Colonna { int giorno = 0, da = 0, a = 0, minuti = 0, livello = 0, piano = 0; bool esca = false, mancata = false, tagliata = false; int esito = 0; };
struct Contea {
  std::array<int, 5> uscite{};                     // le emergenze risolte da ciascuno
  int aiuti = 0, perse = 0, riserve = 0;
  struct Giornata { std::vector<int> luoghi, storie; std::vector<Esito> esiti; int squadra; };
  std::vector<Giornata> storia;
  Bollettino oggi;
  Intralcio intralcio;
  std::array<Tratta, 5> tratte{};
  bool partito = false;                            // il Doc ha cominciato a girare: da qui valgono zaino, base e luoghi visti
  int ricambi = 0, base = 0, turno = -1, spesi = 0;                                                         // spesi: minuti usati nel turno
  std::vector<int> usati, visti;                   // usati: atto * 100 + luogo
  bool elmer = false;                              // salvato il giorno 9
  int taniche = 0;
  std::vector<int> ritiri;                         // i giorni delle taniche
  std::vector<Ronda> ronde;                        // l'ultima è quella di oggi
  int tana = 0, esca = 0;
  std::vector<int> occupati;
  std::array<int, LUOGHI> sicuro{};                // fino a che giorno, escluso
  std::vector<Colonna> colonne;                    // l'ultima è quella di oggi
};
struct Percorso { int diretto, minuti, via; };

// ---- Legami e nastri -----------------------------------------------------------------------------------------------

struct Coppia { int a, b; int intesa = 0, insieme = 0, debitore = -1, parlato = -1; };                      // intesa -2..2; parlato: in quale atto
enum class Patto { persa, coperta, pagata, parlato, cambio, tuo, debito };
struct Nota { int giorno, chi, con; Patto cosa; int luogo; };
struct Eco {                                       // la seconda chiamata nata da un nastro
  int giorno = -1, luogo = 0;
  bool radar = false, pronto = false;
  Esito esito = Esito::attesa;
  enum Uso { niente, prova, galleria, fiducia } uso = niente;
  int guadagno = 0, bocca = -1, speso = -1, recuperato = -1;
};
struct Nastro {
  int tipo, a, b, luogo, vero, scadenza;           // tipo: 0 detonatori, 1 Jackie, 2 pozzo; vero: 0 ha ragione a, 1 b, -1 non si sa ancora
  int prova = 0;                                   // come è stata trovata: CERCA_PROVA, CHIEDI_JACKIE, INDAGINE_LORO, PROVA_NASTRO
  int modo = 0, scelta = 0, giorno = -1, guadagno = 0, intesa = 0;                                          // la decisione; modo 0: ancora aperto
  bool giusta = false;
  Eco eco{};
};

// ---- La gente ------------------------------------------------------------------------------------------------------

struct Profilo { std::array<int, 3> luoghi; int amico, rivale, socievole, audace; };
const Profilo& profilo(int chi);
enum class Intento { lavoro, riposo, riparo, scontro, visita, evita, ronda, radio, bloccato, cerca, nascosto, soccorre };
enum class Cosa { soccorso, fuga, servizio, riposo, lavoro, aiuta, aiutato, evita, scontro, litigio, finito, ascolto, segreto, tradito, pettegolezzo, mano, parola, spedito, lettera,
  patto, rottura, mancato, staffetta, recupero, fuliggine, salvo, perso, domato, pompiere, pensiero, invidia, ripensa, trasmesso, ricambia, fonte, chiarito,
  invito, disdetta, serata, congedo, pagina, fotografia, missiva, ospite, telefonata, conforto, appuntamento, gelo,
  ristampa, copia, intercettata, reperto, verifica, errore, laboratorio, restituito, ricatto,
  accusa, latitante, cancello, carbone, domande, stampa, accordo,
  disperso, ripreso, lutto, rancore, vivo, ricordo, rimorso, promessa, confidenza, rinvio, rinuncia, seduto, avvertito, convegno, taciuto, rivelato, sorpreso };
struct Memoria { int giorno; Cosa cosa; int chi, luogo; };                                                   // chi: -1 nessuno; luogo: 0 in viaggio
struct Trama {                                     // la pista personale: tre giorni per incontrare l'altra persona
  enum Fine { aperta, patto, rottura, mancata };
  int compagno = -1, tema = 0, giorno = 0, inizio = 0, buona = 0, audace = 0, socievole = 0, indizio = 0;    // giorno: può essere anticipato
  Fine esito = aperta;
  bool foto = false;                               // la fotografia vista in casa, o ristampata: vale come l'indizio
};
struct Rogo {                                      // un incendio di quartiere per atto
  enum Fine { acceso, salvo, perso, domato };      // spento dal Doc, bruciato, spento da chi era lì
  int sala = 0, giorno = 0, livello = 0, esito = acceso, chi = -1, chiuso = -1;                              // chiuso: il giorno in cui non si lavora
  bool avvisati = false, isolata = false;
};
struct Sala { int luogo, padrone; };
const std::array<Sala, 3>& sale();
enum class Fama { aiuto, parola, tradimento, biglietto, salvo, perso, domato, soccorso, lite, patto, scomparsa, ritrovato, posta, ricatto, registro, ricordo, confidenza, spia, scandalo };
struct Notizia { int giorno, chi; Fama tipo; int altro, luogo; int verificata = -1, trasmessa = -1; };       // il fatto, uguale per tutti
struct Versione {                                  // quello che una persona ne sa
  enum : int { vera, monca, falsa };
  int notizia = 0, da = -1, giorno = 0, modo = vera;                                                       // da: -1 c'era, -2 l'ha sentito alla radio
  bool certa = false, coperta = false, storta = false;                                                     // coperta: nomi taciuti per amicizia; storta: cambiata apposta
  int chiesta = -1, prima = -1;                    // prima: la versione che raccontava prima di essere corretta
};
struct Casa { int giorno = -1; std::vector<int> viste; bool ospite = false; int visite = 0, ultima = -1; };   // la visita serale: 0 diario, 1 fotografia, 2 lettera
struct Fascicolo {                                 // quello che si porta via da una visita: un oggetto, una foto, una lettera, un alibi
  enum Origine { manca, a_casa, star, testimone };
  bool aperto = false;
  int a = 0, partenza = 0, arrivo = 0;             // dalla foto (il luogo dell'indizio) alla lettera; minuti della sera prima dell'invasione
  int foto = manca, lettera = manca, tentativi = 0;
  bool risolto = false, preso = false;
  int preso_il = -1, chiuso = 0, finito = -1;      // chiuso: A_WELLS, RESTITUISCI o RICATTA
  int meta = 0, aiuto = 0, dopo = 0;               // la ronda avvisata da Wells
};
struct Invito { int chi, luogo; };
struct Visita { int chi, luogo; std::vector<int> viste; bool ospite; bool ancora = false; };                  // ancora: si è rimasti ad ascoltare
struct Vicino { int chi, tipo; };                  // tipo: 0 famiglia, 1 lavoro e amicizie, 2 vecchia fiamma
struct Tragitto { int minuti = 0; std::vector<int> via; };
struct Ombra {                                     // un carico della ronda sparito: chi accusa può proteggere qualcuno
  static constexpr int DOC = 100;
  int giorno = 0, legame = 0, testimone = 0, protetto = 0, accusato = 0, segugio = 0, luogo = 0, merce = 0, targa = 0;
  bool mente = false, tregua = false;
  int domande = 0, rifugio = 0;
  int registro_da = 0, registro_il = -1, copia_da = 0, copia_il = -1;                                       // da: 0 nessuno, DOC, o l'abitante + 1
  int chiusa = 0, chiusa_il = -1, chiusa_da = -1, resa = -1;                                                // chiusa: PUBBLICA o MEDIA; da -1: il Doc
};
struct Lascito {                                   // chi fa il turno di notte in una sala, e chi lo aspetta
  enum Fase { lavora, disperso, salvo, morto };
  enum Come { niente, avviso, fuoco, amico, squadra, doc };
  int erede = 0, rivale = 0, casa = 0;
  Fase stato = lavora;
  Come come = niente;
  int viaggio = -1, termine = -1, saputo = -1, ripreso = -1, rancore = -1, preso = -1, conforto = -1, finito = -1;      // giorni
  int fine = 0, compenso = 0;                      // fine: MANTIENI o STAMPA
};
enum class Cielo { sereno, vento, polvere, temporale };
struct Animo { int tensione = 0, coraggio = 0, cuore = 0; };                                                 // 0..6, 1..6, 1..5
inline constexpr std::array<int, 4> FINESTRE{35, 33, 29, 28};                                                // pensione, Star, pub, KBUG
struct Convegno {                                  // due che si vedono dopo il coprifuoco; minuti dalle 21
  int a = 0, b = 0, tipo = 0, da = 0, verso = 0, parte = 0, arriva = 0, fino = 0;                            // tipo: 0 vecchia fiamma, 1 pista
  bool avvisato = false, seguito = false, ascoltato = false, scoperto = false;
  int scelta = 0;                                  // CUSTODISCI o RIVELA
};
struct Riga { int id, ora, quale; bool formiche = false; };
struct Passo { int id, minuti = 0, quale = -1, benzina = 0; };
struct Notte {
  int giorno = 0, ora = 0, dove = 0, fatica = 0, agguato = 0;
  bool chiamato = false, morso = false, soffiata = false;
  std::vector<Convegno> convegni;
  std::vector<Riga> righe;
  int stanchezza() const;                          // i minuti persi domattina
};
struct Abitante {
  std::map<int, int> legami;                       // verso chi, -3..3: non sempre ricambiati
  std::vector<Memoria> diario;
  int umore = 0, energia = 0, progresso = 0, meta = 0, confidenza = 0;
  Tratta tratta;                                   // per i cinque contatti vale quella della contea
  Intento intento = Intento::lavoro;
  int amico = 0, rivale = 0;                       // chi cerca e chi teme oggi
  int ascoltato = -1, aiutato = -1, scritto = -1, consegnato = -1, confidato = -1, conflitto = -1, mantenuto = -1, finito = -1;   // giorni
  int dono = 0;
  bool tradito = false;
  Trama trama;
  std::vector<Versione> voci;
  int favori = 0;                                  // aiuti da restituire, al massimo due
  bool geloso = false;
  int scosso = -1;                                 // il giorno di uno spavento che pesa ancora
  Casa casa;
  Fascicolo fascicolo;
  Animo animo;
};

struct Nettuno { int via = 0, duello = 0; bool trovata = false; };      // CHIAVE o LIQUIDO; come è finita con Billy Bob; Jackie ha parlato

struct Stato {
  std::uint32_t seme = 0;
  std::array<int, 3> risposte{};
  std::array<Turno, GIORNI> giorni{};
  int giorno = 0, ora = 9;
  Fase fase = Fase::giornata;
  std::vector<int> registro;                       // le scelte fatte, in ordine: da qui si ricostruisce tutto
  std::vector<Evento> eventi;
  int fatto_oggi = 0;                              // maschera delle scelte già usate
  std::array<int, 5> fiducia{};
  std::array<int, 3> distretti{4, 4, 4};
  std::array<std::vector<int>, 3> indizi;
  std::vector<bool> prove;
  int notti_salve = 0, cariche = 2, luogo = 24;
  std::vector<Filo> fili;
  std::vector<Taglio> tagli;
  int via_finale = -1, spedizione = 0, soccorsi = 0;
  int ricovero = -1;                               // RESTA, EVASO o EVASO_KIT; -1 mai ricoverato
  std::vector<Duello> duelli;                      // le sfide con Ice
  int lama = 0;                                    // come è finito il duello con Ice, 0 = mai fatto
  bool ferito = false;                             // accoltellato stamattina: ti svegli al Melville
  int incendio = 0;                                // come è finito l'incendio, 0 = mai scoppiato
  bool intossicato = false;                        // il fumo di stamattina: ti svegli al Melville
  std::vector<Ricognizione> voli;                  // al massimo uno per atto
  std::vector<Battaglia> fronti;                   // i convogli scortati, al massimo uno per atto
  std::vector<Breccia> brecce;                     // le seconde incursioni, al massimo una per atto
  Contea contea;                                   // la valle libera
  std::vector<Coppia> coppie;                      // le dieci coppie fra i cinque contatti
  std::vector<Nota> note;
  int favori = 0;                                  // debiti restituiti
  std::vector<Nastro> nastri;                      // uno per atto
  std::array<bool, 6> gallerie{};                  // le bocche del nido viste dal radar
  std::vector<Abitante> gente;
  std::vector<Rogo> roghi;
  std::vector<Notizia> notizie;
  std::optional<Invito> invito;                    // per stasera alle 21
  std::optional<Visita> visita;                    // in corso
  std::vector<Ombra> ombre;                        // al massimo tre
  std::vector<Lascito> lasciti;                    // uno per sala: Otis, Ruth, Iris
  bool uscita = false;                             // stasera si esce
  std::optional<Notte> notte;                      // in corso
  std::vector<Notte> notti;
  int serbatoio = 8;
  int colonia = 0;                                 // come si è adattata in questo atto: -1 più debole, 1 più forte
  Nettuno nettuno;                                 // Billy Bob e Jackie, dal quinto al settimo giorno
  bool incidente = false;                          // schiantato stamattina: ti svegli al Melville

  const Turno& turno() const { return giorni[static_cast<std::size_t>(giorno)]; }
  int atto() const { return giorno / 5; }
};

// Gli episodi che arricchiscono la campagna. I salvataggi ricordano quali erano attivi: una partita vecchia resta com'era
enum Episodio : unsigned { MELVILLE = 1, ICE = 2, LAMA = 4, FUOCO = 8, VOLO = 16, FRONTE = 32, SOCCORSO = 64, VALLE = 128, RISERVA = 256, MARCIA = 512, LEGAMI = 1024, NASTRI = 2048, SCIA = 4096, PAESE = 8192, PISTE = 16384, ROGHI = 32768, VOCI = 65536, VISITE = 131072, REPERTI = 262144, OMBRE = 524288, EREDITA = 1048576, CLIMA = 2097152, NOTTURNE = 4194304, EQUILIBRIO = 8388608, NETTUNO = 16777216, REFERTO = 33554432, TUTTI = 67108863 };     // ognuno presuppone i precedenti

class Campagna {
 public:
  Campagna(const Orari& orari, std::uint32_t seme, unsigned episodi = TUTTI);
  unsigned episodi() const { return episodi_; }
  const Stato& stato() const { return s_; }
  std::vector<int> scelte() const;
  bool scegli(int id);                             // false, e niente cambia, se la scelta non è possibile
  // nullopt se una scelta del registro non è valida: salvataggio rovinato
  static std::optional<Campagna> riprendi(const Orari& orari, std::uint32_t seme, const std::vector<int>& registro, unsigned episodi = TUTTI);

  const Filo* filo_aperto() const;                 // la chiamata o il ritorno di stamattina
  bool interruzione() const;                       // l'anomalia delle 15
  int bobina() const;                              // quale anomalia
  int danno_previsto() const;
  int finale() const;                              // 0..6
  int nastri() const;
  bool segreto() const;
  int distretto_debole() const;
  bool ricoverato() const;                         // stamattina ti svegli in ospedale
  std::optional<Viaggio> viaggio() const;          // la strada su cui stamattina aspetta Ice
  bool duello() const;                             // Ice ti aspetta al drive-in di Beverly
  bool incendio() const;                           // Biff ti aspetta a casa con il campione
  bool volo() const;                               // il biplano è pronto
  bool convoglio() const;                          // i carri si possono schierare
  int jet() const;                                 // gli aerei del convoglio: due, tre con le foto di questo atto
  const Breccia* incursione() const;               // lo sciame che oggi minaccia un secondo distretto
  bool soccorso() const;                           // chi è rimasto fuori si può ancora raggiungere
  int foto() const;                                // il giorno dell'ultima ricognizione riuscita, -1 se manca
  int diagnosi() const;                            // la variante della scheda *30: perché sei lì
  bool pista_aperta() const;                       // l'indizio di oggi si può cercare a quest'ora

  std::vector<int> mosse_nettuno() const;          // nettuno.cpp: quello che oggi si può fare con Jackie e suo padre
  bool jackie_alla_cava() const;                   // va cercata: il suo rientro è saltato

  // valle.cpp
  std::vector<int> azioni() const;                 // quello che si può fare qui e adesso, fuori dagli appuntamenti
  bool in_valle() const;                           // si può girare: c'è l'episodio e nessuno trattiene il Doc
  int spesi() const;                               // minuti già usati di questo turno, su TEMPO
  int adesso() const { return s_.ora * 60 + spesi(); }
  int tragitto(int da, int a) const { return tempi_[static_cast<std::size_t>(da)][static_cast<std::size_t>(a)]; }      // con gli intralci di oggi
  Percorso percorso(int a) const;                  // dal luogo in cui sei
  int dove(int chi) const;                         // il luogo di un contatto, 0 se è in viaggio
  bool aperto(int luogo, int minuto) const;
  std::array<int, 3> depositi() const;             // i luoghi con scorte doppie in questo atto
  bool elmer_aperto() const;
  bool occupato(int luogo) const;
  const Ronda* ronda() const;                      // quella di oggi
  const Colonna* colonna() const;
  int lavoro(int luogo) const;                     // 0..2 distretto, 3 carica, 4 indizio, 5..9 fiducia di un contatto
  const std::vector<int>& visibili() const { return visibili_; }
  static std::array<int, 2> finestra_taniche(int giorno);                          // ore di consegna, {0, 0} se oggi niente
  static constexpr int TEMPO = 300;

  // legami.cpp
  std::vector<int> gesti() const;                  // legami, nastri e gente: tutto quello che si può fare adesso, oltre alle azioni
  const Coppia& coppia(int a, int b) const;
  int costo_riserva(int chi) const;                // la fiducia che serve, 0 se deve un favore
  std::array<int, 6> bocche() const;               // i sei ingressi del nido
  int bocca_vicina(int luogo) const;               // la prima non ancora vista, -1 se sono tutte coperte

  // paese.cpp
  int dove_abitante(int chi) const;                // 0 se è in viaggio
  const Tratta& tratta(int chi) const { return chi < 5 ? s_.contea.tratte[static_cast<std::size_t>(chi)] : s_.gente[static_cast<std::size_t>(chi)].tratta; }
  int simpatia(int chi, int per) const;
  bool si_ferma(int chi, int minuti) const;        // è qui e resta abbastanza
  bool lettera_per(int da) const;                  // il biglietto di questa persona si può ancora consegnare
  std::uint32_t sorte(int chi, int k) const { return mischia(s_.seme, s_.giorno, chi, k); }

  // voci.cpp
  bool indizio_trovato(int chi) const;             // sei passato dal luogo della sua pista
  const Rogo* rogo() const;                        // l'incendio di oggi, se brucia ancora
  int prontezza(int chi) const;                    // quanto è pronto a buttarsi nell'incendio di oggi se resta lì fino a sera; -1 se non può
  bool inagibile(int luogo) const;                 // oggi si ripulisce dopo un incendio
  int opinione(int chi) const;                     // che cosa pensa del Doc, -3..3, da quello che ha sentito
  bool si_puo_dire(int id) const;

  // inchieste.cpp
  std::vector<Vicino> cerchia(int chi) const;      // parenti, colleghi, vecchie fiamme
  bool invitabile(int chi) const;
  bool alibi_regge(int chi) const;                 // i tempi del fascicolo sono compatibili
  bool accessibile(int luogo) const;               // né occupato, né chiuso, né da ripulire
  Tragitto strada_breve(int da, int a) const;      // la più corta in auto, senza gli intralci di oggi
  std::vector<int> mosse_fascicolo(int chi) const;
  std::vector<int> mosse_ombra(int quale) const;
  int scadenza_ombra(const Ombra& f) const;        // la prima sera in cui chi indaga può chiudere da solo

  // notti.cpp
  std::vector<int> mosse_lascito(int quale) const;
  Cielo cielo(int ora) const;                      // il bollettino di oggi: mattina, pomeriggio, sera
  std::vector<Passo> passi_notturni() const;       // con tempi e benzina
  int strada_notturna(int da, int a) const;        // fra due finestre, in auto

  static std::uint32_t mischia(std::uint32_t seme, int giorno, int chi, int k);
  bool mezzora() const;                            // c'è mezz'ora libera e nessuno al telefono

 private:
  bool da_difendere() const;                       // c'è un raid stasera e nessuno se n'è ancora occupato
  void segna(Fatto f, std::vector<int> dati = {});
  void dilaga(int colpo);
  void avanza();
  void nettuno(int id);
  void referto();
  void adatta_colonia();                           // a inizio atto: i raid contano di più dove la città è forte
  void incontro(int id);
  void taglia(int scelta);
  void giornata_valle();                           // il bollettino, le tratte, la ronda e la colonna di un nuovo giorno
  void prepara_strade();
  void ricalcola();
  void nuova_colonna();
  void nuova_ronda();
  void scorre(int minuto);                         // quello che gli altri fanno fino a quell'ora
  void spendi(int minuti);
  bool agisci(int id);
  Coppia& legame(int a, int b) { return const_cast<Coppia&>(std::as_const(*this).coppia(a, b)); }
  void prepara_legami();
  void annota(int chi, int con, Patto cosa, int luogo, int minuto);
  void bilancio();                                 // com'è andata la seconda chiamata
  std::vector<int> mosse_legami() const;
  std::vector<int> mosse_nastri() const;
  std::vector<int> mosse_scia() const;
  bool agisci_legami(int id);
  void nuovo_nastro();
  void chiudi_nastro(Nastro& f, int modo, int scelta);
  void notte_nastri();
  void spendi_eco(int i, int minuto);
  void ascolta_eco(int minuto);
  void giornata_paese();
  void notte_paese();
  int volontario(int luogo) const;
  bool gesto(int id);
  std::vector<int> mosse_gente(int chi) const;
  void assegna_trame();
  void segui_trame();
  void chiudi_trame(const std::array<int, ABITANTI>& posti);
  void dopo_incendio(bool salvo);
  void prepara_roghi();
  std::vector<int> mosse_rogo() const;
  bool agisci_rogo(int id);
  void chiudi_rogo(Rogo& a, int esito, int chi);
  void notte_rogo();
  void pubblica(int chi, Fama tipo, int altro, int luogo);
  void notte_voci();
  void correggi(int notizia, int chi);
  std::vector<int> mosse_voci() const;
  bool riferisci(int id);
  bool riscuotibile(int chi) const;
  bool riscuoti(int chi);
  std::vector<std::vector<int>> cerchi(int tipo) const;
  void notte_cerchi();
  bool invita(int chi);
  bool apri_visita();
  bool serata(int id);
  void chiudi_giornata();                          // dopo la notte, e dopo la visita se c'è
  void apri_fascicolo(int chi);
  bool indaga(int id);
  void devia(int chi, int a, Intento perche);
  void giornata_ombre();
  void notte_ombre();
  void chiudi_ombra(Ombra& f, int come, int chi);
  bool insegui(int id);
  void giornata_lasciti();
  void notte_lasciti();
  void ricorda_lascito(const Lascito& f, Cosa cosa);
  void salva_lascito(Lascito& f, Lascito::Come come);
  bool onora(int id);
  void giornata_clima();
  void notte_clima();
  std::vector<Convegno> convegni() const;
  void comincia_notte(int ritardo);                // dopo la visita, o subito: chi non esce va a dormire
  void chiudi_convegni(const std::vector<Convegno>& v);
  void risveglio();
  bool esci(int id);
  void ricorda(int chi, Cosa cosa, int altro, int luogo);
  void lega(int chi, int a, int quanto);
  std::array<std::array<int, LUOGHI>, LUOGHI> tempi_{};
  std::vector<int> visibili_;
  const Orari* orari_;
  unsigned episodi_;
  Stato s_;
};

inline constexpr int LUOGO_OSPEDALE = 30, LUOGO_DRIVE_IN = 39;
inline constexpr std::array<int, 6> LUOGO_BOBINA{39, 30, 21, 32, 26, 33};
inline constexpr std::array<int, 5> LUOGO_CONTATTO{28, 21, 32, 24, 26};
inline constexpr std::array<int, 3> LUOGO_DISTRETTO{6, 37, 13};

std::string impronta(const Campagna& c);           // tutto lo stato in una riga, per il confronto con il JavaScript

}  // namespace nucleo
