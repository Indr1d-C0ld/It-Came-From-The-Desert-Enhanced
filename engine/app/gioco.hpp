#pragma once
// Il gioco: riceve tasti e mouse, applica le scelte alla campagna, disegna tutto sulla tela. Non conosce SDL.
#include <algorithm>
#include <functional>
#include <optional>
#include <tuple>
#include <utility>
#include <string>
#include <vector>

#include "app/annali.hpp"
#include "app/arena.hpp"
#include "app/campo.hpp"
#include "app/carta.hpp"
#include "app/comandi.hpp"
#include "app/corsia.hpp"
#include "app/formicaio.hpp"
#include "app/impostazioni.hpp"
#include "app/interno.hpp"
#include "app/medaglie.hpp"
#include "app/mod.hpp"
#include "app/musica.hpp"
#include "app/pista.hpp"
#include "app/scena.hpp"
#include "app/stanza.hpp"
#include "app/strada.hpp"
#include "app/valle.hpp"
#include "app/viale.hpp"

class Gioco {
 public:
  // salvataggio: file della partita, vuoto = mai su disco; casa: la cartella con le mod di chi gioca, vuota = solo quelle comprese
  Gioco(const std::string& dati, const std::string& salvataggio, const std::string& casa = "");
  void nuova(std::uint32_t seme);
  void premi(Tasto k);
  void tieni(Tasto k, bool giu);                                 // frecce tenute premute, per guidare nel formicaio
  void rilascia();                                               // il tasto del mouse si alza
  int giri_motore() const;                                       // la nota del motore in hertz, 0 = silenzio
  const char* ambiente() const;                                  // il rumore di fondo che gira in continuo, o nullptr
  void perdi_fuoco();                                            // la finestra non è più in primo piano
  void muovi(int x, int y);
  void clic(int x, int y);
  void passo() { battuta(); avanza(); }                         // 25 volte al secondo, alla velocità normale
  void battuta();                                                // il tempo di chi gioca: musica, avvisi, annali. Sempre 25 volte al secondo
  void avanza();                                                 // il tempo della storia: 25 volte al secondo per la velocità di gioco
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione = 1);   // frazione: quanto manca al prossimo passo, 0..1
  bool finito() const { return finito_; }
  std::vector<std::string> prendi_suoni() { return std::exchange(suoni_, {}); }
  const nucleo::Campagna& campagna() const { return c_; }
  const nucleo::Discesa* discesa() const { return nido_ ? &*nido_ : nullptr; }
  const nucleo::Fuga* fuga() const { return fuga_ ? &*fuga_ : nullptr; }
  const nucleo::Sfida* sfida() const { return sfida_ ? &*sfida_ : nullptr; }
  const nucleo::Lame* duello() const { return duello_ ? &*duello_ : nullptr; }
  const nucleo::Incendio* incendio() const { return fuoco_ ? &*fuoco_ : nullptr; }
  bool da_bob() const { return duello_ && !libera_ && rivale_ == 2; }                                  // il coltello, ma alla sede di Nettuno
  bool in_nettuno() const { return foglietto_ >= 0; }
  bool in_pausa() const { return pausa_; }
  int pagina_nettuno() const { return seguito_nettuno_ * 10 + c_.stato().giorno * 100 + foglietto_; }
  int capitolo() const { return capitolo_; }
  int sala() const { return sala_; }                             // la stanza del paese che brucia, -1 altrimenti
  const nucleo::Volo* volo() const { return volo_ ? &*volo_ : nullptr; }
  int tappa() const { return tappa_; }
  bool alla_cloche() const { return cloche_; }
  bool a_tempo() const { return a_tempo_; }
  const Valle::Vista& aereo() const { return aereo_; }
  const nucleo::Fronte* fronte() const { return fronte_ ? &*fronte_ : nullptr; }
  int schieramento() const { return schiera_; }
  const nucleo::Soccorso* soccorso() const { return soccorso_ ? &*soccorso_ : nullptr; }
  int rientro() const { return rientro_; }
  std::size_t album() const { return album_.size(); }
  bool in_libera() const { return libera_; }
  void carta_valle() { if (c_.in_valle() && !mira_) apri_valle(); }      // come il pulsante M sopra il pannello
  void apri_abitante(int i) { apri_paese(Scheda::gente, i); }
  bool apri_rogo() { const auto v = c_.gesti(); if (std::find(v.begin(), v.end(), nucleo::ROGO_SPENTO) == v.end()) return false; entra_sala(); return true; }
  bool in_mira() const { return mira_; }
  bool in_visita() const { return c_.stato().visita.has_value(); }
  bool in_notte() const { return c_.stato().notte.has_value(); }
  bool in_paese() const { return vista_ == Vista::paese; }
  int pagina_paese() const { return static_cast<int>(scheda_); }
  bool in_viaggio() const { return !tragitto_.via.empty(); }
  const grafica::Archivio& archivio() const { return a_; }
  // regola.cpp: impostazioni e mod
  void tasto_fisico(const std::string& nome, bool pad, bool giu);                                      // il tasto vero, col nome di SDL
  int opzione(Impostazioni::V v) const;
  void opzione(Impostazioni::V v, int n);
  const Impostazioni& impostazioni() const { return imp_; }
  void quadri(int al_secondo) { quadri_ = al_secondo; }          // per il contatore in un angolo
  bool riprendi_automatico();
  bool in_minigioco() const { return nido_ || fuga_ || sfida_ || duello_ || capitolo_ >= 0 || tappa_ >= 0 || schiera_ >= 0 || rientro_ >= 0; }
  void apri_impostazioni(int pagina = 0);
  void apri_mod();
  void apri_studio(int genere);
  bool sfogliando() const { return foglio_ != Foglio::nessuno; }
  void lasciato_cadere(const std::string& percorso);             // un file trascinato sulla finestra: una mod da installare
  std::string prendi_cartella() { return std::exchange(da_aprire_, {}); }                              // da mostrare nel gestore di file
  // Accendere una mod ricostruisce il gioco: chi ha la finestra ne fa uno nuovo e gli passa l'eredità di questo
  struct Eredita { std::string regole, mod, dopo; Mod::Due avviso; };
  bool rinasce() const { return rinasce_; }
  Eredita lascia();
  void eredita(const Eredita& e);
  Catalogo& catalogo() { return mod_; }
  int mod_scelta() const { return mod_voce_; }
  // pagine.cpp: musica, annali, obiettivi
  enum Volume { generale, musica_v, effetti, motore, ambiente_v, VOLUMI };
  Musica& musica() { return musica_; }
  float guadagno(Volume v) const;                                // 0 muto, 1 come l'originale; la musica si abbassa in pausa
  void segna_tasto(bool mouse) { ++(mouse ? annali_.clic : annali_.tasti); }
  void congeda();                                                // si chiude: gli annali vanno su disco
  const Annali& annali() const { return annali_; }
  const Medaglie& medaglie() const { return medaglie_; }
  void vetrina(bool si) { vetrina_ = si; }                       // per le immagini del README: mostra ottenuto quello che non lo è
  void annuncia(std::size_t i) { annunci_.push_back(i); }
  bool scegli(int id);
  bool apri(int id);                                             // la voce di quella scelta, come se la si cliccasse
  bool salva() { return salva_in(file_); }
  bool carica() { return carica_da(file_); }

 private:
  enum class Vista { scena, mappa, taccuino, aiuto, menu, prove, radio, elmer, registro, paese, notti, musica, annali, medaglie };
  enum class Scheda { gente, legami, nastri, voci, roghi, prove, ombre, giornale, lasciti };         // le pagine del paese
  enum class Pagina { posto, officina, colonia };                // il pannello accanto alla carta
  struct Voce { std::string nome, nota; std::function<void()> fai; grafica::Colore tinta; };
  struct Zona { int x, y, w, h; std::function<void()> fai; int voce; };

  const char* T(const char* it, const char* en) const { return t_.italiano ? it : en; }
  const std::string& x(const std::string& k) const { return t_(k); }
  std::string luogo(int i) const { return x("luogo." + std::to_string(i)); }
  std::string area(int i) const { return x("area." + std::to_string(i)); }
  std::string candidato(int atto, int i) const;
  std::string riga(const nucleo::Evento& e) const;               // un evento raccontato
  std::string richiesta() const;
  int luogo_corrente() const;
  Quadro quadro() const;
  std::vector<Voce> voci();
  Voce voce(int id);
  void spara(int x, int y);
  void bottone(grafica::Tela& t, int x, int y, int w, int h, const Voce& v, int indice, bool numero);
  void barra(grafica::Tela& t);
  void pannello(grafica::Tela& t);
  void striscia_valle(grafica::Tela& t, int y);
  void vista_mappa(grafica::Tela& t);
  void vista_taccuino(grafica::Tela& t);
  void vista_aiuto(grafica::Tela& t);
  void vista_menu(grafica::Tela& t);
  void vista_fine(grafica::Tela& t);
  void titolo(grafica::Tela& t, const std::string& s);
  // sottoterra.cpp
  nucleo::Discesa spedizione() const;
  void scendi();
  void risali();
  void fuoco_nido();
  void usa_nido();
  std::vector<Voce> voci_nido();
  void premi_nido(Tasto k);
  void clic_nido(int x, int y);
  void passo_nido();
  std::string avviso_nido() const;
  void quadro_nido(grafica::Tela& t);
  void carta_nido(grafica::Tela& t);
  void disegna_nido(grafica::Tela& t, grafica::Tavolozza& p, float frazione);

  // reparto.cpp
  static std::uint32_t seme_fuga(const nucleo::Campagna& c);
  void entra_reparto(bool libera);
  void lascia_reparto();
  void muovi_reparto(int j);
  std::vector<Voce> voci_reparto();
  void premi_reparto(Tasto k);
  void clic_reparto(int px, int py);
  std::string avviso_reparto() const;
  void disegna_reparto(grafica::Tela& t, grafica::Tavolozza& p, float frazione);

  // corsa.cpp
  void entra_sfida(bool libera, int giro = 0);
  void lascia_sfida();
  void parti_sfida();
  std::vector<int> passate() const;
  std::string voce_ice() const;
  std::vector<Voce> voci_sfida();
  void premi_sfida(Tasto k);
  void passo_sfida();
  void disegna_sfida(grafica::Tela& t, grafica::Tavolozza& p, float frazione);

  // duello.cpp
  void entra_duello(bool libero, int chi = 3);
  void lascia_duello(bool ritirata);
  void mossa_duello(int m);
  void passo_duello();
  std::string nome_mossa(int m) const;
  std::string voce_rivale() const;
  std::vector<Voce> voci_duello();
  void premi_duello(Tasto k);
  void disegna_duello(grafica::Tela& t, grafica::Tavolozza& p);

  // nettuno.cpp
  enum class Volto_ { jackie, tunica, giacca, sceriffo };        // Billy Bob ha due abiti: quello delle cerimonie e quello di tutti i giorni
  struct Foglietto { Volto_ chi; int dove; bool doc; std::string testo; };
  std::vector<Foglietto> copione() const;
  void entra_nettuno(int seguito = 0);
  void lascia_nettuno();
  void decide_nettuno(int id);
  std::vector<Voce> voci_nettuno();
  void premi_nettuno(Tasto k);
  void disegna_nettuno(grafica::Tela& t);
  std::string riga_nettuno(int id, int nota) const;
  Voce voce_nettuno();
  int posto_nettuno() const;                                     // dove porta oggi, 0 se non c'è niente da fare

  // fuoco.cpp
  void entra_incendio(bool libero, int allarme = 0);
  void accendi(std::uint32_t seme, int focolai, int pianta = 0, bool isolata = false);
  void entra_sala();                                             // un incendio di quartiere, dal centralino
  std::uint32_t seme_sala(const nucleo::Rogo& a) const { return (c_.stato().seme + 37u * static_cast<std::uint32_t>(a.giorno) + static_cast<std::uint32_t>(nucleo::sale()[static_cast<std::size_t>(a.sala)].luogo)) % 1000000u; }
  int fondo_pianta(int pianta) const { return pianta ? a_.luogo(nucleo::sale()[static_cast<std::size_t>(pianta) - 1].luogo).fondo : 28; }
  const char* cosa_brucia(int zona) const;
  void lascia_incendio(int esito);                               // 0: come se niente fosse
  void ordina_fuoco(int tipo, int a = 0, int b = 0);
  void salta_filmato();
  void passo_incendio();
  std::pair<std::string, grafica::Colore> avviso_incendio() const;
  std::vector<Voce> voci_incendio();
  void premi_incendio(Tasto k);
  void clic_incendio(int px, int py);
  void disegna_incendio(grafica::Tela& t, grafica::Tavolozza& p);

  // volo.cpp
  void entra_volo(bool libero);
  void decolla(std::uint32_t seme, int atto);
  void lascia_volo(int esito);                                   // 0: come se niente fosse
  std::vector<std::string> previsioni() const;                   // i prossimi attacchi, dalle foto
  void leggi_album();
  void scrivi_album() const;
  std::string nome_foto(int id) const;
  void fotografa(bool missione);
  int meta_volo() const;
  void comanda_volo(int verso);
  void pilota_automatico(int p);
  void passo_volo();
  std::vector<Voce> voci_volo();
  void premi_volo(Tasto k);
  void clic_volo(int px, int py);
  std::pair<std::string, grafica::Colore> avviso_volo() const;
  void stelle(grafica::Tela& t, int x, int y, int voto) const;
  void mostra_foto(grafica::Tela& t, int x, int y) const;
  void radar(grafica::Tela& t) const;
  void disegna_carta_volo(grafica::Tela& t);
  void disegna_album(grafica::Tela& t);
  void disegna_volo(grafica::Tela& t, grafica::Tavolozza& p, float frazione);

  // convoglio.cpp
  struct Ruolino { int battaglie = 0, uccise = 0, morsi = 0, perduti = 0, intatti = 0; };
  std::string nome_carro(int i, int prima = 0) const;             // prima: 1 per il nome che aveva quando è andato perduto
  nucleo::Fronte battaglia() const;
  void entra_fronte(bool libero);
  void prepara_fronte();
  void schiera(bool a_tempo);
  void lascia_fronte(int esito);                                 // 0: come se niente fosse
  void segna_ruolino();
  void leggi_ruolino();
  void ordina_fronte(int o);
  void passo_fronte();
  std::vector<Voce> voci_fronte();
  void premi_fronte(Tasto k);
  void clic_fronte(int px, int py);
  std::pair<std::string, grafica::Colore> avviso_fronte() const;
  void disegna_ruolino(grafica::Tela& t);
  void disegna_fronte(grafica::Tela& t, grafica::Tavolozza& p);

  // ritorno.cpp
  struct Firma { int uscite = 0, salvi = 0, illesi = 0, record = 0, razzi = 0, ferite = 0; };
  nucleo::Soccorso chiamata() const;
  void entra_ritorno(bool libero);
  void prepara_ritorno();
  void parti_ritorno(bool a_tempo);
  void lascia_ritorno(int esito);                                // 0: come se niente fosse
  void segna_firme();
  void leggi_firme();
  bool ordina_ritorno(int o);
  int verso_ritorno() const;                                     // il passo verso il posto cliccato, -1 se non conviene
  void passo_ritorno();
  std::vector<Voce> voci_ritorno();
  void premi_ritorno(Tasto k);
  void clic_ritorno(int px, int py);
  std::pair<std::string, grafica::Colore> avviso_ritorno() const;
  void disegna_firme(grafica::Tela& t);
  void disegna_ritorno(grafica::Tela& t, grafica::Tavolozza& p, float frazione);

  // giro.cpp: la valle libera
  struct Passaporto { std::array<int, nucleo::LUOGHI> visti{}, lavori{}, storie{}; };                  // per luogo, e per emergenza
  struct Tragitto { std::vector<Carta::Punto> via; int parte = 0, arriva = 0, passo = 0, dura = 0, frase = 0; };
  void leggi_passaporto();
  void scrivi_passaporto() const;
  bool muovi_valle(int id);
  void guarda(int luogo);                                        // apre la carta su quel luogo
  void apri_valle();
  void apri_radio();
  void sposta_meta(Tasto k);
  std::vector<int> interessi() const;
  std::string effetto(int luogo) const;
  Voce voce_valle(int id);
  std::vector<Voce> voci_valle();
  std::vector<Voce> voci_radio();
  std::vector<Voce> voci_elmer();
  void premi_valle(Tasto k);
  void clic_valle(int px, int py);
  void mouse_valle();
  int sotto_il_mouse() const;
  void passo_valle();
  int minuto_mostrato() const;                                   // durante un viaggio l'orologio corre
  int diretti_minuti();
  std::string esito_chiamata(std::size_t i) const;
  std::string dove_si_trova(int chi) const;
  std::string riga_valle(const nucleo::Evento& e) const;
  void bottone_valle(grafica::Tela& t, int px, int py, int w, int h, const Voce& v, int i);
  void linea_del_giorno(grafica::Tela& t, int px, int py, int w);
  void misura_ronda(grafica::Tela& t, int px, int py, int w, const nucleo::Ronda& r);
  void elenco(grafica::Tela& t, const std::vector<Voce>& v);
  void vista_valle(grafica::Tela& t);
  void pannello_luogo(grafica::Tela& t, int cima);
  void pannello_colonia(grafica::Tela& t, int cima);
  void vista_radio(grafica::Tela& t);
  void vista_elmer(grafica::Tela& t);
  void vista_registro(grafica::Tela& t);
  void sfoglia(bool avanti);

  void apri_paese(Scheda s, int chi = -1);
  bool muovi_paese(int id);                                      // legami, nastri e gente: si resta sulla pagina
  std::string gente(int i, int k = -1) const { return x("gente." + std::to_string(i) + (k < 0 ? ".nome" : "." + std::to_string(k))); }
  std::string ricordo(int chi, const nucleo::Memoria& m) const;
  std::string racconta(const nucleo::Nota& q) const;
  std::string riga_paese(const nucleo::Evento& e) const;
  std::string intento(int chi) const;
  std::string stato_riserva(int chi) const;
  std::string legame_nastri(int i) const;                        // come il materiale di un nastro chiarisce il successivo
  std::vector<int> presenti(int luogo) const;
  std::vector<Voce> voci_paese();
  Voce voce_paese(int id);
  void premi_paese(Tasto k);
  void linguette(grafica::Tela& t);
  void vista_paese(grafica::Tela& t, grafica::Tavolozza& p);
  void pagina_gente(grafica::Tela& t);
  void faccia_vita(grafica::Tela& t, int AX, int y, int AW, int fondo);
  // voci.cpp
  struct Ramo { int chi, livello; bool ignota; };
  std::vector<Scheda> schede() const;                            // le pagine che questa partita ha
  std::string diceria(const nucleo::Notizia& f, int modo) const;
  std::string battuta(int chi) const;
  void faccia_pista(grafica::Tela& t, int AX, int y, int AW, int fondo);
  const nucleo::Versione* versione(int chi, int notizia) const;
  std::vector<Ramo> albero(int notizia) const;
  void apri_notizia(int k, int chi = -1);
  void pagina_voci(grafica::Tela& t);
  void passo_anteprima();
  void pagina_roghi(grafica::Tela& t, grafica::Tavolozza& p);
  void pagina_legami(grafica::Tela& t);
  void pagina_nastri(grafica::Tela& t);
  void pagina_giornale(grafica::Tela& t);
  // serate.cpp
  void prepara_casa();
  bool muovi_casa(int id);
  std::vector<Voce> voci_casa();
  void premi_casa(Tasto k);
  void disegna_casa(grafica::Tela& t, grafica::Tavolozza& p);
  std::string documento(int chi, int k) const;                   // 0 il diario, 1 la fotografia, 2 la lettera
  int incorniciato(int chi) const;                               // di chi è il ritratto alla parete
  std::vector<int> archivio_prove() const;                       // chi ha un fascicolo, dal più recente
  Voce voce_carte(int id);
  void voci_carte(std::vector<Voce>& v);
  void pagina_prove(grafica::Tela& t, grafica::Tavolozza& p);
  std::string merce(int k) const;
  void pagina_ombre(grafica::Tela& t);
  void accorda_voci();
  void aiuto_paese(grafica::Tela& t);
  Interno::Tracce tracce(int chi) const;                         // che cosa è cambiato in casa sua
  // notturno.cpp
  Voce voce_lascito(int id);
  void voci_lasciti(std::vector<Voce>& v);
  void pagina_lasciti(grafica::Tela& t, grafica::Tavolozza& p);
  std::string epilogo(int chi) const;
  std::string nome_cielo(nucleo::Cielo k) const;
  void icona_cielo(grafica::Tela& t, int px, int py, nucleo::Cielo k) const;
  std::vector<int> cambi_programma() const;                      // chi oggi parte dopo, o non parte
  void bollettino(grafica::Tela& t);
  Voce voce_tempo();
  std::string ritrovo(int chi) const;
  Voce voce_esci();
  std::string nome_finestra(int k) const;
  std::string confidenza(const nucleo::Convegno& p) const;       // quello che si sente dalla finestra
  std::string riga_notte(const nucleo::Notte& q, const nucleo::Riga& r) const;
  std::vector<nucleo::Passo> ordine_notte() const;
  std::vector<Voce> voci_notte();
  bool muovi_notte(int id);
  void apri_notti();
  void premi_notte(Tasto k);
  void disegna_notte(grafica::Tela& t, grafica::Tavolozza& p);
  std::string mattina_dopo() const;
  void vista_notti(grafica::Tela& t);
  void aiuto_notte(grafica::Tela& t);
  // pagine.cpp
  struct Ascolto { std::array<int, VOLUMI> volumi{8, 8, 8, 8, 8}; int versione = Musica::amiga, modo = 0; bool operator==(const Ascolto&) const = default; };      // modo: 0 sempre, 1 con pause, 2 solo nelle scene chiave
  int brano_adatto(bool& chiave) const;
  void passo_musica();
  void leggi_permanenti(const std::string& guida);
  void scrivi_ascolto() const;
  void scrivi_annali() const;
  Annali::Conto raccolte() const;
  std::optional<std::pair<Annali::Prova, const void*>> prova_in_corso() const;
  void sorveglia();                                              // nota gli esiti dei minigiochi e gli obiettivi raggiunti
  void archivia();
  void apri_pagina(Vista v);
  void regola(int quale, int d);
  std::vector<Voce> voci_musica();
  void premi_musica(Tasto k);
  void vista_musica(grafica::Tela& t);
  void premi_annali(Tasto k);
  void vista_annali(grafica::Tela& t);
  void annali_giorni(grafica::Tela& t);
  void annali_storia(grafica::Tela& t);
  void annali_totali(grafica::Tela& t);
  void annali_giochi(grafica::Tela& t);
  void annali_tempo(grafica::Tela& t);
  bool ottenuto(std::size_t i) const { return vetrina_ || annali_.ottenuti.contains(medaglie_.elenco()[i].id); }
  std::vector<std::size_t> nella_categoria(int c) const;
  void premi_medaglie(Tasto k);
  void vista_medaglie(grafica::Tela& t, grafica::Tavolozza& p);
  void annuncio(grafica::Tela& t, const grafica::Tavolozza& p);
  struct Articolo { int chi; nucleo::Memoria cosa; std::vector<std::uint8_t> foto; };
  void impagina(int giorno);
  int ultimo_numero() const;                                     // il giorno dell'ultimo giornale uscito, -1 se nessuno
  void aiuto_valle(grafica::Tela& t);
  // regola.cpp
  enum class Foglio { nessuno, regole, mod, studio };            // sopra tutto il resto, che intanto sta fermo
  struct Riga_ { enum Che { voce, tasto, pagina, tutto } che; int i; };
  bool salva_in(const std::string& file) const;
  bool carica_da(const std::string& file);
  void salva_da_solo();
  bool a_orologio() const;                                       // si gioca contro il tempo vero
  std::vector<Riga_> linee() const;
  void chiudi_foglio();
  void riporta(int pagina);                                      // com'era all'inizio; -1 tutto
  void cambia_linea(int verso);
  void esegui_linea();
  void ascolta(const std::string& nome, bool pad);
  void premi_foglio(Tasto k);
  void premi_regole(Tasto k);
  void premi_mod(Tasto k);
  void premi_studio(Tasto k);
  void mossa_mod(int quale);                                     // i pulsanti in basso
  void copia_studio();
  void rinasci(Mod::Due avviso, std::string mod);
  int altezza_elenco() const { return 16; }
  std::string mia_mod() const;                                   // dove si copia: quella scelta, se è propria
  void vista_regole(grafica::Tela& t);
  void vista_mod(grafica::Tela& t);
  void vista_studio(grafica::Tela& t, grafica::Tavolozza& p);
  void anteprima_studio(grafica::Tela& t, grafica::Tavolozza& p, const std::string& nome, int x, int y, int w);
  void aggiorna_sigle();

  struct Segno { int luogo; std::string nome; grafica::Colore tinta; std::vector<int> scelte; };
  std::vector<Segno> segni() const;
  int durata_avviso(int passi) const { return passi * std::array{2, 3, 6, 12}[static_cast<std::size_t>(imp_.di(Impostazioni::avvisi) - 1)] / 3; }
  void avvisa(std::string s) { avviso_ = std::move(s); avviso_t_ = durata_avviso(75); }

  Catalogo mod_;                                                 // prima di tutto il resto: gli archivi li dà lui
  std::string base_, file_;                                      // il salvataggio, e quello di queste regole: con orari di una mod si gioca a parte
  grafica::Archivio a_;
  grafica::Testi t_;
  grafica::Carattere piccolo_, medio_, grande_;
  Scena scena_;
  Formicaio formicaio_;
  Corsia corsia_;
  Strada strada_;
  Arena arena_;
  Stanza stanza_;
  Valle valle_;
  Campo campo_;
  Pista pista_;
  Carta mappa_;
  Interno interno_;
  Viale viale_;
  Musica musica_;
  Medaglie medaglie_;
  Annali annali_;
  Ascolto ascolto_;
  int disco_ = -1;                                               // il brano messo dal giradischi, -1 sceglie la scena
  int voluto_ = -2, voluto_t_ = 0, silenzio_ = 0;
  Vista da_pagina_ = Vista::menu;
  int linguetta_ = 0, scorri_ = 0, secondi_t_ = 0, categoria_ = 0, medaglia_ = 0;
  bool vetrina_ = false;
  std::vector<std::size_t> annunci_;
  int annuncio_t_ = 0, controllo_t_ = 0;
  std::string controllato_;
  const void* provato_gioco_ = nullptr;                          // il minigioco di cui si è già scritto l'esito
  std::vector<Annali::Giornata> giornate_;
  std::uint32_t giornate_di_ = 0; std::size_t giornate_n_ = ~std::size_t{0};
  nucleo::Campagna c_;
  std::optional<nucleo::Discesa> nido_;                          // la spedizione in corso
  std::optional<nucleo::Fuga> fuga_;                             // la fuga dall'ospedale in corso
  std::optional<nucleo::Sfida> sfida_;                           // la corsa contro Ice
  int foglietto_ = -1, seguito_nettuno_ = 0;                     // la pagina aperta di Neptune, e la decisione di cui racconta il seguito
  std::optional<nucleo::Lame> duello_;                           // il duello al coltello
  std::optional<Azione> azione_;                                 // lo scambio che si sta vedendo
  std::optional<nucleo::Scambio> ultimo_;
  int rivale_ = 3, ritmo_ = -1, resta_ = 0, fine_ = 0;           // ritmo: -1 da scegliere, 0 a turni, 1 a tempo, 2 a occhio
  std::optional<nucleo::Incendio> fuoco_;                        // l'incendio in casa
  int capitolo_ = -1;                                            // -1 niente, 0 Biff con la pietra, 1 il filmato, 2 si combatte
  int film_q_ = 0, film_t_ = 0, allarme_ = 0, burst_ = 0, scosse_viste_ = 0;   // burst: passi che mancano alla fine del turno
  int sala_ = -1;                                                // quale stanza del paese, -1 se è casa del Doc o la serie libera
  bool quaderno_ = false, tempo_reale_ = false, mira_libera_ = false, iniziato_ = false;
  int gx_ = 160, gy_ = 180, gvx_ = 0, gvy_ = 0, mira_x_ = 0, mira_y_ = 0;      // la mano, in pixel originali, e l'ultimo posto del mouse
  std::optional<nucleo::Volo> volo_;                             // la ricognizione, o il volo libero
  int tappa_ = -1;                                               // -1 niente, 0 Louie, 1 in volo, 2 si atterra, 3 il rapporto
  Valle::Vista aereo_, aereo_prima_;                             // adesso e un passo fa: in mezzo si interpola
  bool cloche_ = false, segue_ = false, rotta_ = false, album_aperto_ = false;       // segue: il mouse tenuto guida l'aereo
  int quota_ = 1, ora_volo_ = 1, vento_ = 0, coda_ = -1, tempo_volo_ = 0;            // coda: il prossimo settore, chiesto prima di arrivare
  float velocita_ = 5;
  std::vector<grafica::Colore> polaroid_;                        // l'ultima fotografia
  int foto_id_ = -1, polaroid_voto_ = 0, voto_foto_ = 0, foto_t_ = 999, attesa_foto_ = -1;
  std::map<int, int> album_;                                     // luogo -> voto migliore; resta fra una partita e l'altra
  std::optional<nucleo::Fronte> fronte_;                         // la difesa del convoglio
  int schiera_ = -1;                                             // -1 niente, 0 prima di partire, 1 si combatte, 2 passa il convoglio, 3 il rapporto
  bool a_tempo_ = false, dal_cielo_ = false, guida_fronte_ = false;
  int fila_ = 1, mancano_ = 0, suggerito_ = -1, provato_ = -1, al_meglio_ = 3;       // provato: l'ordine sotto il mouse
  std::array<int, 5> scelte_fronte_{};                           // convoglio libero: zona, jet, tempesta, ora, pellicola
  std::array<Ruolino, 9> ruolino_{};                             // tre carri per zona; resta fra una partita e l'altra
  std::optional<nucleo::Soccorso> soccorso_;                     // il contatto da riportare a casa
  int rientro_ = -1;                                             // -1 niente, 0 prima di partire, 1 si corre, 2 il furgone riparte, 3 il rapporto
  bool guida_ritorno_ = false;
  std::vector<int> via_;                                         // la via consigliata, dal prossimo passo
  std::optional<nucleo::Posto> meta_ritorno_;                    // il posto cliccato
  int tenuto_t_ = 0;                                             // da quanto è premuta una freccia, a passi
  int tempo_libero_ = 0;                                         // passi mostrati, per le figure che si muovono da sole
  int detto_t_ = 0;                                              // quanto resta la battuta di chi si è appena raggiunto
  std::array<int, 6> scelte_ritorno_{};                          // soccorso libero: zona, contatto, formiche, ora, tempesta, pellicola
  std::array<Firma, 5> firme_{};                                 // una per contatto; resta fra una partita e l'altra
  std::vector<int> serie_;                                       // esiti della serie libera
  int conto_ = -1, colpo_ = 0, sterzo_ = 0;                      // -1 prima di accettare, poi il conto alla partenza; tocco breve; mouse tenuto
  bool freno_ = false;
  bool libera_ = false;                                          // minigioco libero, fuori dalla campagna
  int libere_ = 0;
  std::vector<int> tenuti_;                                      // direzioni premute, l'ultima comanda
  Passaporto passaporto_;                                        // resta fra una partita e l'altra
  Tragitto tragitto_;                                            // il viaggio che si sta vedendo
  int meta_ = 24;                                                // il luogo scelto sulla carta
  Pagina pagina_ = Pagina::posto;
  bool messaggio_ = false;                                       // sotto la carta: com'è andata, o la nota della voce
  std::string cartellino_;
  std::vector<std::size_t> pagine_{0};                           // il diario: da quale riga comincia ogni pagina già sfogliata
  std::size_t seguito_ = 0;                                      // e da dove riprende la prossima, 0 se è l'ultima
  int pagina_aiuto_ = 0;                                         // 0 le regole, 1 la valle, 2 il paese, 3 la notte
  int minuti_guida_ = 0;
  std::size_t minuti_fino_ = 0;
  std::uint32_t minuti_seme_ = ~0u;
  Vista vista_ = Vista::scena, da_radio_ = Vista::scena, da_registro_ = Vista::scena, da_paese_ = Vista::scena, da_notti_ = Vista::scena;
  Scheda scheda_ = Scheda::gente;
  int mostrato_ = -1;                                            // in visita: che cosa si sta leggendo, -1 il saluto, 5 le chiacchiere
  int fascicolo_ = 0, ombra_ = 0, lascito_ = 0;                                // chi si studia, e quale inchiesta
  int sviluppata_ = -1, stampa_ombra_ = -1;                      // le fotografie già pronte
  std::uint32_t sviluppata_seme_ = 0, stampa_seme_ = 0;
  std::vector<std::uint8_t> pellicola_;
  std::array<std::vector<std::uint8_t>, 2> facce_;
  int notizia_ = 0, dicitore_ = 0;                               // il fatto scelto, e chi lo racconta
  bool pista_sua_ = false;                                           // la seconda faccia della scheda
  std::optional<nucleo::Incendio> anteprima_;                    // la stanza in fiamme dietro il centralino
  int persona_ = 0, nastro_ = 0, numero_ = 0, stampato_ = -1, battito_ = 0;            // chi si guarda, quale nastro, quale giornale
  std::uint32_t stampato_seme_ = 0;
  std::vector<Articolo> articoli_;
  std::vector<Zona> zone_;
  int zone_di_ = 0;                                              // la schermata che le ha disegnate: in un'altra non rispondono
  bool zone_in_pausa_ = false;                                   // idem per la finestra della pausa, che sta sopra la stessa schermata
  int schermata() const;
  std::vector<std::string> suoni_;
  std::string avviso_;
  int avviso_t_ = 0, scelta_ = 0, mx_ = 480, my_ = 270, colpi_ = 0, segnato_ = 0;
  std::size_t visti_ = 0;                                        // eventi già raccontati prima dell'ultima scelta
  bool mira_ = false, nascosto_ = false, finito_ = false, pausa_ = false, carta_ = false;
  int passi_meta_ = 0;
  Impostazioni imp_;
  Foglio foglio_ = Foglio::nessuno;
  int regola_pagina_ = 0, regola_voce_ = 0, regola_colonna_ = 0, mod_voce_ = 0, genere_ = 0, pezzo_ = 0, quadri_ = 0;
  bool ascolta_ = false, dentro_ = false, sicuro_ = false, copiato_ = false, guida_mod_ = false, col_pad_ = false, lenta_ = false, rinasce_ = false;       // dentro: si scelgono i pezzi, non il genere
  Mod::Due notizia_mod_;
  std::string mod_dopo_, da_aprire_, mia_;
  std::array<std::vector<std::string>, Catalogo::GENERI> pezzi_;
  std::array<std::array<std::string, 2>, Catalogo::GENERI + 1> guide_;
  std::optional<std::pair<int, std::size_t>> salvato_;           // giorno e mosse dell'ultima volta che ci si è pensato
  std::optional<std::tuple<bool, bool, Comandi>> sigle_di_;
};
