// La sfida con Ice vista da Gioco: partenza, sterzo, radio, telemetria, ritorno alla campagna. La serie libera non tocca la campagna.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "app/gioco.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::string n(long v) { return std::to_string(v); }
std::string decimi(double v) { char b[24]; std::snprintf(b, sizeof b, "%d,%d", static_cast<int>(v), static_cast<int>(v * 10) % 10); return b; }
constexpr int AVVIO = 45;                                        // tre battiti prima di partire
constexpr int MX = 208, MW = 544, MY = 398;                      // la scala della posizione
}  // namespace

std::vector<int> Gioco::passate() const {
  if (libera_) return serie_;
  std::vector<int> v;
  for (const Duello& d : c_.stato().duelli) v.push_back(d.esito - HAI_CEDUTO + 2);
  return v;
}

void Gioco::entra_sfida(bool libera, int giro) {
  if (!libera && !c_.viaggio()) return;
  if (libera && giro == 0) { serie_.clear(); ++libere_; }
  libera_ = libera;
  sfida_.emplace(libera ? (c_.stato().seme * 1664525u + static_cast<std::uint32_t>(libere_) * 977u) % 1000000u : c_.stato().seme, libera ? giro : std::min(Sfida::SFIDE - 1, static_cast<int>(c_.stato().duelli.size())));
  strada_.riparti(*sfida_);
  tenuti_.clear();
  conto_ = -1; colpo_ = sterzo_ = 0; freno_ = false;
  pausa_ = false; scelta_ = 0; vista_ = Vista::scena;
  suoni_.push_back("suono/elbell");
}

void Gioco::lascia_sfida() {
  const int esito = sfida_->stato().esito;
  sfida_.reset();
  tenuti_.clear();
  pausa_ = false; scelta_ = 0;
  if (!std::exchange(libera_, false) && esito) scegli(ICE_STERZA + esito - 1);
}

void Gioco::parti_sfida() { conto_ = AVVIO; tenuti_.clear(); colpo_ = 0; suoni_.push_back("suono/tick"); }

// Ice si ricorda com'è andata le altre volte
std::string Gioco::voce_ice() const {
  const auto p = passate();
  const auto vinte = std::count(p.begin(), p.end(), 1);
  const Corsa& s = sfida_->stato();
  const double q = static_cast<double>(s.tempo) / s.limite;
  if (s.esito == 1) return T("«Eddie! Il volante! Il vol...»", "“Eddie! The wheel! The whe...”");
  if (s.esito == 2) return T("«Coccodè, Doc! Coccodè!»", "“Cluck cluck, Doc! Cluck cluck!”");
  if (s.esito == 3) return T("La radio fischia e non dice più niente.", "The radio squeals, then nothing.");
  if (conto_ == 0 && q > .3 && q < .62) {
    if (vinte >= 2) return T("«Nick dice di sterzare. Nick può scendere.»", "“Nick says swerve. Nick can get out and walk.”");
    static constexpr std::array<std::array<const char*, 2>, 3> V{{{"«Hai le mani sudate, Doc? Io no.»", "“Sweaty palms, Doc? Not me.”"}, {"«Quel camion lo pagano a rate, vero?»", "“Still paying off that truck, right?”"}, {"«Eddie, alza la musica.»", "“Eddie, turn the music up.”"}}};
    return V[static_cast<std::size_t>(s.giro % 3)][t_.italiano ? 0 : 1];
  }
  if (conto_ == 0 && q >= .62) return sfida_->in_fascia() ? T("«Ehi. Ehi! Quello non si sposta!»", "“Hey. Hey! He’s not moving over!”") : T("«Lo vedi, Nick? Sta già scappando.»", "“See that, Nick? He’s already running.”");
  if (p.empty()) return T("«Sei ancora lì, Doc?» Un’auto azzurra spunta dalla polvere. Viene verso di te.", "“Still there, Doc?” A blue car breaks through the dust, heading straight for you.");
  if (vinte >= 3) return T("«Al drive-in non mi salutano più. Oggi la chiudiamo, Doc.»", "“Nobody waves at me at the drive-in anymore. We settle this today, Doc.”");
  if (p.back() == 1) return T("«L’altra volta mi è scappato il volante. Oggi l’ho saldato.»", "“Last time the wheel slipped. Today it’s welded on.”");
  if (p.back() == 2) return T("«Guarda chi si vede, Frenino! Nick scommette dieci dollari che freni ancora.»", "“Look who’s here, Brakes! Nick has ten bucks says you’ll do it again.”");
  return T("«Eddie ha rifatto quella fiancata in una notte. Me la paghi, Doc.»", "“Eddie rebuilt that fender overnight. You owe me, Doc.”");
}

std::vector<Gioco::Voce> Gioco::voci_sfida() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f) { v.push_back({std::move(s), "", std::move(f), CREMA}); };
  const Corsa& s = sfida_->stato();
  if (s.esito) {
    if (!libera_) { metti(s.esito == 3 ? T("Apri gli occhi", "Open your eyes") : T("Torna alla campagna", "Return to campaign"), [this] { lascia_sfida(); }); return v; }
    if (s.esito == 1 && s.giro + 1 < Sfida::SFIDE) metti(T("Sfida successiva", "Next duel"), [this] { entra_sfida(true, sfida_->stato().giro + 1); });
    else if (s.esito == 1) metti(T("Nuova serie", "New series"), [this] { entra_sfida(true, 0); });
    else metti(T("Riprova", "Retry"), [this] { entra_sfida(true, std::max(0, sfida_->stato().giro)); });
    metti(T("Torna al gioco", "Back to the game"), [this] { lascia_sfida(); });
    return v;
  }
  if (conto_ < 0) {
    metti(T("Accetta: {Invio} o {Spazio}", "Accept: {Enter} or {Space}"), [this] { parti_sfida(); });
    metti(T("Non oggi", "Not today"), [this] { lascia_sfida(); });
    return v;
  }
  metti(T("Riprendi", "Resume"), [this] { pausa_ = false; });
  metti(T("Impostazioni", "Settings"), [this] { apri_impostazioni(); });
  metti("Italiano / English", [this] { opzione(Impostazioni::lingua, t_.italiano); });
  return v;
}

void Gioco::premi_sfida(Tasto k) {
  const bool finita = sfida_->stato().dopo >= Sfida::CODA - 2;
  if (pausa_ || conto_ < 0 || finita) {
    if (pausa_ && (k == Tasto::esc || k == Tasto::pausa)) { pausa_ = false; return; }
    if (conto_ < 0 && k == Tasto::esc) { lascia_sfida(); return; }
    const auto v = voci_sfida();
    const int m = static_cast<int>(v.size());
    scelta_ = std::clamp(scelta_, 0, m - 1);
    if (k == Tasto::giu) scelta_ = (scelta_ + 1) % m;
    if (k == Tasto::su) scelta_ = (scelta_ + m - 1) % m;
    const int i = k == Tasto::invio || (k == Tasto::spazio && conto_ < 0) ? scelta_ : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
    if (i >= 0 && i < m) { const auto f = v[static_cast<std::size_t>(i)].fai; f(); }
    return;
  }
  switch (k) {
    case Tasto::sinistra: colpo_ = -1; break;
    case Tasto::destra: colpo_ = 1; break;
    case Tasto::spazio: if (conto_ == 0 && sfida_->puo_frenare()) freno_ = true; break;
    case Tasto::esc: case Tasto::pausa: if (!sfida_->stato().esito) { pausa_ = true; scelta_ = 0; tenuti_.clear(); sterzo_ = 0; } break;
    default: break;
  }
}

void Gioco::rilascia() { sterzo_ = 0; segue_ = false; }

int Gioco::giri_motore() const {
  if (foglio_ != Foglio::nessuno) return 0;
  if (!tragitto_.via.empty() && vista_ == Vista::mappa) return 52 + std::min(26, tragitto_.passo * 2);
  if (!sfida_ || pausa_ || conto_ < 0 || sfida_->stato().esito) return 0;
  const double q = static_cast<double>(sfida_->stato().tempo) / sfida_->stato().limite;
  return static_cast<int>(47 + q * 41 + std::fmod(q * 3, 1) * 14 + std::sin(sfida_->stato().tempo * .52) * 1.3);
}

void Gioco::passo_sfida() {
  if (pausa_ || conto_ < 0 || sfida_->stato().dopo >= Sfida::CODA - 2) return;
  if (conto_ > 0) { if (--conto_ % 15 == 0) suoni_.push_back(conto_ ? "suono/tick" : "suono/skid"); return; }
  int d = sterzo_;
  if (!tenuti_.empty()) d = tenuti_.back() == 1 ? 1 : tenuti_.back() == 3 ? -1 : d;
  if (!d) d = colpo_;
  colpo_ = 0;
  const int prima = sfida_->stato().esito;
  sfida_->passo(d, freno_);
  strada_.passo(*sfida_);
  const Corsa& s = sfida_->stato();
  if (!prima && s.esito) {
    suoni_.push_back(s.esito == 3 ? "suono/carcrash" : "suono/skid");
    tenuti_.clear(); sterzo_ = 0; scelta_ = 0;
    if (libera_) serie_.push_back(s.esito);
  }
}

void Gioco::disegna_sfida(Tela& t, Tavolozza& p, float frazione) {
  const Corsa& s = sfida_->stato();
  const bool tempesta = !libera_ && c_.stato().turno().tempesta, finita = s.dopo >= Sfida::CODA - 2;
  strada_.disegna(t, *sfida_, pausa_ || conto_ != 0 ? 1 : frazione, tempesta);
  strada_.colori(p, *sfida_, tempesta);
  // in alto
  t.rettangolo(0, 0, LARGO, 28, NOTTE); t.rettangolo(0, 28, LARGO, 1, AMBRA);
  int x = medio_.scrivi(t, 12, 6, T("Polvere e cromo", "Dust and Chrome"), AMBRA) + 20;
  x = medio_.scrivi(t, x, 6, T("Sfida ", "Duel ") + n(s.giro + 1) + "/" + n(Sfida::SFIDE), CREMA) + 20;
  const auto passati = passate();
  for (int i = 0; i < static_cast<int>(passati.size()) && i < 24; ++i) t.rettangolo(x + i * 12, 9, 9, 11, passati[static_cast<std::size_t>(i)] == 1 ? VERDE : passati[static_cast<std::size_t>(i)] == 2 ? AMBRA : ROSSO);
  if (libera_) medio_.a_destra(t, LARGO - 12, 6, T("Serie libera", "Free series"), SPENTO);
  else if (const auto v = c_.viaggio()) medio_.a_destra(t, LARGO - 12, 6, luogo(v->da) + " → " + luogo(v->a), SPENTO);

  // la scala: dove sei, dove devi essere, da che parte tira il vento
  const auto [lo, hi] = sfida_->fascia();
  const auto px = [&](double v) { return MX + static_cast<int>(v * (MW - 1) / 363); };
  const bool dentro = sfida_->in_fascia();
  if (!s.esito) {
    t.rettangolo(MX - 3, MY - 3, MW + 6, 28, BUIO); t.cornice(MX - 3, MY - 3, MW + 6, 28, dentro ? VERDE : ROSSO);
    t.rettangolo(MX, MY, MW, 22, TASTO);
    t.rettangolo(px(lo), MY, px(hi) - px(lo), 22, VERDE);
    for (int k = px(lo) + 2; k < px(hi) - 2; k += 2) for (int j = 2 + (k / 2 & 1) * 2; j < 20; j += 4) t.pixel(k, MY + j, BUIO);
    t.rettangolo(px(190), MY, 1, 22, BUIO);
    const auto& tr = sfida_->telemetria().traccia;                    // la scia degli ultimi istanti
    for (std::size_t k = tr.size() > 24 ? tr.size() - 24 : 0; k < tr.size(); ++k) t.rettangolo(px(tr[k]), MY + 19, 2, 2, BIANCO);
    const int ago = px(s.x);
    t.rettangolo(ago - 4, MY - 6, 9, 34, BUIO); t.rettangolo(ago - 2, MY - 4, 5, 30, BIANCO);
    const double w = sfida_->vento();
    const int lungo = std::min(60, static_cast<int>(std::abs(w) * 70));
    for (int k = 0; k < lungo; k += 6) for (int j = -3; j <= 3; ++j) t.rettangolo(480 + (w > 0 ? k - std::abs(j) : -k + std::abs(j)), MY - 12 + j, 2, 1, ACQUA);
    const std::string stato = dentro ? T("IN LINEA", "IN LINE") : s.x <= lo ? T("STERZA A DESTRA →", "STEER RIGHT →") : T("← STERZA A SINISTRA", "← STEER LEFT");
    const int sw = medio_.misura(stato) + 16;
    t.rettangolo(480 - sw / 2, MY - 40, sw, 20, NOTTE);
    medio_.al_centro(t, 480, MY - 38, stato, dentro ? VERDE : ROSSO);
    const auto tasto = [&](int bx, int w2, std::string nome, bool vivo, Colore c, std::function<void()> f) { bottone(t, bx, MY - 4, w2, 30, {std::move(nome), "", std::move(f), vivo ? c : static_cast<Colore>(BORDO)}, -1, false); };
    tasto(146, 52, "  ←", true, sterzo_ < 0 ? AMBRA : CREMA, [this] { sterzo_ = colpo_ = -1; });
    tasto(762, 52, "  →", true, sterzo_ > 0 ? AMBRA : CREMA, [this] { sterzo_ = colpo_ = 1; });
    tasto(824, 124, T("{Spazio} Frena", "{Space} Brake"), sfida_->puo_frenare(), ROSSO, [this] { premi_sfida(Tasto::spazio); });
    if (conto_ >= 0) {
      t.rettangolo(12, MY - 4, 124, 30, NOTTE); t.cornice(12, MY - 4, 124, 30, BORDO);
      medio_.al_centro(t, 74, MY + 3, decimi((s.limite - s.tempo) / 25.) + " s", s.limite - s.tempo < 75 ? ROSSO : AMBRA);
    }
  }
  // l'autoradio, nel cruscotto
  t.rettangolo(512, 446, 436, 84, BUIO); t.cornice(512, 446, 436, 84, BORDO);
  piccolo_.scrivi(t, 522, 450, "KBUG 57", conto_ > 0 || s.tempo / 12 % 2 ? AMBRA : SPENTO);
  for (int k = 0; k < 30; ++k) { const int h = 2 + (s.tempo * 7 + k * k * 3 + k * 11) % 10; t.rettangolo(600 + k * 11, 462 - h, 7, h, k < 20 ? VERDE : AMBRA); }
  medio_.paragrafo(t, 522, 470, 418, voce_ice(), ACQUA, 3);
  if (conto_ > 0) {
    const std::string q = n((conto_ + 14) / 15);
    t.rettangolo(448, 226, 64, 48, NOTTE); t.cornice(448, 226, 64, 48, AMBRA);
    grande_.al_centro(t, 480, 238, q, BIANCO);
  }
  if (!pausa_ && conto_ >= 0 && !finita) return;

  zone_.clear();
  const auto v = voci_sfida();
  const int W = 620, X = (LARGO - W) / 2, H = (finita ? 252 : pausa_ ? 84 : 136) + static_cast<int>(v.size()) * 36, Y = 40;
  t.rettangolo(X, Y, W, H, NOTTE); t.cornice(X, Y, W, H, AMBRA);
  if (!finita) {
    grande_.scrivi(t, X + 20, Y + 12, pausa_ ? T("Pausa", "Paused") : T("La sfida di Ice", "Ice’s challenge"), AMBRA);
    int y = Y + 44;
    if (pausa_) y = medio_.paragrafo(t, X + 20, y, W - 40, T("{Frecce} sterzano, {Spazio} frena.", "{Arrows} steer, {Space} brakes."), CREMA) + 6;
    else y = medio_.paragrafo(t, X + 20, y, W - 40, T("Quando le auto si incontrano devi essere nella fascia verde: allora sterza lui. Fuori dalla fascia è uno schianto. Il vento spinge e l’auto scivola: piccoli tocchi, in anticipo. Puoi frenare finché Ice è lontano.", "When the cars meet you must be in the green band: then he swerves. Outside it, you crash. The wind pushes and the truck slides: tap early and lightly. You can brake while Ice is still far."), CREMA) + 6;
    scelta_ = std::clamp(scelta_, 0, static_cast<int>(v.size()) - 1);
    for (int i = 0; i < static_cast<int>(v.size()); ++i) bottone(t, X + 20, y + i * 36, W - 40, 30, v[static_cast<std::size_t>(i)], i, true);
    return;
  }
  const Telemetria& q = sfida_->telemetria();
  grande_.scrivi(t, X + 20, Y + 12, s.esito == 1 ? T("Ice ha sterzato", "Ice swerved") : s.esito == 2 ? T("Hai ceduto", "You yielded") : T("Impatto", "Collision"), s.esito == 1 ? VERDE : s.esito == 2 ? AMBRA : ROSSO);
  medio_.paragrafo(t, X + 20, Y + 40, W - 40, s.esito == 3 ? std::string(T("Un lampo bianco. Poi una voce fra le sirene. «Avvisate Judy. Sta arrivando un altro paziente.»", "A white flash. Then a voice through the sirens. “Tell Judy we have another patient coming in.”")) : this->x(s.esito == 1 ? "sfida.sterza" : "sfida.frena"), CREMA, 4);
  // il tracciato: il tempo va da sinistra a destra, la fascia verde è quella giusta
  const int GX = X + 20, GY = Y + 114, GW = W - 40, GH = 70;
  t.rettangolo(GX, GY, GW, GH, BUIO);
  const auto gy = [&](double val) { return GY + static_cast<int>(val * (GH - 1) / 363); };
  t.rettangolo(GX, gy(lo), GW, gy(hi) - gy(lo), TASTO_VIVO);
  t.rettangolo(GX, gy(lo), GW, 1, VERDE); t.rettangolo(GX, gy(hi), GW, 1, VERDE);
  int prima = -1;
  for (int k = 0; k < static_cast<int>(q.traccia.size()); ++k) {
    const double val = q.traccia[static_cast<std::size_t>(k)];
    const int cx = GX + k * (GW - 1) / s.limite, cy = gy(val), a = prima < 0 ? cy : std::min(prima, cy), b = prima < 0 ? cy : std::max(prima, cy);
    t.rettangolo(cx, a, 2, b - a + 2, val > lo && val < hi ? BIANCO : ROSSO);
    prima = cy;
  }
  t.cornice(GX, GY, GW, GH, BORDO);
  const int quanti = std::max(1, static_cast<int>(q.traccia.size()));
  const std::array<std::pair<const char*, std::string>, 4> dati{{{T("In linea", "In line"), n(q.in_fascia * 100 / quanti) + "%"}, {T("Controsterzi", "Counter-steers"), n(q.correzioni)},
      {T("Scivolata massima", "Top slide"), decimi(q.spinta_max)}, {T("Margine all’arrivo", "Final margin"), s.esito == 2 ? "—" : (sfida_->margine() < 0 ? "−" : "") + decimi(std::abs(sfida_->margine()))}}};
  for (std::size_t i = 0; i < 4; ++i) {
    const int cx = GX + static_cast<int>(i % 2) * 300, cy = GY + GH + 10 + static_cast<int>(i / 2) * 20;
    medio_.scrivi(t, cx, cy, dati[i].first, SPENTO); medio_.a_destra(t, cx + 270, cy, dati[i].second, CREMA);
  }
  scelta_ = std::clamp(scelta_, 0, static_cast<int>(v.size()) - 1);
  for (int i = 0; i < static_cast<int>(v.size()); ++i) bottone(t, GX, GY + GH + 58 + i * 36, GW, 30, v[static_cast<std::size_t>(i)], i, true);
}
