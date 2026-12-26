// Il gioco senza finestra.
//   foto FILE.bmp SEME TASTI [PASSI]   preme i tasti e fotografa. 1-9 scelte, m mappa, j taccuino, h pannello, l lingua, e Esc, a aiuto, s spara,
//                                      g pista, u usa, r segnale, f getto, p pausa; N scende nel nido, V fa giocare il pilota per 25 passi, W anche con i soccorsi;
//                                      O va al risveglio in ospedale, Z una mossa della via sicura (col kit), X lascia finire il passo; ^ _ < > frecce, ! Invio;
//                                      B va alla prima mattina con Ice e si ferma alla presentazione, D guida bene per 25 passi, S guida male;
//                                      K va al duello con Ice e si ferma alla presentazione, C risponde bene e guarda lo scambio, G resta in guardia;
//                                      Q va da Biff e si ferma alla scelta, A fa la mossa del pompiere prudente
//                                      Y va da Louie e si ferma alla scelta, T vola un settore sulla rotta migliore, I 25 passi alla cloche
//                                      @x,y; un clic
//                                      t va al prossimo giorno di Neptune e lo apre (#410; la chiave, #411; il campione)
//                                      E va al convoglio e si ferma alla scelta, F dà l'ordine migliore e aspetta che la polvere si posi
//                                      R va al soccorso e si ferma alla scelta, U fa un passo sulla via consigliata
//                                      b va al prossimo incendio di quartiere, q ci va anche di persona (poi #1100; per entrare)
//                                      v va alla prossima visita, V in una casa già vista, w a un fascicolo completo, o alla prossima inchiesta, d alle sue due carte, x una mossa sola,
//                                      n alla prossima uscita, z a un segreto appena ascoltato, y a chi non dà notizie, i a un lutto col ricordo in mano
//                                      k radio, c colonia, %n; la pagina dell'abitante n, M un turno d'attesa, #id; una mossa della valle col suo numero
//                                      & obiettivi, = annali, + musica, $ mostra ottenuti tutti gli obiettivi, (n; annuncia l'obiettivo n
//                                      ? impostazioni, | mod (SEGNALE_CASA=cartella: con quelle che ci stanno dentro)
//   foto --opzioni                     prova impostazioni, tasti, velocità e salvataggio automatico
//   foto --mod                         prova le mod: comprese, proprie, rovinate, pacchi, il passaggio da un gioco all'altro
//   foto --pagine                      prova musica, annali e obiettivi
//   foto --musica CARTELLA [SECONDI]   scrive in WAV tutti i brani, nelle due versioni
//   foto --icone FILE.bmp PAGINA       tutte le icone degli obiettivi, duecento per pagina
//   foto --prova QUANTE                gioca partite intere passando da tasti e clic, con ogni schermata disegnata e i testi controllati
#include <unistd.h>

#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <stdexcept>

#include "app/gioco.hpp"
#include "app/ingresso.hpp"
#include "nucleo/pacco.hpp"

using namespace grafica;

static void scrivi(const char* file, const Tela& t, const Tavolozza& p) {
  std::ofstream f(file, std::ios::binary);
  constexpr std::uint32_t DA = 54 + 1024, N = LARGO * ALTO;
  std::array<std::uint8_t, 54> h{'B', 'M'};
  const auto metti = [&](std::size_t o, std::uint32_t v) { for (std::size_t i = 0; i < 4; ++i) h[o + i] = static_cast<std::uint8_t>(v >> (8 * i)); };
  metti(2, DA + N); metti(10, DA); metti(14, 40); metti(18, LARGO); metti(22, ALTO); h[26] = 1; h[28] = 8; metti(34, N); metti(46, 256);
  f.write(reinterpret_cast<const char*>(h.data()), 54);
  for (const auto c : p) { const char q[4]{static_cast<char>(c), static_cast<char>(c >> 8), static_cast<char>(c >> 16), 0}; f.write(q, 4); }
  for (int y = ALTO - 1; y >= 0; --y) f.write(reinterpret_cast<const char*>(t.riga(y)), LARGO);
  if (!f) throw std::runtime_error(std::string("non riesco a scrivere ") + file);
}

// Le coordinate in un vettore: fra graffe si calcolano da sinistra a destra con ogni compilatore, e il pilota fa le stesse partite anche su Windows
using Mirino = std::array<int, 2>;
static void clic(Gioco& g, const Mirino& p) { g.clic(p[0], p[1]); }
static void muovi(Gioco& g, const Mirino& p) { g.muovi(p[0], p[1]); }
static void preme(Gioco& g, char k) {
  if (k >= '1' && k <= '9') g.premi(static_cast<Tasto>(static_cast<int>(Tasto::n1) + k - '1'));
  else if (k == 'm') g.premi(Tasto::mappa);
  else if (k == 'j') g.premi(Tasto::taccuino);
  else if (k == 'h') g.premi(Tasto::pannello);
  else if (k == 'l') g.premi(Tasto::lingua);
  else if (k == 'e') g.premi(Tasto::esc);
  else if (k == 'a') g.premi(Tasto::aiuto);
  else if (k == 's') g.premi(Tasto::spazio);
  else if (k == 'g') g.premi(Tasto::guida);
  else if (k == 'u') g.premi(Tasto::usa);
  else if (k == 'r') g.premi(Tasto::segnale);
  else if (k == 'f') g.premi(Tasto::getto);
  else if (k == 'p') g.premi(Tasto::pausa);
  else if (k == 'k') g.premi(Tasto::radio);
  else if (k == 'c') g.premi(Tasto::colonia);
  else if (k == '&') g.premi(Tasto::obiettivi);
  else if (k == '=') g.premi(Tasto::annali);
  else if (k == '+') g.premi(Tasto::musica);
  else if (k == '^') g.premi(Tasto::su);
  else if (k == '_') g.premi(Tasto::giu);
  else if (k == '<') g.premi(Tasto::sinistra);
  else if (k == '>') g.premi(Tasto::destra);
  else if (k == '!') g.premi(Tasto::invio);
  else if (k == '?') g.premi(Tasto::impostazioni);
  else if (k == '|') g.premi(Tasto::mod);
}

// Una mossa da persona socievole e curiosa: ascolta, si fa invitare, segue i fascicoli e le inchieste. Il caso decide solo gli spareggi
template <class D> static int serale(const nucleo::Campagna& c, D dado) {
  using namespace nucleo;
  const auto& s = c.stato();
  const auto o = c.scelte(), v = c.azioni(), q = c.gesti();
  const auto c_e = [](const std::vector<int>& w, int id) { return std::find(w.begin(), w.end(), id) != w.end(); };
  const auto uno = [&](auto si) { std::vector<int> w; std::copy_if(q.begin(), q.end(), std::back_inserter(w), si); return w.empty() ? -1 : w[dado(w.size())]; };
  const auto primo = [&](auto si) { for (std::size_t k = 0; k < s.gente.size(); ++k) if (si(s.gente[k])) return static_cast<int>(k); return -1; };
  if (s.notte) {                                     // di notte: prima quello che riguarda qualcuno, poi le finestre accese, e a letto quando si fa tardi
    const auto p = c.passi_notturni();
    std::vector<int> w;
    for (const auto& a : p) if (a.quale >= 0 || (a.id == CENTRALINO && dado(2))) w.push_back(a.id);
    if (!w.empty()) return w[dado(w.size())];
    if (s.notte->ora > 120 || dado(12) == 0) return RIENTRA;
    for (const auto& a : p) if (a.id != RIENTRA) w.push_back(a.id);
    return w.empty() ? int{RIENTRA} : w[dado(w.size())];
  }
  if (s.visita) {
    auto w = q;
    std::erase_if(w, [&](int i) { return i == ESCI && s.uscita; });
    return !w.empty() && dado(8) ? w[dado(w.size())] : int{SALUTA};
  }
  if (c_e(q, ESCI) && !s.uscita && dado(12) == 0) return ESCI;
  if (c.filo_aperto() && !c.ricoverato()) return RIAGGANCIA;
  if (c.interruzione() && !c.ricoverato()) return SPEGNI;
  if (const int k = uno([](int i) { return i >= INVITA && i < INVITA + ABITANTI; }); k >= 0) return k;
  if (const int k = uno([](int i) { return i >= FASCICOLO && i != LASCITO + MANDA_SQUADRA && i != LASCITO + 10 + MANDA_SQUADRA; }); k >= 0) return k;
  if (const int k = uno([](int i) { return i >= ASCOLTA && i < ROGO_SPENTO; }); k >= 0 && dado(3)) return k;
  if (!v.empty() && dado(9)) {
    const auto f = std::find_if(s.ombre.begin(), s.ombre.end(), [](const Ombra& w) { return !w.chiusa; });
    const int j = primo([](const Abitante& r) { return r.fascicolo.aperto && !r.fascicolo.chiuso; });
    int meta = 0;
    if (f != s.ombre.end() && dado(2)) meta = !f->registro_da ? f->luogo : !f->copia_da ? 33 : dado(2) ? 33 : c.dove_abitante(f->accusato);
    else if (const auto l = std::find_if(s.lasciti.begin(), s.lasciti.end(), [](const Lascito& w) { return w.stato != Lascito::lavora && !w.fine; }); l != s.lasciti.end() && dado(3)) meta = l->stato == Lascito::disperso ? (dado(3) ? l->casa : 0) : l->preso < 0 ? l->casa : l->conforto < 0 || dado(2) ? c.dove_abitante(l->erede) : 33;
    else if (j >= 0 && dado(5)) {
      const Abitante& r = s.gente[static_cast<std::size_t>(j)];
      meta = !r.fascicolo.foto || !r.fascicolo.lettera ? 33 : !r.fascicolo.preso ? r.trama.indizio : std::array{26, c.dove_abitante(j), c.dove_abitante(r.trama.compagno)}[dado(3)];
    } else {
      const int k = primo([](const Abitante& r) { return r.confidenza > 0 && r.casa.visite < 2 && !r.tradito; });
      meta = c.dove_abitante(k < 0 || s.invito ? static_cast<int>(dado(ABITANTI)) : k);
    }
    if (meta && meta != s.luogo && c_e(v, VAI + meta)) return VAI + meta;
    if (c_e(v, ASPETTA_POCO) && dado(2)) return ASPETTA_POCO;
  }
  return c_e(o, ASPETTA) ? int{ASPETTA} : o.empty() ? -1 : o[dado(o.size())];
}

// Gioca la discesa passando solo dai tasti. soccorsi: prende anche le due deviazioni
static void pilota(Gioco& g, bool soccorsi) {
  const auto* d = g.discesa();
  if (!d || d->stato().esito) return;
  if (d->stato().avviso == nucleo::Avviso::allarme && !d->stato().attesa) preme(g, 's');
  if (soccorsi && d->segnale_attivo() && !d->stato().devia) preme(g, 'r');
  if (d->vicino()) preme(g, 'u');
  else if (d->stato().pista.empty()) preme(g, 'g');
}

// Una mossa sulla via che non si fa vedere, sempre passando dai tasti
static void evade(Gioco& g, bool kit) {
  const auto* f = g.fuga();
  if (!f || f->stato().esito) return;
  auto v = f->via(kit);
  if (v.empty()) v = f->via(false);
  const int d = v.empty() ? 0 : v.front() - f->stato().pos;
  preme(g, d == -3 ? '^' : d == 3 ? '_' : d == -1 ? '<' : d == 1 ? '>' : 's');
}

// Un passo di guida, coi tasti tenuti premuti: punta a una posizione e controsterza
static void guida(Gioco& g, double mira) {
  const auto* s = g.sfida();
  if (!s) return;
  const double e = mira - s->stato().x - 2 * s->stato().spinta;
  g.tieni(Tasto::destra, e > 0); g.tieni(Tasto::sinistra, e < 0);
  g.passo();
}

// Uno scambio per intero, coi tasti: la risposta giusta, o nessuna
static void scambio(Gioco& g, bool bene) {
  const auto* l = g.duello();
  if (!l || l->stato().esito) return;
  const int m = bene ? l->consiglio() : nucleo::SCHIVA_DX;
  if (bene || l->intento() != nucleo::AFFONDO) preme(g, m == nucleo::SCHIVA_DX ? '1' : m == nucleo::PARA ? '2' : m == nucleo::AFFONDO ? '3' : '4');
  else preme(g, '2');
  for (int k = 0; k < Arena::DURATA; ++k) g.passo();
}

// Una mossa contro il fuoco, coi tasti: quella prudente, o il primo focolaio che capita
static void pompiere(Gioco& g, bool bene) {
  const auto* q = g.incendio();
  if (!q || q->stato().esito) return;
  const nucleo::Ordine o = q->consiglio();
  if (!bene) preme(g, static_cast<char>('1' + q->stato().tempo / 6 % 8));
  else switch (o.tipo) {
    case nucleo::Ordine::zona: preme(g, static_cast<char>('1' + o.a)); break;
    case nucleo::Ordine::attrezzo: preme(g, 'f'); g.passo(); return;      // il passo serve se un turno è ancora aperto
    case nucleo::Ordine::stacca: preme(g, 'u'); break;
    case nucleo::Ordine::ventola: preme(g, 'g'); break;
    default: preme(g, 's');
  }
  if (!bene) preme(g, 's');
  for (int k = 0; k < nucleo::Incendio::TURNO; ++k) g.passo();
}

// Un settore sulla rotta migliore, coi tasti
static void settore(Gioco& g) {
  const auto* v = g.volo();
  if (!v || v->stato().esito || g.tappa() != 1) return;
  const int k = v->consiglio(v->meta());
  if (k >= 0) preme(g, "^>_<"[k]);
  for (int i = 0; i < 40; ++i) g.passo();
}

// Un passo alla cloche, coi tasti tenuti: la prua verso il centro del prossimo settore, gas al minimo
static void barra(Gioco& g) {
  const auto* v = g.volo();
  if (!v || v->stato().esito || g.tappa() != 1) return;
  int k = v->consiglio(v->meta());
  for (int i = 0; k >= 0 && !v->posso(k) && i < 4; ++i) if (v->posso(i)) k = i;      // non basta più il carburante: si va dove si può, fino a restare a secco
  const int p = k < 0 ? v->stato().posto : nucleo::Volo::vicino(v->stato().posto, k);
  const float e = std::remainder(std::atan2(Valle::centro_x(p) - g.aereo().x, g.aereo().y - Valle::centro_y(p)) - g.aereo().rotta, 6.2831853f);
  g.tieni(Tasto::giu, true); g.tieni(Tasto::destra, e > .08f); g.tieni(Tasto::sinistra, e < -.08f);
  g.passo();
}

// Un ordine ai carri, coi tasti: il migliore, il primo possibile, o il peggiore
static void sergente(Gioco& g, int modo) {
  const auto* f = g.fronte();
  if (!f || f->stato().esito || g.schieramento() != 1) return;
  int o = modo == 0 ? f->consiglio() : -1;
  for (int k = 0; k < 6; ++k) if (f->posso(k) && (o < 0 || (modo == 2 && f->stato().linee[static_cast<std::size_t>(k % 3)][0] > f->stato().linee[static_cast<std::size_t>(o % 3)][0]))) o = k;
  if (o >= 0) preme(g, static_cast<char>('1' + o));
}

// Un passo verso casa, coi tasti: 0 sulla via consigliata, 1 a testa bassa, 2 fermo ad aspettare. In tempo reale la freccia si tiene premuta
static void rientro(Gioco& g, int modo) {
  const auto* q = g.soccorso();
  if (!q || q->stato().esito || g.rientro() != 1) return;
  const auto& s = q->stato();
  const nucleo::Posto a = s.insieme ? s.base : s.amico;
  const auto v = modo ? std::vector<int>{} : q->piano();
  const int o = !v.empty() ? v.front() : modo == 2 ? 5 : a.x != s.doc.x ? (a.x > s.doc.x ? 1 : 3) : a.y > s.doc.y ? 2 : 0;
  if (o == 4) { preme(g, 's'); return; }
  if (o == 5 && !g.a_tempo()) { preme(g, 'u'); return; }
  if (!g.a_tempo()) { preme(g, "^>_<"[o]); return; }
  const Tasto k = std::array{Tasto::su, Tasto::destra, Tasto::giu, Tasto::sinistra}[static_cast<std::size_t>(o % 4)];
  const int t = s.turno;
  if (o < 4) g.tieni(k, true);
  for (int i = 0; i < 30 && g.rientro() == 1 && q->stato().turno == t; ++i) g.passo();
  g.tieni(k, false);
}

// Musica, annali e obiettivi per conto loro
static int pagine() {
  const auto male = [](const std::string& s) { std::fprintf(stderr, "pagine: %s\n", s.c_str()); return 1; };
  const std::string dati = SEGNALE_DATI;
  const Archivio a(dati + "/estratti/risorse.bin");
  const Medaglie m(dati + "/obiettivi.tsv", a);
  // icone tutte diverse, nomi unici, testi che si possono scrivere e che stanno nel riquadro
  const Carattere piccolo(dati + "/caratteri/t14.psf"), medio(dati + "/caratteri/t16.psf"), grande(dati + "/caratteri/t24.psf");
  std::set<Medaglie::Icona> icone;
  std::array<std::set<std::string>, 2> nomi;
  for (std::size_t i = 0; i < m.elenco().size(); ++i) {
    const auto& o = m.elenco()[i];
    if (!icone.insert(m.icona(i)).second) return male("icona ripetuta: " + o.id);
    std::set<std::uint8_t> tinte(m.icona(i).begin(), m.icona(i).end());
    if (tinte.size() < 14) return male("icona troppo povera: " + o.id);
    for (std::size_t l = 0; l < 2; ++l) {
      if (!nomi[l].insert(o.nome[l]).second) return male("nome ripetuto: " + o.nome[l]);
      for (const char32_t u : utf8(o.nome[l] + o.che_cosa[l])) if (!piccolo.ha(u) || !medio.ha(u) || !grande.ha(u)) return male("lettera che manca in " + o.id);
      if (medio.misura(o.nome[l]) > 272 || grande.righe(o.nome[l], 280).size() > 2 || medio.righe(o.che_cosa[l], 272).size() > 4) return male("testo troppo lungo: " + o.nome[l]);
    }
  }
  // i conti: una pellicola lasciata, ripresa e finita conta come una sola; il file si rilegge uguale; le giornate tornano con lo stato
  std::uint32_t x = 5;
  const auto dado = [&](std::size_t k) { x = x * 1664525u + 1013904223u; return static_cast<std::size_t>(x >> 16) % k; };
  std::set<std::string> viste;
  for (std::uint32_t seme = 0; seme < 40; ++seme) {
    nucleo::Campagna c(a.orari(), seme * 977);
    Annali tutto, mezzo;
    const std::size_t taglio = 20 + dado(150);
    for (int k = 0; k < 6000 && c.stato().fase != nucleo::Fase::conclusa; ++k) {
      const int id = dado(3) ? serale(c, dado) : c.scelte().empty() ? serale(c, dado) : c.scelte()[dado(c.scelte().size())];
      if (id < 0 || !c.scegli(id)) return male("mossa rifiutata");
      if (c.stato().registro.size() == taglio) mezzo.archivia(c, 10, "a");
    }
    if (c.stato().fase != nucleo::Fase::conclusa) return male("la pellicola non finisce");
    const auto prima = mezzo.totali(c, {});
    if (!mezzo.archivia(c, 20, "b") || mezzo.archivia(c, 20, "b") || !tutto.archivia(c, 30, "b")) return male("archivio");
    const int attesi = c.stato().registro.size() > taglio ? 30 : 20;                                    // le pellicole corte finiscono prima del taglio
    if (mezzo.storia.size() != 1 || mezzo.storia[0].secondi != attesi) return male("la metà conta due volte: " + std::to_string(mezzo.storia.size()) + " pellicole, " + std::to_string(mezzo.storia[0].secondi) + " s, taglio " + std::to_string(taglio) + " su " + std::to_string(c.stato().registro.size()));
    auto t1 = mezzo.totali(c, {}), t2 = tutto.totali(c, {}), t0 = prima;
    for (auto* t : {&t0, &t1, &t2}) { t->erase("finali"); std::erase_if(*t, [](const auto& q) { return !q.second; }); }
    if (t1 != t2 || t0 != t2) return male("totali diversi dopo una ripresa, pellicola " + std::to_string(seme * 977));
    for (const auto& [k, v] : t2) { if (!Annali::nota(k)) return male("misura senza nome: " + k); viste.insert(k); }
    const auto g = Annali::giornate(a.orari(), c);
    int scelte = 0;
    for (const auto& q : g) scelte += q.scelte;
    if (g.empty() || scelte != static_cast<int>(c.stato().registro.size()) || g.back().distretti != c.stato().distretti) return male("giornate");
    for (int k = 0; k < 30; ++k) tutto.segna({static_cast<int>(dado(8)), static_cast<int>(dado(3)), static_cast<int>(dado(101)), dado(2) == 0});
    tutto.ottenuti["prova.1"] = "2026-12-26"; tutto.tempo[3] = 999;
    Annali r;
    const std::string testo = tutto.scrivi();
    if (!r.leggi_testo(testo) || r.scrivi() != testo || r.leggi_testo(testo.substr(0, testo.size() / 2)) || r.scrivi() != testo) return male("il file degli annali non si rilegge");
  }
  // le mosse che a caso capitano di rado: cercate apposta, devono muovere le loro misure
  {
    std::set<std::string> rare;
    for (std::uint32_t seme = 0; seme < 60 && rare.size() < 4; ++seme) {
      nucleo::Campagna c(a.orari(), seme * 977 + 5);
      for (int k = 0; k < 6000 && c.stato().fase != nucleo::Fase::conclusa; ++k) {
        auto v = c.scelte();
        for (const auto& w : {c.azioni(), c.gesti()}) v.insert(v.end(), w.begin(), w.end());
        const auto r = std::find_if(v.begin(), v.end(), [](int id) { return id == nucleo::SALVA_ELMER || (id >= nucleo::TANICA && id < nucleo::GENERATORE + 3) || (id >= nucleo::TRADISCI && id < nucleo::TRADISCI + nucleo::ABITANTI) || (id >= nucleo::FASCICOLO && id < nucleo::INCHIESTA && (id - nucleo::FASCICOLO) % 10 == nucleo::RICATTA); });
        const auto& w = c.stato().contea;                // il nono giorno si salva Elmer, poi si va da lui e con la tanica nei distretti
        const int meta = !w.elmer ? (c.stato().giorno == 8 ? 18 : 0) : nucleo::Campagna::finestra_taniche(c.stato().giorno)[1] && !w.taniche ? 31 : w.taniche ? nucleo::LUOGO_DISTRETTO[dado(3)] : 0;
        const auto elmer = meta ? std::find(v.begin(), v.end(), nucleo::VAI + meta) : v.end();
        const int id = r != v.end() ? *r : elmer != v.end() && dado(4) ? *elmer : meta == 31 && c.stato().luogo == 31 && std::find(v.begin(), v.end(), nucleo::ASPETTA_ORA) != v.end() ? int{nucleo::ASPETTA_ORA} : serale(c, dado);
        if (id < 0 || !c.scegli(id)) return male("mossa rara rifiutata");
      }
      const auto t = Annali::leggi(c);
      for (const char* k : {"taniche", "generatori", "tradimenti", "ricatti"}) if (const auto q = t.find(k); q != t.end() && q->second) rare.insert(k);
    }
    for (const char* k : {"taniche", "generatori", "tradimenti", "ricatti"}) if (!rare.contains(k)) return male(std::string("misura irraggiungibile: ") + k);
  }
  // i pulsanti di una schermata chiusa non devono più rispondere, anche se il quadro nuovo non è ancora stato disegnato
  {
    Tela t;
    Tavolozza p{};
    Gioco g(dati, "");
    g.nuova(57);
    while (g.campagna().stato().fase != nucleo::Fase::finale) g.scegli(g.campagna().scelte().front());
    const auto prima = nucleo::impronta(g.campagna());
    for (int cy = 440; cy < ALTO; cy += 12) for (int cx = 560; cx < LARGO; cx += 30) {
      preme(g, '1');
      if (!g.discesa()) return male("il formicaio non si apre");
      g.passo(); g.disegna(t, p);
      preme(g, 'p'); preme(g, '6');                      // ci si ritira, e il clic arriva prima del disegno
      g.clic(cx, cy);
      if (g.discesa() || nucleo::impronta(g.campagna()) != prima) return male("risponde un pulsante di una schermata chiusa");
    }
  }
  // la musica: ogni brano suona, è pulito, arriva in fondo e tace
  Musica q(a);
  std::array<float, 1920> b;
  for (int i = 0; i < Musica::BRANI; ++i) for (const auto v : {Musica::amiga, Musica::dos}) {
    if (!q.ha(i, v)) continue;
    q.suona(i, v, 1);
    double forza = 0; int passi = 0;
    for (; passi < 50 * 90 && !q.finito(); ++passi) { q.genera(b.data(), 960); for (const float y : b) { if (!std::isfinite(y) || std::abs(y) > 1) return male("campione non valido"); forza += static_cast<double>(y) * y; } }
    if (!q.finito() || passi < 150) return male(std::string("il brano non finisce: ") + Musica::brani()[static_cast<std::size_t>(i)].nome);
    if (std::sqrt(forza / passi / 1920) < .02) return male(std::string("brano muto: ") + Musica::brani()[static_cast<std::size_t>(i)].nome);
  }
  std::printf("%zu obiettivi con icone diverse, %zu misure viste in 40 pellicole, %d brani\n", icone.size(), viste.size(), int{Musica::BRANI});
  std::string mai;
  for (const auto& k : Annali::misure()) if (!viste.contains(k.chiave)) mai += std::string(" ") + k.chiave;
  if (!mai.empty()) std::printf("mai viste:%s\n", mai.c_str());
  return 0;
}

// Una cartella temporanea che sparisce da sé
struct Provvisoria {
  std::string dove = (std::filesystem::temp_directory_path() / ("segnale57-" + std::to_string(getpid()))).string();
  Provvisoria() { std::filesystem::remove_all(dove); std::filesystem::create_directories(dove); }
  ~Provvisoria() { std::error_code e; std::filesystem::remove_all(dove, e); }
  void scrivi(const std::string& file, const std::string& testo) const { const auto p = std::filesystem::path(dove) / file; std::filesystem::create_directories(p.parent_path()); std::ofstream(p, std::ios::binary) << testo; }
  std::string leggi(const std::string& file) const { std::ifstream f(std::filesystem::path(dove) / file, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
};
#define PRETENDI(x) do { if (!(x)) { std::fprintf(stderr, "riga %d: %s\n", __LINE__, #x); return 1; } } while (0)

static int opzioni() {
  using I = Impostazioni;
  const Provvisoria d;
  const std::string file = d.dove + "/partita.sav";
  Tela t; Tavolozza p{};
  // ogni voce ha nome e spiegazione, sta al suo posto, si scrive e si rilegge
  const auto& r = I::righe();
  PRETENDI(static_cast<int>(r.size()) == I::VOCI);
  std::set<std::string> chiavi;
  for (std::size_t i = 0; i < r.size(); ++i) {
    PRETENDI(r[i].v == static_cast<I::V>(i) && r[i].serie >= r[i].da && r[i].serie <= r[i].a);
    PRETENDI(r[i].scelte.empty() || static_cast<int>(r[i].scelte.size()) == r[i].a - r[i].da + 1);
    PRETENDI(std::strlen(r[i].spiega[0]) > 20 && std::strlen(r[i].spiega[1]) > 15 && (r[i].azione || chiavi.insert(r[i].chiave).second));
  }
  { I a, b; for (const auto& q : r) if (!q.azione) a.metti(q.v, q.a); a.tasti.metti(3, Comandi::primo, "Left Ctrl"); b.leggi(a.scrivi()); for (const auto& q : r) if (!q.azione && !I::del_suono(q.v)) PRETENDI(b.di(q.v) == q.a); PRETENDI(b.tasti == a.tasti); b.leggi("schermo.quadro 99\nboh\ngioco.velocita ciao\ntasto.su\tEscape\t\t\n"); PRETENDI(b.di(I::quadro) == 2 && b.tasti.di(0, Comandi::primo).empty()); }
  // il riquadro: riempie, non deforma, multipli
  PRETENDI((I::riquadro(I::proporzione, 1920, 1200) == std::array{0, 60, 1920, 1080}) && (I::riquadro(I::proporzione, 2560, 1080) == std::array{320, 0, 1920, 1080}));
  PRETENDI((I::riquadro(I::stirata, 1000, 700) == std::array{0, 0, 1000, 700}) && (I::riquadro(I::multipli, 1366, 768) == std::array{203, 114, 960, 540}) && I::riquadro(I::multipli, 800, 600)[2] == 800);
  { Tavolozza a{}; for (std::size_t i = 0; i < 256; ++i) a[i] = static_cast<std::uint32_t>(i * 0x010307 & 0xffffff); auto b = a; I q; q.correggi(b); PRETENDI(a == b); q.metti(I::saturazione, 0); q.correggi(b); for (const auto c : b) PRETENDI((c >> 16) == (c & 255)); }
  // i tasti: di serie nessun doppione, quello preso ad altri si perde, le sigle seguono
  { Comandi c; std::set<std::string> v; for (std::size_t i = 0; i < Comandi::AZIONI; ++i) for (const auto q : {Comandi::primo, Comandi::secondo, Comandi::pad}) if (!c.di(i, q).empty()) { PRETENDI(v.insert((q == Comandi::pad ? "p:" : "t:") + c.di(i, q)).second && c.quale(c.di(i, q), q == Comandi::pad) == Comandi::azioni()[i].t); }
    PRETENDI(c.quale("Escape", false) == Tasto::esc && c.quale("Keypad 7", false) == Tasto::n7 && c.quale("F12", false) == Tasto::nessuno && c.sigle(false, true).at("Spazio") == "Spazio" && c.sigle(true, true).at("G") == "RB");
    const std::size_t prima = c.metti(4, Comandi::primo, "G"); PRETENDI(prima < Comandi::AZIONI && Comandi::azioni()[prima].t == Tasto::guida && c.quale("G", false) == Tasto::spazio && c.sigle(false, true).at("Spazio") == "G" && c.sigle(false, true).at("G") == "–"); }
  {
    Gioco g(SEGNALE_DATI, file);
    g.nuova(7);
    // tutte le pagine, tutte le righe, nelle due lingue, senza muovere la partita
    const auto registro = g.campagna().stato().registro.size();
    for (int l = 0; l < 2; ++l) { g.premi(Tasto::lingua); for (int q = 0; q < I::PAGINE; ++q) { g.apri_impostazioni(q); for (int k = 0; k < 34; ++k) { g.premi(k % 3 ? Tasto::giu : Tasto::su); g.passo(); g.disegna(t, p); g.muovi(k * 28, 90 + k * 11); } g.premi(Tasto::esc); PRETENDI(!g.sfogliando()); } }
    PRETENDI(g.campagna().stato().registro.size() == registro);
    // riassegnare dal gioco: «G» passa a Fuoco, e giocando fa quello
    g.apri_impostazioni(I::tastiera);
    for (int k = 0; k < 4; ++k) g.tasto_fisico("Down", false, true);
    g.tasto_fisico("Return", false, true); g.tasto_fisico("Return", false, true);                    // riservato: non si prende
    PRETENDI(g.impostazioni().tasti.di(4, Comandi::primo) == "Space");
    g.tasto_fisico("G", false, true);
    PRETENDI(g.impostazioni().tasti.di(4, Comandi::primo) == "G" && g.impostazioni().tasti.quale("Space", false) == Tasto::nessuno);
    g.tasto_fisico("Delete", false, true); PRETENDI(g.impostazioni().tasti.di(4, Comandi::primo).empty());
    g.premi(Tasto::esc);
    g.opzione(I::velocita, 1); g.opzione(I::musica, 3); g.opzione(I::lingua, 1);
    // salvataggio automatico: a ogni mattina, e poi da dove si era
    while (g.campagna().stato().giorno < 2) { g.scegli(g.campagna().scelte().front()); g.passo(); }
    PRETENDI(std::filesystem::exists(file + ".auto") && !std::filesystem::exists(file));
    g.congeda();
  }
  {
    Gioco g(SEGNALE_DATI, file);
    PRETENDI(g.impostazioni().percento() == 50 && g.opzione(I::musica) == 3 && g.opzione(I::lingua) == 1 && g.campagna().stato().giorno == 0);
    PRETENDI(g.riprendi_automatico() && g.campagna().stato().giorno == 2);
    // al rallentatore una prova in tempo reale non tocca i primati; a turni sì. Aprire le impostazioni la ferma
    const auto sfida = [&] {
      while (g.discesa()) g.premi(Tasto::esc);
      g.nuova(3);
      while (g.campagna().stato().fase != nucleo::Fase::finale) g.scegli(g.campagna().scelte().front());
      preme(g, '1');
      if (!g.discesa()) return false;
      g.passo(); g.premi(Tasto::impostazioni);
      const int fermo = g.discesa()->tempo();
      for (int k = 0; k < 20; ++k) g.passo();
      if (g.discesa()->tempo() != fermo) return false;
      g.premi(Tasto::esc);
      for (int k = 0; k < 60000 && !g.discesa()->stato().esito; ++k) { if (k % 5 == 0) pilota(g, false); g.passo(); }
      g.passo();
      const bool si = g.discesa()->stato().esito;
      preme(g, '!');
      return si;
    };
    PRETENDI(sfida());
    PRETENDI(g.annali().lente[Annali::discesa].prove == 1 && g.annali().primato[Annali::discesa].prove == 0);
    g.opzione(I::velocita, 3);
    PRETENDI(sfida());
    PRETENDI(g.annali().lente[Annali::discesa].prove == 1 && g.annali().primato[Annali::discesa].prove == 1);
    Annali q; PRETENDI(q.leggi_testo(g.annali().scrivi()) && q.lente[Annali::discesa].prove == 1 && q.scrivi() == g.annali().scrivi());
  }
  std::printf("%d voci in %d pagine, %zu azioni sui tasti: tutto a posto\n", int{I::VOCI}, int{I::PAGINE}, Comandi::AZIONI);
  return 0;
}

static int modifiche() {
  const Provvisoria d;
  const std::string dati = SEGNALE_DATI, comprese = dati + "/../mod", file = d.dove + "/partita.sav";
  Tela t; Tavolozza p{};
  {
    Catalogo c(dati, comprese, d.dove);
    PRETENDI(c.mod().size() >= 4 && c.attive() == 0 && c.regole_attive().empty());
    for (const auto& m : c.mod()) { for (const auto& e : m.errori) std::fprintf(stderr, "%s: %s\n", m.id.c_str(), e[0].c_str()); for (const auto& e : m.avvisi) std::fprintf(stderr, "%s: %s\n", m.id.c_str(), e[0].c_str()); PRETENDI(m.errori.empty() && m.avvisi.empty() && m.compresa && !m.descrizione[1].empty()); }
    // tutto quello che si può studiare si copia, e la copia è una mod sana che non cambia niente
    const std::string id = c.crea();
    PRETENDI(id == "mia-mod");
    int copie = 0;
    for (int g = 0; g < Catalogo::GENERI; ++g) {
      const auto v = c.nomi(static_cast<Catalogo::Genere>(g));
      PRETENDI(!v.empty());
      for (std::size_t i = 0; i < v.size(); ++i) if (g != Catalogo::musica || i == 2) { const auto s = c.copia(id, static_cast<Catalogo::Genere>(g), v[i]); if (!s[0].starts_with("Copiato")) { std::fprintf(stderr, "%s %s: %s\n", Catalogo::generi()[static_cast<std::size_t>(g)][0], v[i].c_str(), s[0].c_str()); return 1; } ++copie; }
    }
    PRETENDI(c.copia(id, Catalogo::suoni, c.nomi(Catalogo::suoni)[0])[0].starts_with("C’è già"));
    Catalogo e(dati, comprese, d.dove);
    const auto& m = e.mod()[static_cast<std::size_t>(e.trova(id))];
    for (const auto& q : m.errori) std::fprintf(stderr, "%s\n", q[0].c_str());
    PRETENDI(m.errori.empty() && m.brani.size() == 1 && m.quanti_obiettivi == 0);
    e.accendi(static_cast<std::size_t>(e.trova(id)));
    Catalogo f(dati, comprese, d.dove);
    PRETENDI(f.attive() == 1 && !f.regole_attive().empty());
    const Archivio vero(dati + "/estratti/risorse.bin"), suo = f.prendi_archivio();
    for (const auto& [k, i] : vero.immagini()) if (suo.immagine(k).px != i.px || suo.immagine(k).colori != i.colori) { std::fprintf(stderr, "l’immagine %s cambia copiandola\n", k.c_str()); return 1; }
    for (const auto& [k, s] : vero.suoni()) PRETENDI(suo.suoni().at(k).pcm == s.pcm);
    PRETENDI(suo.grezzo("wav/" + m.brani.begin()->first));
    for (int k = 1; k < nucleo::LUOGHI; ++k) PRETENDI(suo.luogo(k).apre == vero.luogo(k).apre && suo.luogo(k).chiude == vero.luogo(k).chiude);
    PRETENDI(suo.orari().minuti == vero.orari().minuti);
    // il gioco si interrompe caricandola: la volta dopo sono tutte ferme, e poi ci si riprova
    { Catalogo x(dati, comprese, d.dove); PRETENDI(!x.prudenza().empty() && x.attive() == 0); }
    { Catalogo x(dati, comprese, d.dove); PRETENDI(x.prudenza().empty() && x.attive() == 1); x.scampato(); }
    { Catalogo x(dati, comprese, d.dove); PRETENDI(x.attive() == 1); x.scampato();
      const auto i = static_cast<std::size_t>(x.trova(id));
      PRETENDI(x.esporta(i)[0].starts_with("Scritto ") && x.cestina(i)[0].find("cestino") != std::string::npos && x.trova(id) < 0);
      std::string pacco; for (const auto& q : std::filesystem::directory_iterator(d.dove + "/esportate")) pacco = q.path().string();
      PRETENDI(x.installa(pacco)[0].starts_with("Installata mia-mod"));
      PRETENDI(x.installa(pacco)[0].starts_with("Aggiornata mia-mod"));
      std::printf("%d pezzi copiati, esportati e reinstallati\n", copie); }
    Catalogo x(dati, comprese, d.dove); PRETENDI(x.trova(id) >= 0); x.cestina(static_cast<std::size_t>(x.trova(id)));
  }
  // quelle rovinate dicono dove e perché, e restano spente
  const std::vector<std::array<std::string, 3>> guasti{{"testi/x.tsv", "luogo.20\tsolo due\n", "testi/x.tsv:1: servono tre"}, {"testi/x.tsv", "\nluogo.999\ta\tb\n", "testi/x.tsv:2: il gioco non ha"}, {"regole/v.txt", "strade 900\n", "regole/v.txt:1:"}, {"regole/v.txt", "luogo 29 22 23\n", "regole/v.txt:1:"},
      {"colori/interfaccia.txt", "testo rosso\n", "colori/interfaccia.txt:1:"}, {"immagini/mappa.bmp", "BMniente", "immagini/mappa.bmp: non è"}, {"suoni/click.wav", "RIFF", "suoni/click.wav: non è"}, {"suoni/boh.wav", "RIFF", "suoni/boh.wav: il gioco non ha"}, {"obiettivi/o.tsv", "@\tNiente\tNothing\n", "obiettivi/o.tsv: "},
      {"obiettivi/o.tsv", "@\tLa valle\tThe valley\nq\tinventata\t1\ta\ta\ta\ta\t1\tcoppa 0 0\n", "obiettivi/o.tsv: "}, {"caratteri/t16.psf", "xx", "caratteri/t16.psf: "}, {"mod.txt", "nome\n", "mod.txt:1:"}, {"musica/01.wav", std::string(60, 'R'), "musica/01.wav: "}};
  for (const auto& g : guasti) {
    std::filesystem::remove_all(d.dove + "/mod");
    d.scrivi("mod/rotta/mod.txt", "nome = Rotta\n"); d.scrivi("mod/rotta/" + g[0], g[1]); d.scrivi("mod/ordine.txt", "+ rotta\n");
    Catalogo c(dati, comprese, d.dove);
    const auto& m = c.mod()[static_cast<std::size_t>(c.trova("rotta"))];
    if (m.errori.empty() || !m.errori[0][0].starts_with(g[2]) || m.attiva || c.attive()) { std::fprintf(stderr, "«%s» doveva dare «%s», ha dato «%s»\n", g[0].c_str(), g[2].c_str(), m.errori.empty() ? "niente" : m.errori[0][0].c_str()); return 1; }
  }
  // byte a caso in un pacco buono: mai un inciampo, mai un file fuori posto
  std::filesystem::remove_all(d.dove + "/mod");
  {
    Catalogo c(dati, comprese, d.dove);
    PRETENDI(c.esporta(static_cast<std::size_t>(c.trova("ferramenta")))[0].starts_with("Scritto"));
    const std::string buono = d.leggi("esportate/ferramenta-1.0.segnale57");
    PRETENDI(buono.size() > 1000);
    std::uint32_t q = 57;
    for (int k = 0; k < 300; ++k) { std::string s = buono; for (int j = 0; j < 1 + k % 5; ++j) { q = q * 1664525u + 1013904223u; s[q % s.size()] = static_cast<char>(q >> 24); } if (k % 7 == 0) s.resize(q % s.size()); d.scrivi("prova.segnale57", s); c.installa(d.dove + "/prova.segnale57"); }
    for (const auto& f : std::filesystem::directory_iterator(d.dove)) { const auto s = f.path().filename().string(); PRETENDI(s == "mod" || s == "esportate" || s == "prova.segnale57"); }
    d.scrivi("fuori.segnale57", nucleo::Pacco{{{"rotta/mod.txt", "nome = x\n"}, {"rotta/../../fuori.txt", "x"}}}.zip());
    c.installa(d.dove + "/fuori.segnale57"); PRETENDI(!std::filesystem::exists(d.dove + "/fuori.txt") && !std::filesystem::exists(d.dove + "/mod/fuori.txt"));
  }
  std::filesystem::remove_all(d.dove + "/mod");
  // da dentro il gioco: si accendono tutte, la partita resta, con altre regole se ne gioca un'altra, spente si ritrova la prima
  auto g = std::make_unique<Gioco>(dati, file, d.dove);
  g->nuova(5);
  for (int k = 0; k < 6; ++k) g->scegli(g->campagna().scelte().front());
  const auto registro = g->campagna().stato().registro;
  const auto rinasci = [&] { const auto e = g->lascia(); g.reset(); g = std::make_unique<Gioco>(dati, file, d.dove); g->eredita(e); for (int k = 0; k < 3; ++k) { g->passo(); g->disegna(t, p); } g->catalogo().scampato(); };
  const auto su = [&](const char* id) { g->premi(Tasto::esc); g->apri_mod(); for (int k = 0; k < 40 && g->catalogo().mod()[static_cast<std::size_t>(g->mod_scelta())].id != id; ++k) g->premi(Tasto::giu); g->premi(Tasto::invio); if (g->rinasce()) rinasci(); };
  for (const char* id : {"fosfori-ambra", "ferramenta", "giro-turistico"}) { su(id); PRETENDI(g->campagna().stato().registro == registro); }
  PRETENDI(g->catalogo().attive() == 3 && p[CREMA] == 0xffc060 && g->medaglie().elenco().size() == Medaglie(dati + "/obiettivi.tsv", g->archivio()).elenco().size() + 3);
  su("strade-buone");
  PRETENDI(!g->catalogo().regole_attive().empty() && g->campagna().stato().registro.empty() && g->archivio().luogo(33).chiude == 22);
  g->scegli(g->campagna().scelte().front());
  su("strade-buone");
  PRETENDI(g->catalogo().regole_attive().empty() && g->campagna().stato().registro == registro);
  su("strade-buone");
  PRETENDI(g->campagna().stato().registro.size() == 1);
  su("strade-buone");
  // ogni pezzo della pagina di studio si disegna, nelle due lingue
  for (int l = 0; l < 2; ++l) {
    g->premi(Tasto::lingua);
    for (int q = 0; q < Catalogo::GENERI; ++q) {
      g->apri_studio(q); g->premi(Tasto::destra);
      for (int k = 0; k < 700; k += 1 + (q == Catalogo::immagini ? 6 : 40)) { g->disegna(t, p); g->premi(k % 3 ? Tasto::giu : Tasto::destra); if (k % 97 == 0) g->premi(Tasto::spazio); g->battuta(); }
      g->premi(Tasto::esc); g->premi(Tasto::esc);
    }
    g->premi(Tasto::aiuto); g->disegna(t, p); g->premi(Tasto::esc);
  }
  g->premi(Tasto::esc);
  PRETENDI(!g->sfogliando());
  // durante una prova le mod non si toccano
  while (g->campagna().stato().fase != nucleo::Fase::finale) g->scegli(g->campagna().scelte().front());
  preme(*g, '1'); PRETENDI(g->in_minigioco());
  g->apri_mod(); g->premi(Tasto::invio); PRETENDI(!g->rinasce());
  std::puts("mod: comprese, proprie, rovinate, pacchi e passaggi a posto");
  return 0;
}

static int prova(int quante) {
  Tela t;
  Tavolozza p{};
  const std::string dati = SEGNALE_DATI;
  const std::string file = std::string(std::getenv("TMPDIR") ? std::getenv("TMPDIR") : "/tmp") + "/segnale57-prova-" + std::to_string(getpid()) + ".sav";
  Gioco g(dati, file);
  // ogni lettera dei testi deve esistere nei tre caratteri
  {
    std::ifstream f(dati + "/estratti/testi.tsv");
    const std::string tutto{std::istreambuf_iterator<char>(f), {}};
    for (const char* c : {"t14", "t16", "t24"}) {
      const Carattere k(dati + "/caratteri/" + c + ".psf");
      for (const char32_t u : utf8(tutto + "·−–…°×←↑→↓")) if (u >= 32 && !k.ha(u)) { std::fprintf(stderr, "%s: manca U+%04X\n", c, static_cast<unsigned>(u)); return 1; }
    }
  }
  std::set<int> finali, fondi, esiti, fughe, corse, lame, fuochi, voli, convogli, ritorni, valle, colonie, paese, stanze, serate, casi, notti, bob;
  std::array<int, 4> cieli{};
  std::array<int, 2> cloche{};                         // voli alla cloche finiti, e riusciti
  std::uint32_t x = 57;
  const auto dado = [&](std::uint32_t k) { x = x * 1664525u + 1013904223u; return (x >> 16) % k; };
  for (int i = 0; i < quante; ++i) {
    const std::size_t storia = g.annali().storia.size();
    g.nuova(static_cast<std::uint32_t>(i) * 3331u);
    if (g.annali().storia.size() < storia) { std::fputs("la storia perde pellicole\n", stderr); return 1; }
    for (const char* k : {"&", "=", "+"}) {              // le tre pagine: tasti e clic a caso, e la campagna resta com'era
      const auto prima = impronta(g.campagna());
      preme(g, *k);
      for (int j = 0; j < 25; ++j) { if (dado(4) == 0) { const int cx = static_cast<int>(dado(LARGO)), cy = 46 + static_cast<int>(dado(490)); g.muovi(cx, cy); g.disegna(t, p); g.clic(cx, cy); } else preme(g, "^_<>m12345s"[dado(11)]); g.passo(); g.disegna(t, p); }
      preme(g, 'e'); g.passo();
      if (impronta(g.campagna()) != prima) { std::fputs("una pagina tocca la campagna\n", stderr); return 1; }
    }
    if (i % 3 == 0) {                                  // dal menu si apre una fuga di prova: la campagna non deve accorgersene
      const auto prima = impronta(g.campagna());
      preme(g, 'e');
      for (int k = 0; k < 12; ++k) preme(g, '_');
      g.premi(Tasto::invio);
      preme(g, '1');
      if (!g.in_libera()) { std::fputs("partita libera non aperta\n", stderr); return 1; }
      for (int k = 0; k < 200 && !g.fuga()->stato().esito; ++k) evade(g, true);
      g.disegna(t, p);
      if (g.fuga()->stato().esito != 2) { std::fputs("il pilota non esce\n", stderr); return 1; }
      preme(g, '2');
      if (g.fuga() || impronta(g.campagna()) != prima) { std::fputs("la prova tocca la campagna\n", stderr); return 1; }
    }
    if (i % 3 == 1) {                                  // la serie libera: sei vittorie di fila, sempre fuori dalla campagna
      const auto prima = impronta(g.campagna());
      preme(g, 'e');
      for (int k = 0; k < 12; ++k) preme(g, '_');
      preme(g, '!');
      preme(g, '2');
      for (int giro = 0; giro < nucleo::Sfida::SFIDE; ++giro) {
        if (!g.in_libera() || !g.sfida() || g.sfida()->stato().giro != giro) { std::fprintf(stderr, "serie libera ferma alla sfida %d\n", giro + 1); return 1; }
        g.disegna(t, p);
        preme(g, '!');
        for (int k = 0; k < 400 && g.sfida()->stato().dopo < 32; ++k) guida(g, 190);
        g.disegna(t, p);
        if (g.sfida()->stato().esito != 1) { std::fputs("il pilota perde\n", stderr); return 1; }
        preme(g, giro + 1 < nucleo::Sfida::SFIDE ? '1' : '2');
      }
      if (g.sfida() || impronta(g.campagna()) != prima) { std::fputs("la serie tocca la campagna\n", stderr); return 1; }
    }
    if (i % 6 == 4) {                                  // i sei allarmi, da tre a otto focolai
      const auto prima = impronta(g.campagna());
      preme(g, 'e');
      for (int k = 0; k < 12; ++k) preme(g, '_');
      preme(g, '!');
      preme(g, '4');
      for (int k = 0; k < 6; ++k) {
        if (!g.in_libera() || !g.incendio() || g.incendio()->focolai() != 3 + k) { std::fprintf(stderr, "serie degli allarmi ferma al %d\n", k + 1); return 1; }
        for (int m = 0; m < 400 && !g.incendio()->stato().esito; ++m) { pompiere(g, true); if (m % 4 == 0) g.disegna(t, p); }
        for (int m = 0; m < 60; ++m) g.passo();
        g.disegna(t, p);
        if (g.incendio()->stato().esito != 1) { std::fputs("il pompiere perde\n", stderr); return 1; }
        preme(g, k < 5 ? '1' : '2');
      }
      if (g.capitolo() >= 0 || impronta(g.campagna()) != prima) { std::fputs("gli allarmi toccano la campagna\n", stderr); return 1; }
    }
    if (i % 6 == 1) {                                  // il volo libero: ore, venti, quote, salti sulla carta, album, e niente resta nella campagna
      const auto prima = impronta(g.campagna());
      preme(g, 'e');
      for (int k = 0; k < 12; ++k) preme(g, '_');
      preme(g, '!');
      preme(g, '5');
      if (!g.in_libera() || !g.volo() || g.tappa() != 1) { std::fputs("volo libero non aperto\n", stderr); return 1; }
      for (int k = 0; k < 120 && g.volo(); ++k) {
        for (int m = 0; m < 14; ++m) { if (k % 3 == 0) g.tieni(m % 4 ? Tasto::sinistra : Tasto::su, true); g.passo(); g.tieni(Tasto::sinistra, false); g.tieni(Tasto::su, false); }
        preme(g, "uhfrgss^<>_jj"[dado(13)]);
        if (k % 4 == 0) { preme(g, 'm'); g.disegna(t, p); clic(g, {60 + static_cast<int>(dado(840)), 40 + static_cast<int>(dado(420))}); preme(g, 's'); }
        g.disegna(t, p, .5f); g.prendi_suoni();
      }
      for (int k = 0; k < 400 && !g.album(); ++k) {     // se il caso non ha inquadrato niente, si salta sulla carta finché c'è un luogo da fotografare
        preme(g, 'm'); g.disegna(t, p); clic(g, {60 + static_cast<int>(dado(840)), 40 + static_cast<int>(dado(420))});
        for (int m = 0; m < 14; ++m) g.passo();
        preme(g, 's');
      }
      while (g.tappa() == 1) { preme(g, 'p'); g.disegna(t, p); preme(g, '5'); }
      if (g.volo() || g.in_libera() || !g.album() || impronta(g.campagna()) != prima) { std::fputs("il volo libero tocca la campagna\n", stderr); return 1; }
      preme(g, 'e'); preme(g, '1');
    }
    if (i % 6 == 3) {                                  // i convogli liberi: ogni zona, da zero a tre jet, sereno e tempesta, le quattro ore
      const auto prima = impronta(g.campagna());
      preme(g, 'e');
      for (int k = 0; k < 12; ++k) preme(g, '_');
      preme(g, '!');
      preme(g, '6');
      for (int giro = 0; giro < 8; ++giro) {
        if (!g.in_libera() || !g.fronte() || g.schieramento() != 0) { std::fprintf(stderr, "convoglio libero non aperto, giro %d\n", giro); return 1; }
        for (const char k : {'1', '2', '4'}) preme(g, k);
        if (giro % 2) preme(g, '3');
        g.disegna(t, p);
        preme(g, giro % 3 == 2 ? '7' : '6');
        const int meglio = g.fronte()->salvabili();
        for (int m = 0; m < 9 && !g.fronte()->stato().esito; ++m) { sergente(g, 0); for (int k = 0; k < 60; ++k) { g.passo(); if (k % 7 == 0) g.disegna(t, p); } g.prendi_suoni(); }
        for (int k = 0; k < 200 && g.schieramento() == 2; ++k) { g.passo(); if (k % 9 == 0) g.disegna(t, p); }
        if (g.schieramento() != 3 || g.fronte()->stato().esito != 83 - meglio) { std::fputs("il sergente sbaglia\n", stderr); return 1; }
        g.disegna(t, p); preme(g, 'j'); g.disegna(t, p); preme(g, 'j');
        preme(g, giro < 7 ? '2' : '3');
      }
      if (g.schieramento() >= 0 || impronta(g.campagna()) != prima) { std::fputs("i convogli liberi toccano la campagna\n", stderr); return 1; }
      preme(g, 'e'); preme(g, '1');
    }
    if (i % 6 == 0) {                                  // i soccorsi liberi: ogni zona e contatto, da due a sei formiche, le quattro ore, a passi e in tempo reale
      const auto prima = impronta(g.campagna());
      preme(g, 'e');
      for (int k = 0; k < 12; ++k) preme(g, '_');
      preme(g, '!');
      preme(g, '7');
      for (int giro = 0; giro < 10; ++giro) {
        if (!g.in_libera() || !g.soccorso() || g.rientro() != 0) { std::fprintf(stderr, "soccorso libero non aperto, giro %d\n", giro); return 1; }
        for (const char k : {'1', '2', '3', '4'}) preme(g, k);
        if (giro % 3 == 1) preme(g, '5');
        g.disegna(t, p);
        preme(g, giro % 3 == 2 ? '8' : '7');
        const bool via = !g.soccorso()->piano().empty();
        for (int m = 0; m < 90 && !g.soccorso()->stato().esito; ++m) { rientro(g, 0); if (giro % 3 != 2) for (int k = 0; k < 5; ++k) g.passo(); g.disegna(t, p, .5f); g.prendi_suoni(); }
        for (int k = 0; k < 200 && g.rientro() != 3; ++k) { g.passo(); if (k % 9 == 0) g.disegna(t, p); }
        if (g.rientro() != 3 || (via && giro % 3 != 2 && g.soccorso()->stato().esito != nucleo::SOCCORSO_RIUSCITO)) { std::fputs("la via consigliata non riporta a casa\n", stderr); return 1; }
        g.disegna(t, p); preme(g, 'j'); g.disegna(t, p); preme(g, 'j');
        preme(g, giro < 9 ? '2' : '3');
      }
      if (g.rientro() >= 0 || impronta(g.campagna()) != prima) { std::fputs("i soccorsi liberi toccano la campagna\n", stderr); return 1; }
      preme(g, 'e'); preme(g, '1');
    }
    if (i % 3 == 2) {                                  // i quattro rivali, uno dopo l'altro, nei tre ritmi
      const auto prima = impronta(g.campagna());
      preme(g, 'e');
      for (int k = 0; k < 12; ++k) preme(g, '_');
      preme(g, '!');
      preme(g, '3');
      g.disegna(t, p);
      preme(g, static_cast<char>('1' + i / 3 % 3));
      for (int chi = 0; chi < 4; ++chi) {
        if (!g.in_libera() || !g.duello() || g.duello()->ice() != (chi == 3)) { std::fprintf(stderr, "serie dei duelli ferma al rivale %d\n", chi + 1); return 1; }
        while (!g.duello()->stato().esito) { g.passo(); g.disegna(t, p); scambio(g, true); g.disegna(t, p); }
        for (int k = 0; k < 60; ++k) g.passo();
        g.disegna(t, p);
        if (g.duello()->stato().esito != 1) { std::fputs("il duellante perde\n", stderr); return 1; }
        preme(g, chi < 3 ? '1' : '2');
      }
      if (g.duello() || impronta(g.campagna()) != prima) { std::fputs("i duelli toccano la campagna\n", stderr); return 1; }
    }
    for (int mosse = 0; g.campagna().stato().fase != nucleo::Fase::conclusa; ++mosse) {
      if (mosse > 3000) { std::fprintf(stderr, "partita bloccata, seme %u\n", g.campagna().stato().seme); return 1; }
      if (const auto* d = g.discesa()) {               // sottoterra: il pilota, con qualche disturbo
        if (d->stato().esito) { g.disegna(t, p); esiti.insert(d->stato().esito); preme(g, '1'); continue; }
        if (dado(9) == 0) { g.tieni(Tasto::destra, true); g.passo(); g.tieni(Tasto::destra, false); }
        if (dado(9) == 0) clic(g, {static_cast<int>(dado(LARGO)), 31 + static_cast<int>(dado(430))});
        if (!g.discesa()) continue;                   // un clic può anche ritirare la spedizione
        if (dado(20) == 0) for (const char k : {'f', 'm', 'l', 'm', 'p', 'p'}) { preme(g, k); g.disegna(t, p); }
        if (dado(20) == 0) {
          const auto prima = impronta(*g.discesa());
          if (!g.salva() || !g.carica() || !g.discesa() || impronta(*g.discesa()) != prima) { std::fputs("spedizione salvata diversa\n", stderr); return 1; }
          preme(g, '1');                              // dopo il caricamento si riparte dalla pausa
        }
        if (!g.discesa()->stato().esito && dado(300) == 0) { const bool ferma = g.in_pausa(); preme(g, 'p'); preme(g, '6'); if (g.discesa()) { std::fprintf(stderr, "ritirata non riuscita: gia' in pausa %d, seme %u\n", ferma, g.campagna().stato().seme); return 1; } continue; }
        g.disegna(t, p, .5f);
        for (int k = 0; k < 60 && g.discesa(); ++k) { pilota(g, i % 2); g.passo(); g.prendi_suoni(); }
        if (g.discesa() && !g.discesa()->stato().esito && dado(3) == 0) { g.perdi_fuoco(); g.disegna(t, p); preme(g, '1'); }
        continue;
      }
      if (g.sfida()) {                                 // in strada: bene, male, frenando, con pause e perdite di fuoco
        g.disegna(t, p);
        if (dado(8) == 0 && !g.in_libera()) { preme(g, 'e'); if (g.sfida()) { std::fputs("la sfida non si rifiuta\n", stderr); return 1; } continue; }
        preme(g, '!');
        const int modo = static_cast<int>(dado(4));
        for (int k = 0; k < 400 && g.sfida()->stato().dopo < 32; ++k) {
          guida(g, modo == 1 ? 40 : 190);
          if (modo == 2 && k == 120) preme(g, 's');
          if (dado(90) == 0) { g.perdi_fuoco(); const int fermo = g.sfida()->stato().tempo; g.passo(); if (g.sfida()->stato().tempo != fermo && !g.sfida()->stato().esito) { std::fputs("la pausa non ferma la corsa\n", stderr); return 1; } if (!g.sfida()->stato().esito) { g.disegna(t, p); preme(g, '1'); } }
          if (k % 40 == 0) g.disegna(t, p, .5f);
          g.prendi_suoni();
        }
        const int esito = g.sfida()->stato().esito;
        if (!esito || (modo != 1 && modo != 2 && esito != 1)) { std::fprintf(stderr, "corsa finita male: modo %d esito %d\n", modo, esito); return 1; }
        corse.insert(esito);
        g.disegna(t, p);
        const bool libera = g.in_libera();
        preme(g, libera ? '2' : '1');
        if (g.sfida() || (!libera && (g.campagna().stato().duelli.empty() || g.campagna().stato().duelli.back().esito != 59 + esito))) { std::fputs("esito della corsa perduto\n", stderr); return 1; }
        continue;
      }
      if (g.in_nettuno()) {                            // le pagine di Neptune: avanti, indietro, coi tasti e col mouse, uscendo prima di decidere, salvando in mezzo
        g.passo(); g.disegna(t, p);
        fondi.insert(g.pagina_nettuno() + 1000);
        if (dado(25) == 0) { preme(g, 'e'); if (g.in_nettuno()) { std::fputs("Neptune non si chiude\n", stderr); return 1; } continue; }
        if (dado(25) == 0) { const auto prima = impronta(g.campagna()); if (!g.salva() || !g.carica() || impronta(g.campagna()) != prima || g.in_nettuno()) { std::fputs("Neptune salvata diversa\n", stderr); return 1; } continue; }
        const int via = g.campagna().stato().nettuno.via, coltello = g.campagna().stato().nettuno.duello;
        switch (dado(7)) {
          case 0: preme(g, '<'); break;
          case 1: preme(g, 'l'); g.disegna(t, p); preme(g, 'l'); break;
          case 2: { const int cx = 562 + static_cast<int>(dado(390)), cy = 384 + static_cast<int>(dado(150)); g.muovi(cx, cy); g.disegna(t, p); g.clic(cx, cy); break; }
          case 3: preme(g, "^_"[dado(2)]); g.disegna(t, p); preme(g, '!'); break;
          default: preme(g, static_cast<char>('1' + dado(2)));
        }
        const auto& q = g.campagna().stato().nettuno;
        if (!via && q.via) bob.insert(q.via);
        if (!coltello && q.duello) bob.insert(q.duello);
        if (q.trovata) bob.insert(nucleo::JACKIE_PARLA);
        g.prendi_suoni();
        continue;
      }
      if (g.duello()) {                                // al drive-in: bene, male, a tempo scaduto, ritirandosi, con salvataggi in mezzo
        g.disegna(t, p);
        if (dado(8) == 0) { preme(g, 'e'); if (g.duello()) { std::fputs("il duello non si rifiuta\n", stderr); return 1; } continue; }
        const int ritmo = static_cast<int>(dado(3)), modo = static_cast<int>(dado(4));
        const bool da_bob = g.da_bob();
        preme(g, static_cast<char>('1' + ritmo));
        bool ritirato = false;
        while (!g.duello()->stato().esito) {
          if (modo == 3 && g.duello()->stato().scambi == 4) { preme(g, 'p'); g.disegna(t, p); preme(g, '6'); ritirato = true; break; }
          if (dado(5) == 0) {
            const auto prima = impronta(*g.duello());
            if (!g.salva() || !g.carica() || !g.duello() || impronta(*g.duello()) != prima) { std::fputs("duello salvato diverso\n", stderr); return 1; }
            g.disegna(t, p); preme(g, '1');
          }
          if (ritmo && dado(6) == 0) { g.perdi_fuoco(); const int fermo = g.duello()->stato().scambi; for (int k = 0; k < 90; ++k) g.passo(); if (g.duello()->stato().scambi != fermo) { std::fputs("la pausa non ferma il duello\n", stderr); return 1; } preme(g, '1'); }
          if (ritmo && modo == 2) { const int prima = g.duello()->stato().scambi; for (int k = 0; k < 71 + Arena::DURATA; ++k) g.passo(); if (g.duello()->stato().scambi == prima) { std::fputs("il tempo non scade\n", stderr); return 1; } }
          else scambio(g, modo != 1);
          g.disegna(t, p); g.prendi_suoni();
        }
        if (!ritirato) {
          const int esito = g.duello()->stato().esito;
          for (int k = 0; k < 60; ++k) g.passo();
          g.disegna(t, p);
          preme(g, '1');
          if (da_bob ? g.campagna().stato().nettuno.duello != (esito == 1 ? nucleo::BOB_VINTO : esito == -1 ? nucleo::BOB_FERISCE : nucleo::BOB_LASCIATO) || !g.in_nettuno() : g.campagna().stato().lama != (esito == 1 ? nucleo::LAMA_VINTA : esito == -1 ? nucleo::LAMA_PERSA : nucleo::LAMA_PARI)) { std::fputs("esito del duello perduto\n", stderr); return 1; }
        }
        if (g.duello() || !(da_bob ? g.campagna().stato().nettuno.duello : g.campagna().stato().lama)) { std::fputs("duello non concluso\n", stderr); return 1; }
        if (da_bob) bob.insert(g.campagna().stato().nettuno.duello); else lame.insert(g.campagna().stato().lama);
        continue;
      }
      if (g.sala() >= 0) {                             // una stanza del paese: bene, male, in tempo reale, ritirandosi, tornando fuori prima di cominciare
        const auto roghi = [&] { int k = 0; for (const auto& a : g.campagna().stato().roghi) k += a.esito != nucleo::Rogo::acceso; return k; };
        const int modo = static_cast<int>(dado(5)), quanti = roghi(), sala = g.sala();
        const auto intatta = impronta(g.campagna());
        g.disegna(t, p);
        if (modo == 4) {
          preme(g, 'p'); g.disegna(t, p); preme(g, '6');
          if (g.sala() >= 0 || impronta(g.campagna()) != intatta || !g.in_paese()) { std::fputs("dalla stanza non si torna al centralino\n", stderr); return 1; }
          g.disegna(t, p); preme(g, 'e'); continue;
        }
        if (modo == 2) preme(g, 'r');
        bool via = false;
        for (int giri = 0; !g.incendio()->stato().esito; ++giri) {
          if (giri > 4000) { std::fputs("stanza senza fine\n", stderr); return 1; }
          if (modo == 3 && giri == 5) { preme(g, 'p'); g.disegna(t, p); preme(g, '6'); via = g.sala() < 0; if (!via) { std::fputs("dalla stanza non ci si ritira\n", stderr); return 1; } break; }
          if (dado(6) == 0) {
            const auto prima = impronta(*g.incendio());
            if (!g.salva() || !g.carica() || !g.incendio() || g.sala() != sala || impronta(*g.incendio()) != prima || impronta(g.campagna()) != intatta) { std::fputs("stanza salvata diversa\n", stderr); return 1; }
            g.disegna(t, p); preme(g, '1');
          }
          if (dado(9) == 0) preme(g, "ugfl"[dado(4)]);
          pompiere(g, modo != 1);
          if (giri % 3 == 0) g.disegna(t, p);
          g.prendi_suoni();
        }
        if (!via) { for (int k = 0; k < 60; ++k) g.passo(); g.disegna(t, p); preme(g, '1'); }
        paese.insert(g.campagna().stato().registro.back());
        stanze.insert(sala);
        if (g.sala() >= 0 || roghi() != quanti + 1 || !g.in_paese()) { std::fputs("esito della stanza perduto\n", stderr); return 1; }
        g.disegna(t, p); preme(g, 'e');
        continue;
      }
      if (g.capitolo() >= 0) {                         // da Biff: con o senza quaderno, bene, male, a mira libera, in tempo reale, scappando
        g.disegna(t, p);
        if (g.in_libera()) {                           // un clic a caso ha aperto la serie libera: si esce
          if (g.incendio()->stato().esito) { for (int k = 0; k < 60; ++k) g.passo(); preme(g, '2'); } else { preme(g, 'p'); preme(g, '4'); }
          if (g.capitolo() >= 0) { std::fputs("dalla serie libera non si esce\n", stderr); return 1; }
          continue;
        }
        if (g.capitolo() == 0 && dado(8) == 0) { preme(g, 'e'); if (g.capitolo() >= 0) { std::fputs("il campione non si rifiuta\n", stderr); return 1; } continue; }
        int quaderno = static_cast<int>(dado(2));
        const bool daccapo = g.capitolo() == 0;        // un clic a caso può aver già scelto
        int modo = static_cast<int>(dado(5));
        if (daccapo && i >= quante / 2) for (int k = 0; k < 4; ++k) if (!fuochi.contains(nucleo::FUOCO_SPENTO + k)) { quaderno = k / 2; modo = k % 2; break; }      // da metà in poi si cerca l'esito che manca
        if (daccapo) preme(g, static_cast<char>('1' + quaderno));
        for (int k = 0; k < 40 && g.capitolo() == 1; ++k) { g.passo(); if (k % 9 == 0) g.disegna(t, p); }
        if (g.capitolo() == 1 && dado(2)) preme(g, 's'); else for (int k = 0; k < 400 && g.capitolo() == 1; ++k) g.passo();
        if (!daccapo && g.incendio()) quaderno = g.incendio()->focolai() == 4;
        if (g.capitolo() != 2 || g.incendio()->focolai() != (quaderno ? 4 : 2)) { std::fprintf(stderr, "il filmato non finisce: partita %d capitolo %d focolai %d quaderno %d\n", i, g.capitolo(), g.incendio() ? g.incendio()->focolai() : -1, quaderno); return 1; }
        if (modo == 3) preme(g, 'r');
        if (modo == 4) preme(g, 'm');
        bool via = false;
        for (int giri = 0; !g.incendio()->stato().esito; ++giri) {
          if (giri > 4000) { std::fputs("incendio senza fine\n", stderr); return 1; }
          if (modo == 2 && giri == 9) { preme(g, 'p'); g.disegna(t, p); preme(g, '6'); via = true; break; }
          if (dado(6) == 0) {
            const auto prima = impronta(*g.incendio());
            if (!g.salva() || !g.carica() || !g.incendio() || impronta(*g.incendio()) != prima) { std::fputs("incendio salvato diverso\n", stderr); return 1; }
            g.disegna(t, p); preme(g, '1');
            if (modo == 4) preme(g, 'm');
          }
          if (modo == 3 && dado(9) == 0) { g.perdi_fuoco(); const int fermo = g.incendio()->stato().tempo; g.passo(); if (g.incendio()->stato().tempo != fermo) { std::fputs("la pausa non ferma il fuoco\n", stderr); return 1; } g.disegna(t, p); preme(g, '1'); }
          if (dado(7) == 0) { g.disegna(t, p); clic(g, {static_cast<int>(dado(LARGO)), 28 + static_cast<int>(dado(428))}); }
          if (modo == 4 && dado(3) == 0) { g.tieni(Tasto::destra, true); g.passo(); g.passo(); g.tieni(Tasto::destra, false); }
          if (dado(12) == 0) preme(g, "ugfl"[dado(4)]);
          pompiere(g, modo != 1);
          if (giri % 3 == 0) g.disegna(t, p);
          g.prendi_suoni();
        }
        const int esito = via ? -1 : g.incendio()->stato().esito;
        if (!via) { for (int k = 0; k < 60; ++k) g.passo(); g.disegna(t, p); preme(g, '1'); }
        const int id = nucleo::FUOCO_SPENTO + quaderno * 2 + (esito == 1 ? 0 : 1);
        if (g.capitolo() >= 0 || g.campagna().stato().incendio != id) { std::fprintf(stderr, "esito dell'incendio perduto: %d invece di %d\n", g.campagna().stato().incendio, id); return 1; }
        fuochi.insert(id);
        continue;
      }
      if (g.tappa() >= 0) {                            // con Louie: a settori, alla cloche, a secco, rinunciando, con salvataggi in volo
        g.disegna(t, p);
        if (g.in_libera()) { while (g.tappa() == 1) { preme(g, 'p'); preme(g, '5'); } continue; }
        const std::size_t quanti = g.campagna().stato().voli.size();
        if (g.tappa() == 0 && dado(8) == 0) { preme(g, 'e'); if (g.tappa() >= 0 || g.campagna().stato().voli.size() != quanti) { std::fputs("il volo non si rifiuta\n", stderr); return 1; } continue; }
        const int modo = static_cast<int>(dado(5));    // 0 e 1 a settori, 2 alla cloche, 3 a secco, 4 abbandona
        if (g.tappa() == 0) preme(g, modo == 2 ? '2' : '1');
        else if (g.alla_cloche() != (modo == 2)) preme(g, 'r');      // un clic a caso l'aveva già fatto decollare
        for (int k = 0; k < 40; ++k) g.passo();
        bool via = false;
        for (int giri = 0; g.tappa() == 1; ++giri) {
          if (giri > 9000) { std::fputs("volo senza fine\n", stderr); return 1; }
          if (modo == 2) { barra(g); if (giri % 40 == 0) g.disegna(t, p, .5f); }
          else if (modo == 3) { preme(g, "^_"[giri % 2]); for (int k = 0; k < 40; ++k) g.passo(); }
          else settore(g);
          if (g.tappa() != 1) break;
          if (modo == 4 && giri == 3) { preme(g, 'p'); g.disegna(t, p); preme(g, '7'); via = true; break; }
          if (dado(modo == 2 ? 400 : 9) == 0) {
            const auto prima = impronta(*g.volo());
            if (!g.salva() || !g.carica() || !g.volo() || impronta(*g.volo()) != prima) { std::fputs("volo salvato diverso\n", stderr); return 1; }
            g.disegna(t, p); preme(g, '1');
          }
          if (dado(modo == 2 ? 400 : 9) == 0) { g.perdi_fuoco(); g.disegna(t, p); if (modo == 2) preme(g, '1'); }
          if (dado(modo == 2 ? 300 : 7) == 0) { for (const char k : {'f', 's', 'g', 'm', 'm', 'j', 'j', 'l'}) { preme(g, k); g.passo(); g.disegna(t, p); } }
          if (modo != 2 && dado(3) == 0) g.disegna(t, p, .5f);
          g.prendi_suoni();
        }
        g.tieni(Tasto::giu, false); g.tieni(Tasto::destra, false); g.tieni(Tasto::sinistra, false);
        const int esito = via ? -1 : g.volo()->stato().esito;
        if (!via) {
          for (int k = 0; k < 400 && g.tappa() == 2; ++k) { g.passo(); if (k % 30 == 0) g.disegna(t, p); }
          if (g.tappa() != 3) { std::fputs("l'aereo non atterra\n", stderr); return 1; }
          g.disegna(t, p); preme(g, '1');
        }
        if (modo < 2 && esito != 1) { std::fputs("il pilota non rientra\n", stderr); return 1; }
        if (modo == 2) { ++cloche[0]; cloche[1] += esito == 1; }
        const auto& fatti = g.campagna().stato().voli;
        if (g.tappa() >= 0 || fatti.size() != quanti + 1 || fatti.back().esito != (esito == 1 ? nucleo::VOLO_RIUSCITO : nucleo::VOLO_PERSO)) { std::fputs("esito del volo perduto\n", stderr); return 1; }
        voli.insert(fatti.back().esito);
        continue;
      }
      if (g.schieramento() >= 0) {                     // il convoglio: bene, a caso, male, in tempo reale senza ordini, ritirandosi, con salvataggi in mezzo
        g.disegna(t, p);
        if (g.in_libera()) { preme(g, g.schieramento() == 0 ? 'e' : g.schieramento() == 3 ? '3' : 'p'); if (g.schieramento() == 1) preme(g, '5'); continue; }
        const std::size_t quanti = g.campagna().stato().fronti.size();
        if (g.schieramento() == 0 && dado(8) == 0) { preme(g, 'e'); if (g.schieramento() >= 0 || g.campagna().stato().fronti.size() != quanti) { std::fputs("i carri non si rifiutano\n", stderr); return 1; } continue; }
        const int modo = static_cast<int>(dado(5));    // 0 al meglio, 1 il primo che capita, 2 al peggio, 3 in tempo reale senza parlare, 4 ritirata
        if (g.schieramento() == 0) preme(g, modo == 3 ? '2' : '1');
        else if (g.a_tempo() != (modo == 3)) preme(g, 'r');
        const int meglio = g.fronte()->salvabili();
        bool puro = modo == 0, via = false;
        for (int giri = 0; g.schieramento() == 1; ++giri) {
          if (giri > 400) { std::fputs("battaglia senza fine\n", stderr); return 1; }
          if (modo == 3) for (int k = 0; k < 30; ++k) g.passo();
          else sergente(g, modo == 4 ? 1 : modo);
          if (modo == 4 && giri == 2 && !g.fronte()->stato().esito) { preme(g, 'p'); g.disegna(t, p); preme(g, '7'); via = true; break; }
          if (dado(6) == 0 && !g.fronte()->stato().esito) {
            const auto prima = impronta(*g.fronte());
            if (!g.salva() || !g.carica() || !g.fronte() || impronta(*g.fronte()) != prima) { std::fputs("battaglia salvata diversa\n", stderr); return 1; }
            g.disegna(t, p); preme(g, '1');
          }
          if (modo == 3 && dado(9) == 0) { g.perdi_fuoco(); const auto prima = impronta(*g.fronte()); for (int k = 0; k < 200; ++k) g.passo(); if (impronta(*g.fronte()) != prima) { std::fputs("la pausa non ferma il fronte\n", stderr); return 1; } g.disegna(t, p); if (g.schieramento() == 1 && !g.fronte()->stato().esito) preme(g, '1'); }
          if (modo && dado(6) == 0) { muovi(g, {static_cast<int>(dado(LARGO)), 28 + static_cast<int>(dado(460))}); g.disegna(t, p); clic(g, {static_cast<int>(dado(LARGO)), 28 + static_cast<int>(dado(428))}); }
          if (dado(5) == 0) for (const char k : {'g', 'f', 'l', 'j', 'j', '^', '_'}) { preme(g, k); g.disegna(t, p); }
          for (int k = static_cast<int>(dado(3)) * 30; k > 0; --k) { g.passo(); if (k % 8 == 0) g.disegna(t, p); }
          g.prendi_suoni();
        }
        for (int k = 0; k < 300 && g.schieramento() == 2; ++k) { g.passo(); if (k % 20 == 0) g.disegna(t, p); }
        const int esito = via ? int{nucleo::CONVOGLIO_PERSO} : g.fronte()->stato().esito;
        if (puro && esito != 83 - meglio) { std::fputs("il sergente non salva i carri\n", stderr); return 1; }
        if (!via) { if (g.schieramento() != 3) { std::fputs("il convoglio non passa\n", stderr); return 1; } g.disegna(t, p); preme(g, '1'); }
        const auto& fatti = g.campagna().stato().fronti;
        if (g.schieramento() >= 0 || fatti.size() != quanti + 1 || fatti.back().esito != esito) { std::fputs("esito del convoglio perduto\n", stderr); return 1; }
        convogli.insert(esito);
        continue;
      }
      if (g.rientro() >= 0) {                          // il soccorso: sulla via consigliata, a testa bassa, fermi, in tempo reale, rinunciando, con salvataggi in mezzo
        g.disegna(t, p);
        if (g.in_libera()) { preme(g, g.rientro() == 0 ? 'e' : g.rientro() == 3 ? '3' : 'p'); if (g.rientro() == 1) preme(g, '5'); continue; }
        const auto esito_di = [&] { return g.campagna().stato().brecce.back().esito; };
        if (g.rientro() == 0 && dado(8) == 0) { preme(g, 'e'); if (g.rientro() >= 0 || esito_di()) { std::fputs("il soccorso non si rifiuta\n", stderr); return 1; } continue; }
        const int modo = static_cast<int>(dado(5));    // 0 sulla via, 1 a testa bassa, 2 fermo, 3 in tempo reale, 4 rinuncia
        const bool dallinizio = g.rientro() == 0;
        if (dallinizio) preme(g, modo == 3 ? '2' : '1');
        else if (g.a_tempo() != (modo == 3)) preme(g, 'r');
        bool via = false;
        for (int giri = 0; g.rientro() == 1; ++giri) {
          if (giri > 900) { std::fputs("soccorso senza fine\n", stderr); return 1; }
          rientro(g, modo == 4 || modo == 3 ? static_cast<int>(dado(2)) : modo);
          const bool aperto = !g.soccorso()->stato().esito;
          if (modo == 4 && giri == 5 && aperto) { preme(g, 'p'); g.disegna(t, p); preme(g, '7'); via = true; break; }
          if (dado(15) == 0 && aperto) {
            const auto prima = impronta(*g.soccorso());
            if (!g.salva() || !g.carica() || !g.soccorso() || impronta(*g.soccorso()) != prima) { std::fputs("soccorso salvato diverso\n", stderr); return 1; }
            g.disegna(t, p); preme(g, '1');
          }
          if (modo == 3 && dado(15) == 0 && aperto) { g.perdi_fuoco(); const auto prima = impronta(*g.soccorso()); for (int k = 0; k < 60; ++k) g.passo(); if (impronta(*g.soccorso()) != prima) { std::fputs("la pausa non ferma lo sciame\n", stderr); return 1; } g.disegna(t, p); preme(g, '1'); }
          if (modo && dado(12) == 0) { muovi(g, {static_cast<int>(dado(LARGO)), 28 + static_cast<int>(dado(460))}); g.disegna(t, p); clic(g, {static_cast<int>(dado(LARGO)), 28 + static_cast<int>(dado(428))}); for (int k = 0; k < 40; ++k) g.passo(); }
          if (dado(12) == 0) for (const char k : {'g', 'l', 'j', 'j', 'g'}) { preme(g, k); g.passo(); g.disegna(t, p); }
          for (int k = static_cast<int>(dado(3)) * 3; k > 0; --k) { g.passo(); g.disegna(t, p, .5f); }
          g.prendi_suoni();
        }
        for (int k = 0; k < 300 && g.rientro() == 2; ++k) { g.passo(); if (k % 9 == 0) g.disegna(t, p); }
        const int esito = via ? int{nucleo::SOCCORSO_PERSO} : g.soccorso()->stato().esito;
        if (modo == 0 && dallinizio && esito != nucleo::SOCCORSO_RIUSCITO) { std::fputs("la via non riporta a casa\n", stderr); return 1; }
        if (!via) { if (g.rientro() != 3) { std::fputs("il soccorso non si chiude\n", stderr); return 1; } g.disegna(t, p); preme(g, '1'); }
        if (g.rientro() >= 0 || esito_di() != esito) { std::fputs("esito del soccorso perduto\n", stderr); return 1; }
        ritorni.insert(esito);
        continue;
      }
      if (const auto v = g.campagna().mosse_nettuno(); !v.empty() && !g.in_mira() && dado(4)) { g.apri(v.front()); if (!g.in_nettuno()) { std::fprintf(stderr, "Neptune non si apre: seme %u, giorno %d, ore %d, mira %d, visita %d, notte %d\n", g.campagna().stato().seme, g.campagna().stato().giorno, g.campagna().stato().ora, g.in_mira(), g.in_visita(), g.in_notte()); return 1; } continue; }
      if (g.campagna().soccorso() && dado(2) == 0) { g.apri(nucleo::SOCCORSO_RIUSCITO); if (g.rientro() >= 0) continue; }
      if (g.campagna().convoglio() && dado(4) == 0) { g.apri(nucleo::CONVOGLIO_SALVO); if (g.schieramento() >= 0) continue; }
      if (g.campagna().volo() && dado(4) == 0) { g.apri(nucleo::VOLO_RIUSCITO); if (g.tappa() >= 0) continue; }
      if (g.campagna().incendio() && dado(3) == 0) { g.apri(nucleo::FUOCO_SPENTO); if (g.capitolo() >= 0) continue; }
      if (g.campagna().duello() && dado(3) == 0) { g.apri(nucleo::LAMA_VINTA); if (g.duello()) continue; }
      if (g.campagna().viaggio() && dado(3) == 0) {    // la stessa voce che si apre con un clic
        g.apri(nucleo::ICE_STERZA);
        if (g.sfida()) continue;
      }
      if (const auto* f = g.fuga()) {                  // in ospedale: quasi sempre prudente, ogni tanto a caso
        if (f->stato().esito) { fughe.insert(f->stato().esito); g.disegna(t, p); preme(g, g.in_libera() ? '2' : '1'); continue; }
        const bool libera = g.in_libera();
        if (dado(12) == 0) for (const char k : {'l', 'g', 'p', 'p'}) { preme(g, k); g.disegna(t, p); }
        if (!libera && dado(8) == 0) {
          const auto prima = impronta(*g.fuga());
          if (!g.salva() || !g.carica() || !g.fuga() || impronta(*g.fuga()) != prima) { std::fputs("fuga salvata diversa\n", stderr); return 1; }
        }
        if (dado(60) == 0) { preme(g, 'p'); preme(g, libera ? '4' : '6'); if (g.fuga()) { std::fputs("non si lascia il reparto\n", stderr); return 1; } continue; }
        if (dado(4) == 0) preme(g, "^_<>s"[dado(5)]);
        else if (dado(5) == 0) clic(g, {static_cast<int>(dado(LARGO)), 31 + static_cast<int>(dado(470))});
        else evade(g, i % 2);
        for (int k = 0; k < 5; ++k) g.passo();
        if (g.fuga()) g.disegna(t, p, .5f);
        g.prendi_suoni();
        continue;
      }
      if (g.in_notte()) {                              // Main Street dopo il coprifuoco: i numeri, le frecce, i clic sulle case, il taccuino, un salvataggio a metà
        const auto caso = [&](std::size_t m) { return static_cast<std::size_t>(dado(static_cast<std::uint32_t>(m))); };
        g.passo(); g.disegna(t, p);
        switch (dado(12)) {
          case 0: preme(g, "^_<>"[dado(4)]); g.disegna(t, p); preme(g, '!'); break;
          case 1: { const int cx = static_cast<int>(dado(LARGO)), cy = static_cast<int>(dado(ALTO)); g.muovi(cx, cy); g.disegna(t, p); g.clic(cx, cy); break; }
          case 2: preme(g, 'j'); g.disegna(t, p); preme(g, 'j'); preme(g, 'a'); g.disegna(t, p); preme(g, 'a'); preme(g, 'h'); g.disegna(t, p); preme(g, 'h'); preme(g, 'l'); break;
          case 3: {
            const auto prima = impronta(g.campagna());
            if (!g.salva() || !g.carica() || impronta(g.campagna()) != prima || !g.in_notte()) { std::fputs("notte salvata diversa\n", stderr); return 1; }
            break;
          }
          case 4: preme(g, 's'); break;
          default: if (const int id = serale(g.campagna(), caso); !g.scegli(id)) { std::fprintf(stderr, "passo notturno rifiutato: %d\n", id); return 1; }
        }
        for (int m = static_cast<int>(dado(40)); m > 0; --m) { g.passo(); if (m % 6 == 0) g.disegna(t, p); }
        if (g.in_notte()) { for (const auto& q : g.campagna().stato().notte->righe) notti.insert(q.id < nucleo::A_PIEDI && q.id >= nucleo::IN_AUTO ? 1 : q.id < nucleo::ATTENDI && q.id >= nucleo::A_PIEDI ? 2 : q.id < nucleo::METTI_IN_GUARDIA ? q.id : q.id < nucleo::CUSTODISCI ? 3 : q.id < nucleo::RIVELA ? 4 : 5); ++cieli[static_cast<std::size_t>(g.campagna().cielo(21))]; }
        g.prendi_suoni();
        continue;
      }
      if (g.in_visita()) {                             // a casa di qualcuno: le tre cose, l'oggetto, il ritratto, il menu; e si può salvare a metà
        const int chi = g.campagna().stato().visita->chi, gia = g.campagna().stato().gente[static_cast<std::size_t>(g.campagna().stato().visita->chi)].casa.visite;
        g.passo(); g.disegna(t, p);
        for (int m = 1 + static_cast<int>(dado(7)); m > 0 && g.in_visita(); --m) {
          switch (dado(9)) {
            case 0: preme(g, "ug"[dado(2)]); break;
            case 1: preme(g, "^_<>"[dado(4)]); preme(g, '!'); break;
            case 2: clic(g, {static_cast<int>(dado(LARGO)), 380 + static_cast<int>(dado(150))}); break;
            case 3: { const int cx = static_cast<int>(dado(LARGO)), cy = static_cast<int>(dado(380)); g.muovi(cx, cy); g.disegna(t, p); g.clic(cx, cy); break; }
            case 4: preme(g, 'e'); g.disegna(t, p); preme(g, 'e'); preme(g, 'a'); g.disegna(t, p); preme(g, 'a'); preme(g, 'l'); break;
            case 5: {
              const auto prima = impronta(g.campagna());
              if (!g.salva() || !g.carica() || impronta(g.campagna()) != prima || !g.in_visita()) { std::fputs("visita salvata diversa\n", stderr); return 1; }
              break;
            }
            default: preme(g, static_cast<char>('1' + dado(m > 1 ? 4 : 6)));
          }
          g.passo(); g.disegna(t, p);
        }
        if (!g.in_visita()) {
          const auto& r = g.campagna().stato().gente[static_cast<std::size_t>(chi)];
          serate.insert(gia ? 10 : static_cast<int>(r.casa.viste.size()));
          if (r.fascicolo.aperto != (r.casa.giorno >= 0)) { std::fputs("il fascicolo non corrisponde alla visita\n", stderr); return 1; }
        }
        g.prendi_suoni();
        continue;
      }
      if (g.campagna().in_valle() && !g.in_mira() && dado(3) == 0) {   // in giro per la valle: a tasti, col mouse, seguendo i luoghi che contano o a caso
        const auto fuori = [&] { return !g.campagna().in_valle() || g.in_visita() || g.in_notte() || g.in_mira() || g.sfida() || g.duello() || g.capitolo() >= 0 || g.tappa() >= 0 || g.schieramento() >= 0 || g.rientro() >= 0 || g.in_nettuno(); };
        g.carta_valle();
        for (int k = 2 + static_cast<int>(dado(14)); k > 0 && !fuori(); --k) {
          const std::size_t prima = g.campagna().stato().registro.size();
          for (int chiudi = 0; chiudi < 4 && g.sfogliando(); ++chiudi) g.premi(Tasto::esc);   // un clic a caso può avere aperto le impostazioni
          switch (dado(36)) {
            case 0: preme(g, 'k'); for (int m = 0; m < 9; ++m) g.passo(); g.disegna(t, p); preme(g, static_cast<char>('1' + dado(6))); break;
            case 1: preme(g, 'c'); g.disegna(t, p); preme(g, static_cast<char>('1' + dado(5))); break;
            case 2: preme(g, 'r'); muovi(g, {664 + static_cast<int>(dado(280)), 90 + static_cast<int>(dado(270))}); g.disegna(t, p); preme(g, 'e'); break;
            case 3: for (int m = 0; m < 5; ++m) { preme(g, "^_<>u"[dado(5)]); g.disegna(t, p); } break;
            case 4: case 5: for (int m = 0; m < 3 && !fuori(); ++m) { const int cx = 12 + static_cast<int>(dado(2) ? 250 + dado(120) : dado(640)), cy = 34 + static_cast<int>(dado(2) ? 160 + dado(90) : dado(400)); g.muovi(cx, cy); g.disegna(t, p); g.clic(cx, cy); g.passo(); g.disegna(t, p); } break;
            case 6: preme(g, 's'); break;
            case 7: {
              const auto fatto = impronta(g.campagna());
              if (!g.salva() || !g.carica() || impronta(g.campagna()) != fatto) { std::fputs("giornata nella valle salvata diversa\n", stderr); return 1; }
              break;
            }
            case 16: case 17: case 18: {               // le quattro pagine del paese, coi tasti
              if (g.in_viaggio()) preme(g, 's');
              preme(g, 'p');
              if (!g.in_paese()) { std::fprintf(stderr, "il paese non si apre: seme %u giorno %d fase %d episodi %u valle %d nettuno %d\n", g.campagna().stato().seme, g.campagna().stato().giorno, static_cast<int>(g.campagna().stato().fase), g.campagna().episodi(), g.campagna().in_valle(), g.in_nettuno()); return 1; }
              for (int m = static_cast<int>(dado(8)); m > 0; --m) { preme(g, 'p'); g.disegna(t, p); }
              for (int m = 0; m < 4 && g.in_paese(); ++m) { preme(g, "^_<>ugul"[dado(8)]); g.passo(); g.disegna(t, p); }
              if (dado(3) == 0) { preme(g, "km"[dado(2)]); g.disegna(t, p); }
              break;
            }
            case 19: case 20: case 21: {               // chi è qui: si ascolta, si aiuta, si consegna; e i nastri
              if (g.in_viaggio()) preme(g, 's');
              preme(g, 'p');
              if (dado(3) == 0) preme(g, 'p');
              else if (dado(2)) { preme(g, 'p'); preme(g, 'p'); }
              else for (int m = static_cast<int>(dado(3)); m > 0; --m) preme(g, 'g');
              muovi(g, {static_cast<int>(dado(LARGO)), 31 + static_cast<int>(dado(500))}); g.disegna(t, p);
              preme(g, static_cast<char>('1' + dado(4))); g.disegna(t, p);
              if (dado(4) == 0) { clic(g, {static_cast<int>(dado(LARGO)), static_cast<int>(dado(ALTO))}); g.disegna(t, p); }
              break;
            }
            case 22: case 23: case 24: case 25: case 26: case 27: {      // piste, voci e centralino: si va dove serve e si fa la prima cosa utile
              const auto apri = [&](int quale) { if (g.in_viaggio()) preme(g, 's'); if (!g.in_paese()) preme(g, 'p'); for (int m = 0; m < 9 && g.pagina_paese() != quale; ++m) preme(g, 'p'); g.disegna(t, p); return g.in_paese() && g.pagina_paese() == quale; };
              const int che = static_cast<int>(dado(4));
              if (che == 0) {                          // la pista di uno a caso, e l'indizio sulla carta
                if (!apri(0)) { std::fputs("la gente non si apre\n", stderr); return 1; }
                for (int m = static_cast<int>(dado(9)); m > 0; --m) preme(g, "_>g"[dado(3)]);
                preme(g, 'j'); g.disegna(t, p);
                if (!g.in_paese()) { std::fputs("la pista non si apre dalla scheda\n", stderr); return 1; }
                preme(g, '1'); g.disegna(t, p);
                if (dado(2)) { preme(g, '1'); for (int m = 0; m < 80; ++m) g.passo(); if (g.in_viaggio()) preme(g, 's'); }
              } else if (che == 1 && g.campagna().rogo()) {
                const auto* a = g.campagna().rogo();
                const int posto = nucleo::sale()[static_cast<std::size_t>(a->sala)].luogo;
                if (dado(3) == 0) { apri(4); preme(g, '1'); g.disegna(t, p); }
                if (posto != g.campagna().stato().luogo) g.scegli(nucleo::VAI + posto);
                if (fuori()) break;
                apri(4);
                for (int m = static_cast<int>(dado(3)); m >= 0 && g.sala() < 0 && g.in_paese(); --m) { preme(g, static_cast<char>('1' + dado(3))); g.disegna(t, p); }
              } else {                                 // una voce: si raggiunge chi la racconta o il luogo del fatto, poi si chiede, si verifica, si chiarisce, si trasmette
                if (!apri(3)) { std::fputs("le voci non si aprono\n", stderr); return 1; }
                for (int giri = 0; giri < 8 && !fuori(); ++giri) {
                  if (!apri(3)) break;
                  if (giri == 0) for (int m = static_cast<int>(dado(5)); m > 0; --m) { preme(g, "^_<>"[dado(4)]); g.passo(); g.disegna(t, p); }
                  preme(g, static_cast<char>('1' + dado(giri % 2 ? 1 : 4))); g.disegna(t, p);
                  if (!fuori() && !g.in_paese()) { preme(g, '1'); for (int m = 0; m < 80; ++m) g.passo(); if (g.in_viaggio()) preme(g, 's'); }
                }
                auto v = g.campagna().gesti();         // quello che resta da dire qui, senza cercarlo nella pagina
                std::erase_if(v, [](int id) { return id < nucleo::RISCUOTI || id == nucleo::ESCI; });
                if (!fuori() && !v.empty()) g.scegli(v[dado(static_cast<std::uint32_t>(v.size()))]);
              }
              break;
            }
            case 32: case 33: {                        // un lavoro della valle, meglio se di un tipo mai fatto finora
              auto v = g.campagna().azioni();
              std::erase_if(v, [](int id) { return id < nucleo::LAVORA || id > nucleo::VAI_VIA || id == nucleo::ASPETTA_POCO || id == nucleo::ASPETTA_ORA; });
              auto nuovi = v;
              std::erase_if(nuovi, [&](int id) { return valle.contains(id); });
              const auto& da = nuovi.empty() ? v : nuovi;
              if (!da.empty() && !g.scegli(da[dado(static_cast<std::uint32_t>(da.size()))])) { std::fputs("lavoro della valle rifiutato\n", stderr); return 1; }
              g.passo(); g.disegna(t, p);
              break;
            }
            case 28: case 29: case 30: case 31: {      // inviti, fascicoli e inchieste, da persona curiosa; le due pagine nuove si guardano e si usano
              const auto caso = [&](std::size_t m) { return static_cast<std::size_t>(dado(static_cast<std::uint32_t>(m))); };
              const auto segna = [&](int id) { casi.insert(id >= nucleo::LASCITO ? 20 + id % 10 : id >= nucleo::INCHIESTA ? 10 + id % 10 : id % 10); };
              for (int m = 0; m < 7 && !fuori(); ++m) {
                const int id = serale(g.campagna(), caso);
                const bool carta = id >= nucleo::FASCICOLO;
                if (carta) {                           // questa si fa dalla sua pagina, con il numero o con il mouse
                  const int quale = id >= nucleo::LASCITO ? 8 : id >= nucleo::INCHIESTA ? 6 : 5;
                  if (g.in_viaggio()) preme(g, 's');
                  if (!g.in_paese()) preme(g, 'p');
                  for (int j = 0; j < 9 && g.pagina_paese() != quale; ++j) preme(g, 'p');
                  if (!g.in_paese() || g.pagina_paese() != quale) { std::fputs("prove o inchieste non si aprono\n", stderr); return 1; }
                  for (int j = static_cast<int>(dado(6)); j > 0; --j) { preme(g, "_^<>"[dado(4)]); g.disegna(t, p); }
                  if (dado(2)) { const std::size_t gia = g.campagna().stato().registro.size(); preme(g, '1'); g.passo(); g.disegna(t, p); if (g.campagna().stato().registro.size() != gia) { segna(g.campagna().stato().registro.back()); continue; } }
                }
                if (id < 0 || !g.scegli(id)) { std::fprintf(stderr, "mossa della sera rifiutata: %d\n", id); return 1; }
                if (carta) segna(id);
                if (g.in_viaggio() && dado(2)) preme(g, 's');
                g.passo(); g.disegna(t, p);
              }
              break;
            }
            case 8: for (const char q : {'l', 'j', '_', '_', '^', '_', 'j', 'a', 'm', '>', 'e'}) { preme(g, q); g.disegna(t, p); } break;
            default:                                   // va dove conta qualcosa, e fa qualcosa
              for (int m = static_cast<int>(dado(4)); m >= 0; --m) preme(g, 'g');
              g.disegna(t, p); preme(g, '1');
              for (int m = 0; m < 6; ++m) { g.passo(); g.disegna(t, p, .5f); }
              if (g.in_viaggio()) { if (dado(2)) preme(g, 's'); else for (int m = 0; m < 80; ++m) g.passo(); if (g.in_viaggio()) { std::fputs("il viaggio non finisce\n", stderr); return 1; } }
              if (!fuori()) { g.disegna(t, p); preme(g, static_cast<char>('1' + dado(7))); }
          }
          if (g.campagna().stato().registro.size() < prima) { std::fputs("la valle perde le mosse\n", stderr); return 1; }
          g.prendi_suoni(); g.disegna(t, p);
          if (!fuori()) g.carta_valle();
        }
        for (const auto& e : g.campagna().stato().eventi) if (e.fatto == nucleo::Fatto::valle || e.fatto == nucleo::Fatto::strada || e.fatto == nucleo::Fatto::benzina) valle.insert(e.dati[0] < nucleo::LAVORA ? 500 : e.dati[0] > nucleo::VAI_VIA ? 600 : e.dati[0]); else if (e.fatto == nucleo::Fatto::radio) colonie.insert(e.dati[0]); else if (e.fatto == nucleo::Fatto::ronda) colonie.insert(1000 + e.dati[2]); else if (e.fatto == nucleo::Fatto::colonia) colonie.insert(2000 + e.dati[1]);
          else if (e.fatto == nucleo::Fatto::legame) paese.insert(static_cast<int>(g.campagna().stato().note[static_cast<std::size_t>(e.dati[0])].cosa));
          else if (e.fatto == nucleo::Fatto::nastro) paese.insert(e.dati[1]);
          else if (e.fatto == nucleo::Fatto::scia) paese.insert(1000 + e.dati[1]);
          else if (e.fatto == nucleo::Fatto::vicino) paese.insert(2000);
          else if (e.fatto == nucleo::Fatto::rogo) paese.insert(e.dati[0]);
          else if (e.fatto == nucleo::Fatto::voce) paese.insert(e.dati[0] >= 0 ? 5000 : 5000 + static_cast<int>(g.campagna().stato().gente[static_cast<std::size_t>(e.dati[1])].diario[static_cast<std::size_t>(e.dati[2])].cosa));
          else if (e.fatto == nucleo::Fatto::paese) paese.insert(3000 + static_cast<int>(g.campagna().stato().gente[static_cast<std::size_t>(e.dati[0])].diario[static_cast<std::size_t>(e.dati[1])].cosa));
        if (fuori()) continue;
        if (dado(2)) preme(g, 'm');
      }
      switch (dado(12)) {
        case 0: preme(g, 'm'); break;
        case 1: preme(g, 'j'); break;
        case 2: preme(g, 'l'); break;
        case 3: for (const char k : {'a', 'e', 'e', 'e'}) { preme(g, k); g.disegna(t, p); } break;     // aiuto, scena, menu, scena
        case 4: muovi(g, {static_cast<int>(dado(LARGO)), static_cast<int>(dado(300))}); preme(g, 's'); break;
        case 5: clic(g, {620 + static_cast<int>(dado(300)), 390 + static_cast<int>(dado(110))}); break;
        case 6: {
          const auto prima = impronta(g.campagna());
          if (!g.salva() || !g.carica() || impronta(g.campagna()) != prima) { std::fputs("salvataggio diverso\n", stderr); return 1; }
          break;
        }
        default: preme(g, static_cast<char>('1' + dado(9)));
      }
      g.passo();
      g.disegna(t, p);
      fondi.insert(g.archivio().luogo(g.campagna().stato().luogo).fondo);
      if (g.finito()) { std::fputs("uscita inattesa\n", stderr); return 1; }
    }
    finali.insert(g.campagna().finale());
    for (int k = 0; k < 10; ++k) {                     // il paese si sfoglia anche a partita finita
      preme(g, 'p');
      if (!g.in_paese()) { std::fputs("il paese non si apre alla fine\n", stderr); return 1; }
      for (const char q : {'^', '<', '_', '1', '2'}) { g.disegna(t, p); preme(g, q); }
      if (!g.in_paese()) { std::fputs("a partita finita il paese fa qualcosa\n", stderr); return 1; }
    }
    preme(g, 'e'); g.disegna(t, p);
  }
  // un salvataggio di prima dell'ospedale prosegue senza; lo stesso registro con l'ospedale attivo non è valido, e lascia tutto com'era
  for (const char* testa : {"segnale57 2 57 10", "segnale57 3 57 1 10"}) {
    std::ofstream(file) << testa << " 31 7 7 7 41 7 33 7 7 7\n0\n0\n";
    const auto prima = impronta(g.campagna());
    const bool vecchio = testa[10] == '2', si = g.carica();
    if (si != vecchio || (si && (g.campagna().stato().giorno != 3 || g.campagna().episodi())) || (!si && impronta(g.campagna()) != prima)) { std::fprintf(stderr, "salvataggio vecchio: %s\n", testa); return 1; }
  }
  // la colonia si adatta: chi arriva al sesto giorno con la città intatta trova raid più forti, chi la trova in ginocchio più deboli; una partita di prima no
  const Archivio adatta(dati + "/estratti/risorse.bin");
  int forti = 0, deboli = 0;
  for (std::uint32_t seme = 1; seme <= 400; ++seme) {
    std::array<std::optional<nucleo::Campagna>, 2> due;
    for (const unsigned k : {0u, 1u}) {
      nucleo::Campagna c(adatta.orari(), seme, k ? nucleo::TUTTI : nucleo::TUTTI & ~nucleo::EQUILIBRIO);
      while (c.stato().giorno < 5) {
        if (c.stato().notte) { c.scegli(nucleo::RIENTRA); continue; }
        const auto o = c.scelte();
        const auto si = [&](int id) { return std::find(o.begin(), o.end(), id) != o.end(); };
        c.scegli(si(nucleo::RESTA) ? nucleo::RESTA : seme % 2 && si(nucleo::MIRA) ? nucleo::MIRA : seme % 2 && si(nucleo::RIPARA) ? nucleo::RIPARA : si(nucleo::ASPETTA) ? nucleo::ASPETTA : o.front());
      }
      due[k] = std::move(c);
    }
    const auto &a = due[0]->stato(), &b = due[1]->stato();
    const int salute = b.distretti[0] + b.distretti[1] + b.distretti[2], attesa = salute >= 9 ? 1 : salute <= 4 ? -1 : 0;
    if (a.colonia || a.distretti != b.distretti || b.colonia != attesa) { std::fprintf(stderr, "colonia: seme %u, salute %d, %d\n", seme, salute, b.colonia); return 1; }
    for (std::size_t j = 5; j < 10; ++j) if (b.giorni[j].danno != std::clamp(a.giorni[j].danno + attesa, 1, 3)) { std::fprintf(stderr, "danno: seme %u, giorno %zu\n", seme, j); return 1; }
    forti += attesa > 0; deboli += attesa < 0;
  }
  if (!forti || !deboli) { std::fprintf(stderr, "colonia: %d forti, %d deboli\n", forti, deboli); return 1; }
  // e le partite delle versioni di mezzo, con l'ospedale o anche con Ice, proseguono senza quello che non c'era ancora
  for (const unsigned episodi : {1u, 3u, 7u, 15u, 31u, 63u, 127u, 1023u, 16383u, 131071u, 1048575u, 8388607u, 16777215u}) {
  g.nuova(57);
  while (!g.campagna().viaggio()) {
    auto v = g.campagna().scelte();
    std::erase_if(v, [](int id) { return id >= nucleo::CONVOGLIO_SALVO; });      // allora incendio, volo e convoglio non c'erano
    g.scegli(v.back());
  }
  if (!g.salva()) return 1;
  {
    std::ifstream vecchio(file);
    std::string testo{std::istreambuf_iterator<char>(vecchio), {}};
    testo.replace(testo.find("7 13 57 67108863 "), 17, (episodi < 7 ? "7 3 57 " : episodi < 15 ? "7 4 57 " : episodi < 31 ? "7 5 57 " : episodi < 63 ? "7 6 57 " : episodi < 127 ? "7 7 57 " : episodi < 1023 ? "7 8 57 " : episodi < 16383 ? "7 9 57 " : episodi < 131071 ? "7 10 57 " : episodi < 1048575 ? "7 11 57 " : episodi < 8388607 ? "7 12 57 " : "7 13 57 ") + std::to_string(episodi) + " ");     // ogni versione ha aggiunto una riga
    for (int k = episodi < 7 ? 5 : episodi < 15 ? 4 : episodi < 31 ? 3 : episodi < 63 ? 2 : episodi < 127 ? 1 : 0; k > 0; --k) testo.resize(testo.rfind('\n', testo.size() - 2) + 1);
    std::ofstream(file) << testo;
  }
  if (!g.carica() || g.campagna().episodi() != episodi || g.campagna().viaggio().has_value() != (episodi >= 3) || g.campagna().stato().giorno != 5 || !g.salva() || !g.carica()) { std::fprintf(stderr, "salvataggio di mezzo: episodi %u, letti %d, giorno %d\n", episodi, g.campagna().episodi(), g.campagna().stato().giorno); return 1; }
  if (episodi >= 3) g.scegli(nucleo::ICE_STERZA);
  while (g.campagna().stato().giorno < 7) { if ((episodi < 1023 && g.campagna().in_valle()) || (episodi < 131071 && (g.campagna().rogo() || !g.campagna().stato().notizie.empty())) || (episodi < 1048575 && !g.campagna().stato().ombre.empty()) || (episodi < 16777215 && g.campagna().stato().colonia) || g.campagna().stato().nettuno.via || !g.campagna().mosse_nettuno().empty() || (episodi < 8388607 && (!g.campagna().stato().lasciti.empty() || g.in_visita() || g.in_notte())) || g.campagna().stato().gente.empty() != !(episodi & nucleo::PAESE) || (episodi < 127 && (g.campagna().soccorso() || !g.campagna().stato().brecce.empty())) || (episodi < 63 && g.campagna().convoglio()) || (episodi < 31 && g.campagna().volo()) || (episodi < 15 && g.campagna().incendio()) || (episodi < 7 && g.campagna().duello())) { std::fprintf(stderr, "novità in una partita che non le aveva: episodi %u, giorno %d, colonia %d, lasciti %zu, visita %d, notte %d\n", episodi, g.campagna().stato().giorno, g.campagna().stato().colonia, g.campagna().stato().lasciti.size(), g.in_visita(), g.in_notte()); return 1; } g.scegli(g.campagna().scelte().front()); }
  }
  {                                                    // quello che resta fra una partita e l'altra si ritrova riaprendo
    g.congeda();
    const Gioco h(dati, file);
    if (h.annali().storia.size() != g.annali().storia.size() || h.annali().ottenuti != g.annali().ottenuti || h.annali().prove.size() != g.annali().prove.size() || h.annali().avvii != g.annali().avvii + 1) { std::fputs("gli annali non si ritrovano\n", stderr); return 1; }
    std::fprintf(stderr, "annali: %zu pellicole, %zu prove, %zu obiettivi raggiunti\n", h.annali().storia.size(), h.annali().prove.size(), h.annali().ottenuti.size());
    const auto conti = h.annali().totali(h.campagna(), {});
    std::fputs("misure mai viste:", stderr);
    for (const auto& m : Annali::misure()) if (const auto k = conti.find(m.chiave); k == conti.end() || !k->second) std::fprintf(stderr, " %s", m.chiave);
    std::fputs("\n", stderr);
  }
  std::remove(file.c_str()); std::remove((file + ".album").c_str()); std::remove((file + ".carri").c_str()); std::remove((file + ".firme").c_str()); std::remove((file + ".valle").c_str()); std::remove((file + ".annali").c_str()); std::remove((file + ".ascolto").c_str());
  for (const int k : paese) std::fprintf(stderr, "%d ", k);
  std::fputs("| notti: ", stderr); for (const int k : notti) std::fprintf(stderr, "%d ", k);
  std::fputs("\n", stderr);
  std::printf("%d partite dall'interfaccia, %zu finali, %zu fondali, %zu esiti della discesa, %zu della fuga, %zu della corsa, %zu del duello, %zu dell'incendio, %zu del volo (alla cloche %d su %d), %zu del convoglio, %zu del soccorso, %zu mosse e %zu vicende nella valle, %zu nel paese, %zu stanze, %zu modi di passare la sera, %zu mosse di fascicoli, inchieste e turni su 20, %zu gesti notturni su 10 (sereno %d, vento %d, polvere %d, temporale %d), %zu svolte di Neptune su 6\n", quante, finali.size(), fondi.size(), esiti.size(), fughe.size(), corse.size(), lame.size(), fuochi.size(), voli.size(), cloche[1], cloche[0], convogli.size(), ritorni.size(), valle.size(), colonie.size(), paese.size(), stanze.size(), serate.size(), casi.size(), notti.size(), cieli[0], cieli[1], cieli[2], cieli[3], bob.size());
  return finali.size() >= 5 && esiti.contains(1) && fughe.size() == 3 && corse.size() == 3 && lame.size() == 3 && fuochi.size() == 4 && voli.size() == 2 && convogli.size() == 3 && ritorni.size() == 2 && valle.size() >= 16 && colonie.size() >= 14 && paese.size() >= 34 && stanze.size() == 3 && serate.size() == 4 && casi.size() == 20 && notti.size() == 10 && bob.size() == 6 ? 0 : 1;
}

static int musiche(const std::string& cartella, int secondi) {
  const Archivio a(std::string(SEGNALE_DATI) + "/estratti/risorse.bin");
  for (int b = 0; b < Musica::BRANI; ++b) for (const auto v : {Musica::amiga, Musica::dos}) {
    Musica m(a);
    if (!m.ha(b, v)) continue;
    m.suona(b, v);
    std::vector<std::int16_t> o;
    std::array<float, 1920> q;
    double somma = 0; float massimo = 0;
    for (int i = 0; i < secondi * 50; ++i) { m.genera(q.data(), 960); for (const float x : q) { if (!std::isfinite(x)) { std::fprintf(stderr, "campione non valido\n"); return 1; } somma += static_cast<double>(x) * x; massimo = std::max(massimo, std::abs(x)); o.push_back(static_cast<std::int16_t>(x * 32000)); } }
    const std::string nome = cartella + "/" + Musica::brani()[static_cast<std::size_t>(b)].nome + (v == Musica::dos ? "-dos.wav" : "-amiga.wav");
    std::ofstream f(nome, std::ios::binary);
    const auto u32 = [&](std::uint32_t k) { for (int i = 0; i < 4; ++i) f.put(static_cast<char>(k >> (8 * i))); };
    const auto n = static_cast<std::uint32_t>(o.size() * 2);
    f << "RIFF"; u32(36 + n); f << "WAVEfmt "; u32(16); u32(0x20001); u32(Musica::HZ); u32(Musica::HZ * 4); u32(0x100004); f << "data"; u32(n);
    f.write(reinterpret_cast<const char*>(o.data()), n);
    std::printf("%-34s volume medio %.3f, massimo %.2f\n", nome.substr(cartella.size() + 1).c_str(), std::sqrt(somma / static_cast<double>(o.size())), static_cast<double>(massimo));
  }
  return 0;
}

static int icone(const char* file, int pagina) {
  const Archivio a(std::string(SEGNALE_DATI) + "/estratti/risorse.bin");
  const Medaglie m(std::string(SEGNALE_DATI) + "/obiettivi.tsv", a);
  Tela t; Tavolozza p{};
  std::copy(Medaglie::colori().begin(), Medaglie::colori().end(), p.begin());
  p[255] = 0x282430; t.rettangolo(0, 0, LARGO, ALTO, 255);
  for (std::size_t i = static_cast<std::size_t>(pagina) * 200, k = 0; i < m.elenco().size() && k < 200; ++i, ++k) m.disegna(t, static_cast<int>(k % 20) * 48, static_cast<int>(k / 20) * 53 + 2, i, 1, false, nullptr);
  scrivi(file, t, p);
  return 0;
}

// La prima volta: dischi mancanti, sbagliati, uno alla volta, tutti; e il risultato uguale alle risorse estratte. 77: qui non ci sono i dischi
int ingresso(const std::string& dischi) {
  namespace fs = std::filesystem;
  const std::string dati = SEGNALE_DATI;
  if (!fs::is_directory(dischi)) return 77;
  const fs::path casa = fs::temp_directory_path() / ("segnale57-ingresso-" + std::to_string(getpid()));
  fs::remove_all(casa); fs::create_directories(casa / "vuota");
  const auto byte = [](const fs::path& p) { std::ifstream f(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(f), {}); };
  std::vector<fs::path> zip;
  for (const auto& e : fs::recursive_directory_iterator(dischi)) if (const auto x = e.path().extension().string(); e.is_regular_file() && (x == ".zip" || x == ".adf") && e.file_size() > 100000) zip.push_back(e.path());
  std::sort(zip.begin(), zip.end());
  Tela t; Tavolozza p{};
  int male = 0;
  const auto pretendi = [&](bool v, const char* che) { if (!v) { std::fprintf(stderr, "ingresso: %s\n", che); ++male; } };
  {
    { std::ofstream f(casa / "vuota" / "falso.zip"); f << "PK\3\4 non è uno zip"; }
    { std::ofstream f(casa / "vuota" / "falso.adf", std::ios::binary); f << "DOS" << std::string(901117, 'x'); }
    Ingresso i(dati, casa.string(), true);
    i.disegna(t, p);
    pretendi(!i.guarda((casa / "vuota").string()) && !i.pronto(), "accetta file rovinati");
    int completi = 0;
    for (const auto& z : zip) { completi += i.guarda(z.string()); i.avanza(); i.disegna(t, p); }
    pretendi(completi >= 1 && i.pronto(), "con i tre dischi non è pronto");
    pretendi(i.clic(100, 480) == Ingresso::gioca && i.tasto("Return") == Ingresso::gioca, "il pulsante non fa giocare");
  }
  const fs::path e = casa / "estratti", vere = fs::path(dati) / "estratti";
  pretendi(byte(e / "testi.tsv") == byte(vere / "testi.tsv"), "testi diversi");
  { const Archivio a((e / "risorse.bin").string()), b((vere / "risorse.bin").string()); pretendi(a.immagini().size() == b.immagini().size() && a.suoni().size() == b.suoni().size() && (a.grezzo("brano/map") == nullptr) == (b.grezzo("brano/map") == nullptr), "senza i MIDI mancano altri pezzi"); const Musica m(a); pretendi(m.ha(0, Musica::amiga) && !m.ha(0, Musica::dos), "senza i MIDI la musica Amiga deve restare"); }
  { Ingresso i(dati, casa.string(), false); pretendi(i.guarda(dischi), "la cartella intera non basta"); }
  pretendi(byte(e / "risorse.bin") == byte(vere / "risorse.bin"), "risorse diverse da quelle estratte");
  { std::ofstream f(e / "ricetta.txt"); f << "vecchia\n"; }
  { Ingresso i(dati, casa.string(), true); pretendi(i.da_solo({}), "con una ricetta nuova non ritrova i dischi da solo"); }
  fs::remove_all(casa);
  if (!male) std::puts("ingresso: a posto");
  return male ? 1 : 0;
}

int main(int n, char** v) try {
  if (n == 3 && !std::strcmp(v[1], "--ingresso")) return ingresso(v[2]);
  if (n >= 3 && !std::strcmp(v[1], "--musica")) return musiche(v[2], n > 3 ? std::atoi(v[3]) : 60);
  if (n == 4 && !std::strcmp(v[1], "--icone")) return icone(v[2], std::atoi(v[3]));
  if (n == 2 && !std::strcmp(v[1], "--pagine")) return pagine();
  if (n == 2 && !std::strcmp(v[1], "--opzioni")) return opzioni();
  if (n == 2 && !std::strcmp(v[1], "--mod")) return modifiche();
  if (n == 3 && !std::strcmp(v[1], "--prova")) return prova(std::atoi(v[2]));
  if (n < 4) { std::fputs("uso: foto FILE.bmp SEME TASTI [PASSI] | foto --prova QUANTE\n", stderr); return 2; }
  Tela t;
  Tavolozza p{};
  const char* casa = std::getenv("SEGNALE_CASA");
  Gioco g(SEGNALE_DATI, "", casa ? casa : "");
  g.catalogo().scampato();
  g.nuova(static_cast<std::uint32_t>(std::atoi(v[2])));
  for (const char* k = v[3]; *k; ++k) {
    if (*k == 'N') {                                   // alla scelta finale indagando sempre, poi dentro
      while (g.campagna().stato().fase != nucleo::Fase::finale) g.scegli(g.campagna().scelte().front());
      preme(g, '1');
    } else if (*k == 'O') {                            // si aspetta sempre: una delle prime notti farà danni
      while (g.campagna().stato().giorno < 3) g.scegli(g.campagna().scelte().back());
    } else if (*k == 'B') {
      while (!g.campagna().viaggio() && !g.campagna().scelte().empty()) g.scegli(g.campagna().scelte().back());
      g.apri(nucleo::ICE_STERZA);
    } else if (*k == 'K') {
      while (!g.campagna().duello() && !g.campagna().scelte().empty()) g.scegli(g.campagna().viaggio() ? int{nucleo::ICE_STERZA} : g.campagna().scelte().back());
      g.apri(nucleo::LAMA_VINTA);
    } else if (*k == 't') {                            // fino al prossimo giorno di Neptune, e lo apre
      while (g.campagna().mosse_nettuno().empty() && !g.campagna().scelte().empty() && g.campagna().stato().giorno < 8) { const auto o = g.campagna().scelte(); g.scegli(std::find(o.begin(), o.end(), int{nucleo::ASPETTA}) != o.end() ? int{nucleo::ASPETTA} : g.campagna().ricoverato() ? int{nucleo::RESTA} : o.front()); }
      if (const auto o = g.campagna().mosse_nettuno(); !o.empty()) g.apri(o.front());
    } else if (*k == 'Q') {
      while (!g.campagna().incendio() && !g.campagna().scelte().empty()) g.scegli(g.campagna().scelte().back());
      g.apri(nucleo::FUOCO_SPENTO);
    } else if (*k == 'Y') {
      while (!g.campagna().volo() && !g.campagna().scelte().empty()) g.scegli(g.campagna().scelte().back());
      g.apri(nucleo::VOLO_RIUSCITO);
    } else if (*k == 'b' || *k == 'q') {               // al prossimo incendio di quartiere; q anche sul posto
      const auto& c = g.campagna();
      while (c.stato().fase != nucleo::Fase::conclusa && (!c.rogo() || !c.in_valle())) { const auto o = c.scelte(); if (o.empty() || !g.scegli(std::find(o.begin(), o.end(), int{nucleo::ASPETTA}) != o.end() ? int{nucleo::ASPETTA} : o.front())) break; }
      if (*k == 'q' && c.rogo()) if (const int l = nucleo::sale()[static_cast<std::size_t>(c.rogo()->sala)].luogo; l != c.stato().luogo && g.scegli(nucleo::VAI + l)) { for (int i = 0; i < 400 && g.in_viaggio(); ++i) g.passo(); }
    } else if (std::strchr("vwoxdniyzV", *k)) {          // una partita da persona socievole, fino al momento cercato (vedi in cima)
      const auto& c = g.campagna();
      const auto& s = c.stato();
      static std::uint32_t caso = 7;
      const auto dado = [&](std::size_t m) { caso = caso * 1664525u + 1013904223u; return static_cast<std::size_t>(caso >> 16) % m; };
      const std::size_t casi = s.ombre.size();
      for (int m = 0; m < 4000 && s.fase != nucleo::Fase::conclusa; ++m) {
        if (*k == 'v' && s.visita) break;
        if (*k == 'n' && s.notte) break;
        if (*k == 'V' && s.visita && s.gente[static_cast<std::size_t>(s.visita->chi)].casa.visite) break;
        if (*k == 'z' && s.notte && std::any_of(s.notte->convegni.begin(), s.notte->convegni.end(), [](const nucleo::Convegno& q) { return q.ascoltato && !q.scelta; })) break;
        if (c.in_valle() && std::any_of(s.lasciti.begin(), s.lasciti.end(), [&](const nucleo::Lascito& f) { return *k == 'y' ? f.stato == nucleo::Lascito::disperso : *k == 'i' && f.stato == nucleo::Lascito::morto && f.preso >= 0 && !f.fine; })) break;
        if (c.in_valle() && ((*k == 'o' && s.ombre.size() > casi) || (*k == 'w' && std::any_of(s.gente.begin(), s.gente.end(), [](const nucleo::Abitante& r) { return r.fascicolo.preso && r.fascicolo.risolto && !r.fascicolo.chiuso; })) || (*k == 'd' && std::any_of(s.ombre.begin(), s.ombre.end(), [](const nucleo::Ombra& f) { return f.registro_da && f.copia_da && !f.chiusa; })))) break;
        const int id = serale(c, dado);
        if (id < 0 || !g.scegli(id)) { std::fprintf(stderr, "mossa rifiutata: %d\n", id); break; }
        if (*k == 'x') break;
      }
      for (int m = 0; m < 400 && g.in_viaggio(); ++m) g.passo();
    } else if (*k == 'M') {                            // un turno che passa
      if (g.campagna().scelte().empty()) continue;
      g.scegli(g.campagna().stato().fase == nucleo::Fase::giornata && !g.campagna().filo_aperto() && !g.campagna().interruzione() && !g.campagna().ricoverato() ? int{nucleo::ASPETTA} : g.campagna().scelte().front());
    } else if (*k == '$') g.vetrina(true);
    else if (*k == '~') { std::array<float, 1920> q; for (int i = 0; i < 75; ++i) { g.passo(); g.musica().genera(q.data(), 960); g.musica().genera(q.data(), 960); } }      // tre secondi di musica
    else if (*k == '(') {                              // (n; la notifica di un obiettivo
      char* q = nullptr;
      g.annuncia(static_cast<std::size_t>(std::strtol(k + 1, &q, 10))); k = q;
    } else if (*k == '%') {                            // %n; apre la pagina di quell'abitante
      char* q = nullptr;
      g.apri_abitante(static_cast<int>(std::strtol(k + 1, &q, 10))); k = q;
    } else if (*k == '#') {                            // #id; una mossa della valle, col suo numero
      char* q = nullptr;
      const int id = static_cast<int>(std::strtol(k + 1, &q, 10));
      if (id == nucleo::ROGO_SPENTO ? !g.apri_rogo() : !g.scegli(id)) std::fprintf(stderr, "mossa rifiutata: %s\n", k);
      k = q;
    } else if (*k == '@') {                            // @x,y; un clic
      char* q = nullptr;
      const long cx = std::strtol(k + 1, &q, 10), cy = std::strtol(q + 1, &q, 10);
      g.muovi(static_cast<int>(cx), static_cast<int>(cy)); g.disegna(t, p); g.clic(static_cast<int>(cx), static_cast<int>(cy)); k = q;
    } else if (*k == 'E') {
      while (!g.campagna().convoglio() && !g.campagna().scelte().empty()) g.scegli(g.campagna().scelte().back());
      g.apri(nucleo::CONVOGLIO_SALVO);
    } else if (*k == 'R') {
      while (!g.campagna().soccorso() && !g.campagna().scelte().empty()) g.scegli(g.campagna().scelte().back());
      g.apri(nucleo::SOCCORSO_RIUSCITO);
    } else if (*k == 'U') { rientro(g, 0); for (int i = 0; i < 6 && g.rientro() == 1; ++i) g.passo(); }
    else if (*k == 'F') { sergente(g, 0); for (int i = 0; i < 60 && g.schieramento() == 1; ++i) g.passo(); }
    else if (*k == 'T') settore(g);
    else if (*k == 'I') for (int i = 0; i < 25; ++i) barra(g);
    else if (*k == 'A') pompiere(g, true);
    else if (*k == 'C' || *k == 'G') { if (g.duello() && *k == 'C') scambio(g, true); else for (int i = 0; i < 71 + Arena::DURATA; ++i) g.passo(); }
    else if (*k == 'D' || *k == 'S') for (int i = 0; i < 25; ++i) guida(g, *k == 'D' ? 190 : 40);
    else if (*k == 'Z') { evade(g, true); for (int i = 0; i < 9; ++i) g.passo(); }
    else if (*k == 'X') for (int i = 0; i < 9; ++i) g.passo();
    else if (*k == 'V' || *k == 'W') for (int i = 0; i < 25; ++i) { pilota(g, *k == 'W'); g.passo(); }
    else preme(g, *k);
  }
  for (int i = n > 4 ? std::atoi(v[4]) : 60; i > 0; --i) g.passo();
  g.disegna(t, p);
  scrivi(v[1], t, p);
} catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; }
