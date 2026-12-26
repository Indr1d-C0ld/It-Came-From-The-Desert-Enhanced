// Le impostazioni e le mod viste da Gioco: le pagine, i tasti riassegnabili, il salvataggio automatico, il passaggio da un gioco all'altro quando cambiano le mod.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>

#include "app/gioco.hpp"

using namespace grafica;
using I = Impostazioni;

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
std::string n(long v) { return std::to_string(v); }
}  // namespace

// ---- Valori --------------------------------------------------------------------------------------------------------

int Gioco::opzione(I::V v) const {
  if (v >= I::generale && v <= I::ambiente) return ascolto_.volumi[u(v - I::generale)];
  return v == I::versione ? ascolto_.versione : v == I::quando ? ascolto_.modo : imp_.di(v);
}

void Gioco::opzione(I::V v, int x) {
  if (I::del_suono(v)) {                                         // vivono con la pagina della musica
    const auto& r = I::riga(v);
    x = std::clamp(x, r.da, r.a);
    if (v <= I::ambiente) ascolto_.volumi[u(v - I::generale)] = x; else (v == I::versione ? ascolto_.versione : ascolto_.modo) = x;
    silenzio_ = 0;
    if (v == I::generale || v == I::effetti) suoni_.push_back("suono/click");
    scrivi_ascolto();
    return;
  }
  imp_.metti(v, x);
  if (v == I::lingua) t_.italiano = imp_.di(v) == 0;
  if (!base_.empty()) if (std::ofstream f(base_ + ".impostazioni"); f) f << imp_.scrivi();
}

bool Gioco::a_orologio() const {
  if (pausa_) return false;
  return nido_ || (sfida_ && conto_ >= 0) || (duello_ && ritmo_ > 0) || (capitolo_ == 2 && tempo_reale_) || (tappa_ == 1 && cloche_) || (schiera_ == 1 && a_tempo_) || (rientro_ == 1 && a_tempo_);
}

void Gioco::aggiorna_sigle() {
  const bool pad = imp_.di(I::sigle) == 0 ? col_pad_ : imp_.di(I::sigle) == 2;
  auto ora = std::tuple{pad, t_.italiano, imp_.tasti};
  if (sigle_di_ == ora) return;
  sigle_di_ = std::move(ora);
  imposta_sigle(imp_.tasti.sigle(pad, t_.italiano));
}

// ---- Salvataggio automatico ----------------------------------------------------------------------------------------

void Gioco::salva_da_solo() {
  if (file_.empty() || libera_) return;
  const auto& s = c_.stato();
  const std::pair ora{s.giorno, s.registro.size()};
  if (!salvato_ || s.registro.empty()) { salvato_ = ora; return; }
  if (*salvato_ == ora) return;
  const int m = imp_.di(I::da_solo);
  if (m == 2 || (m == 1 && salvato_->first != ora.first)) salva_in(file_ + ".auto");
  salvato_ = ora;
}

bool Gioco::riprendi_automatico() {
  if (file_.empty() || !carica_da(file_ + ".auto")) return false;
  salvato_.reset();
  return true;
}

// ---- Tasti veri ----------------------------------------------------------------------------------------------------

void Gioco::tasto_fisico(const std::string& nome, bool pad, bool giu) {
  Tasto k = imp_.tasti.quale(nome, pad);
  if (foglio_ != Foglio::nessuno && !pad) {                      // qui le frecce valgono sempre, comunque si siano assegnati i tasti
    if (nome == "Up") k = Tasto::su;
    if (nome == "Down") k = Tasto::giu;
    if (nome == "Left") k = Tasto::sinistra;
    if (nome == "Right") k = Tasto::destra;
  }
  if (!giu) { tieni(k, false); return; }
  col_pad_ = pad;
  segna_tasto(false);
  if (foglio_ == Foglio::regole) {
    if (ascolta_) { ascolta(nome, pad); return; }
    if (!pad && (nome == "Delete" || nome == "Backspace")) {
      const auto v = linee();
      if (const Riga_ q = v[u(regola_voce_)]; q.che == Riga_::tasto) {
        imp_.tasti.togli(u(q.i), regola_pagina_ == I::gamepad ? Comandi::pad : regola_colonna_ ? Comandi::secondo : Comandi::primo);
        opzione(I::intero, imp_.di(I::intero));                  // solo per scrivere il file
        return;
      }
    }
  }
  premi(k);
  tieni(k, true);
}

void Gioco::ascolta(const std::string& nome, bool pad) {
  const bool vuole_pad = regola_pagina_ == I::gamepad;
  if (!pad && nome == "Escape") { ascolta_ = false; return; }
  if (pad != vuole_pad) { avvisa(vuole_pad ? T("Qui serve un tasto del gamepad. Esc per lasciar stare", "A gamepad button is needed here. Esc to leave it") : T("Qui serve un tasto della tastiera", "A keyboard key is needed here")); return; }
  if (Comandi::riservato(nome, pad)) { ascolta_ = !pad; avvisa(Comandi::detto(nome, pad, t_.italiano) + T(" è riservato: vale sempre per i menu", " is reserved: it always works in menus")); return; }
  const Riga_ q = linee()[u(regola_voce_)];
  ascolta_ = false;
  const auto& a = Comandi::azioni();
  const std::size_t chi = imp_.tasti.metti(u(q.i), vuole_pad ? Comandi::pad : regola_colonna_ ? Comandi::secondo : Comandi::primo, nome);
  const std::string che = Comandi::detto(nome, pad, t_.italiano) + " → " + T(a[u(q.i)].it, a[u(q.i)].en);
  avvisa(chi < Comandi::AZIONI ? che + T(". Prima era: ", ". It used to be: ") + T(a[chi].it, a[chi].en) : che);
  opzione(I::intero, imp_.di(I::intero));
}

// ---- Aprire e chiudere ---------------------------------------------------------------------------------------------

void Gioco::apri_impostazioni(int pagina) {
  foglio_ = Foglio::regole; regola_pagina_ = pagina; regola_voce_ = regola_colonna_ = 0; ascolta_ = false;
  tenuti_.clear(); sterzo_ = 0;
  suoni_.push_back("suono/click");
}

void Gioco::apri_mod() {
  foglio_ = Foglio::mod; sicuro_ = guida_mod_ = false; regola_pagina_ = 0;
  mod_voce_ = std::clamp(mod_voce_, 0, std::max(0, static_cast<int>(mod_.mod().size()) - 1));
  tenuti_.clear(); sterzo_ = 0;
  suoni_.push_back("suono/click");
}

void Gioco::apri_studio(int genere) {
  foglio_ = Foglio::studio; genere_ = genere; pezzo_ = 0; dentro_ = false;
  for (std::size_t i = 0; i < pezzi_.size(); ++i) if (pezzi_[i].empty()) pezzi_[i] = mod_.nomi(static_cast<Catalogo::Genere>(i));
  if (const auto& m = mod_.mod(); !m.empty() && !m[u(mod_voce_)].compresa) mia_ = m[u(mod_voce_)].id;
}

void Gioco::chiudi_foglio() {
  ascolta_ = sicuro_ = false;
  if (foglio_ == Foglio::studio) {
    disco_ = -1;
    apri_mod();
    if (copiato_ && !in_minigioco()) rinasci({"Le copie sono in " + mia_, "The copies are in " + mia_}, mia_);
    return;
  }
  foglio_ = Foglio::nessuno; regola_pagina_ = 0;
}

void Gioco::premi_foglio(Tasto k) {
  if (foglio_ == Foglio::regole) premi_regole(k);
  else if (foglio_ == Foglio::mod) premi_mod(k);
  else premi_studio(k);
}

// ---- La pagina delle impostazioni ----------------------------------------------------------------------------------

std::vector<Gioco::Riga_> Gioco::linee() const {
  std::vector<Riga_> v;
  for (const auto& r : I::righe()) if (r.pagina == regola_pagina_) v.push_back({Riga_::voce, r.v});
  if (regola_pagina_ == I::tastiera || regola_pagina_ == I::gamepad) for (int i = 0; i < static_cast<int>(Comandi::AZIONI); ++i) v.push_back({Riga_::tasto, i});
  v.push_back({Riga_::pagina, 0}); v.push_back({Riga_::tutto, 0});
  return v;
}

void Gioco::riporta(int pagina) {
  for (const auto& r : I::righe()) if (!r.azione && (pagina < 0 || r.pagina == pagina)) opzione(r.v, r.serie);
  if (pagina < 0 || pagina == I::tastiera) { imp_.tasti.serie(Comandi::primo); imp_.tasti.serie(Comandi::secondo); }
  if (pagina < 0 || pagina == I::gamepad) imp_.tasti.serie(Comandi::pad);
  opzione(I::intero, imp_.di(I::intero));
  avvisa(pagina < 0 ? T("Tutto com’era all’inizio", "Everything is back to its defaults") : T("Pagina com’era all’inizio", "This page is back to its defaults"));
}

void Gioco::cambia_linea(int d) {
  const auto v = linee();
  const Riga_ q = v[u(regola_voce_)];
  if (q.che == Riga_::voce) {
    const auto& r = I::righe()[u(q.i)];
    if (r.azione) return;
    int x = opzione(r.v) + d * r.passo;
    if (!r.scelte.empty()) x = x > r.a ? r.da : x < r.da ? r.a : x;                                   // le parole girano in tondo, i numeri si fermano
    opzione(r.v, x);
  } else if (q.che == Riga_::tasto && regola_pagina_ == I::tastiera) regola_colonna_ = d > 0;
}

void Gioco::esegui_linea() {
  const Riga_ q = linee()[u(regola_voce_)];
  if (q.che == Riga_::tasto) ascolta_ = true;
  else if (q.che == Riga_::pagina) riporta(regola_pagina_);
  else if (q.che == Riga_::tutto) { if (sicuro_) riporta(-1); else avvisa(T("Ancora una volta per riportare tutto com’era, tasti compresi", "Once more to restore everything, keys included")); sicuro_ = !sicuro_; }
  else if (I::righe()[u(q.i)].azione) { if (riprendi_automatico()) { foglio_ = Foglio::nessuno; avvisa(T("Ripreso il salvataggio automatico", "Autosave loaded")); } else avvisa(T("Non c’è ancora un salvataggio automatico", "There is no autosave yet")); }
  else cambia_linea(1);
}

void Gioco::premi_regole(Tasto k) {
  if (ascolta_) { if (k == Tasto::esc) ascolta_ = false; return; }
  const int m = static_cast<int>(linee().size());
  if (k != Tasto::invio && k != Tasto::spazio) sicuro_ = false;
  const auto pagina = [&](int p) { regola_pagina_ = (p + I::PAGINE) % I::PAGINE; regola_voce_ = regola_colonna_ = 0; suoni_.push_back("suono/click"); };
  if (k >= Tasto::n1 && k <= Tasto::n6) { pagina(static_cast<int>(k) - static_cast<int>(Tasto::n1)); return; }
  switch (k) {
    case Tasto::esc: case Tasto::impostazioni: chiudi_foglio(); return;
    case Tasto::mod: apri_mod(); return;
    case Tasto::mappa: case Tasto::guida: pagina(regola_pagina_ + 1); return;
    case Tasto::taccuino: pagina(regola_pagina_ - 1); return;
    case Tasto::su: regola_voce_ = (regola_voce_ + m - 1) % m; return;
    case Tasto::giu: regola_voce_ = (regola_voce_ + 1) % m; return;
    case Tasto::sinistra: cambia_linea(-1); return;
    case Tasto::destra: cambia_linea(1); return;
    case Tasto::invio: case Tasto::spazio: esegui_linea(); return;
    default: return;
  }
}

void Gioco::vista_regole(Tela& t) {
  titolo(t, T("Impostazioni", "Settings"));
  zone_.back().fai = [this] { chiudi_foglio(); };
  for (int i = 0; i < I::PAGINE; ++i) {
    const int x0 = 16 + i * 155;
    const bool viva = i == regola_pagina_;
    t.rettangolo(x0, 50, 151, 24, viva ? TASTO_VIVO : TASTO); t.cornice(x0, 50, 151, 24, viva ? AMBRA : BORDO);
    medio_.scrivi(t, x0 + 10, 54, T(I::pagine()[u(i)][0], I::pagine()[u(i)][1]), viva ? BIANCO : CREMA);
    piccolo_.a_destra(t, x0 + 143, 55, n(i + 1), SPENTO);
    zone_.push_back({x0, 50, 151, 24, [this, i] { regola_pagina_ = i; regola_voce_ = regola_colonna_ = 0; ascolta_ = false; }, -1});
  }
  const auto v = linee();
  const int m = static_cast<int>(v.size());
  regola_voce_ = std::clamp(regola_voce_, 0, m - 1);
  const bool doppia = m > 16;
  const int mezza = (m + 1) / 2, W = doppia ? 460 : 928, H = 24, PASSO = 26;
  std::string spiega;
  for (int i = 0; i < m; ++i) {
    const Riga_ q = v[u(i)];
    const int x0 = doppia && i >= mezza ? 484 : 16, y0 = 82 + (doppia ? i % mezza : i) * PASSO;
    const bool viva = i == regola_voce_;
    t.rettangolo(x0, y0, W, H, viva ? TASTO_VIVO : TASTO); t.cornice(x0, y0, W, H, viva ? AMBRA : BORDO);
    const Colore c = viva ? BIANCO : CREMA;
    const auto scegli_riga = [this, i] { regola_voce_ = i; if (!ascolta_) sicuro_ = false; };
    if (q.che == Riga_::pagina || q.che == Riga_::tutto) {
      const bool sola = q.che == Riga_::pagina;
      medio_.scrivi(t, x0 + 10, y0 + 4, sola ? T("Riporta questa pagina com’era", "Restore this page") : sicuro_ && viva ? T("Sicuro? Ancora una volta", "Sure? Once more") : T("Riporta tutto com’era", "Restore everything"), viva ? BIANCO : AMBRA);
      if (viva) spiega = sola ? T("I valori di partenza, solo per questa pagina.", "Default values, for this page only.") : T("I valori di partenza per tutte le pagine, tasti compresi. Le partite e gli annali non c’entrano.", "Default values for every page, keys included. Saves and records are not affected.");
      zone_.push_back({x0, y0, W, H, [this, i] { regola_voce_ = i; esegui_linea(); }, i});
      continue;
    }
    if (q.che == Riga_::tasto) {
      const auto& a = Comandi::azioni()[u(q.i)];
      medio_.scrivi(t, x0 + 10, y0 + 4, T(a.it, a.en), c);
      const bool pad = regola_pagina_ == I::gamepad;
      if (viva) spiega = std::string(T(a.dove, a.where)) + " " + (pad ? T("{Invio}: assegna. A, B, levetta e grilletto destri sono fissi.", "{Enter}: assign. A, B, right stick and right trigger are fixed.") : T("{Invio}: assegna; Canc: toglie; destra e sinistra: primo o secondo tasto. Esc, Invio e i numeri sono fissi.", "{Enter}: assign; Del: clear; left and right: first or second key. Esc, Enter and the digits are fixed."));
      zone_.push_back({x0, y0, W, H, scegli_riga, i});
      for (int k = 0; k < (pad ? 1 : 2); ++k) {
        const int w = 104, x1 = x0 + W - 4 - w * ((pad ? 1 : 2) - k);
        const bool qui = viva && (pad || k == regola_colonna_);
        const auto col = pad ? Comandi::pad : k ? Comandi::secondo : Comandi::primo;
        t.rettangolo(x1, y0 + 3, w - 4, H - 6, qui ? NOTTE : BUIO); t.cornice(x1, y0 + 3, w - 4, H - 6, qui ? AMBRA : BORDO);
        const std::string s = qui && ascolta_ ? (battito_ / 8 % 2 ? "…" : T("premi", "press")) : Comandi::detto(imp_.tasti.di(u(q.i), col), pad, t_.italiano);
        const bool cambiato = imp_.tasti.di(u(q.i), col) != a.serie[u(col)];
        medio_.scrivi(t, x1 + (w - 4 - medio_.misura(s)) / 2, y0 + 4, s, qui && ascolta_ ? AMBRA : cambiato ? ACQUA : CREMA);
        zone_.push_back({x1, y0, w - 4, H, [this, i, k, pad] { regola_voce_ = i; if (!pad) regola_colonna_ = k; ascolta_ = true; }, i});
      }
      continue;
    }
    const auto& r = I::righe()[u(q.i)];
    medio_.scrivi(t, x0 + 10, y0 + 4, T(r.nome[0], r.nome[1]), c);
    if (viva) spiega = T(r.spiega[0], r.spiega[1]);
    if (r.azione) { zone_.push_back({x0, y0, W, H, [this, i] { regola_voce_ = i; esegui_linea(); }, i}); continue; }
    const int x = opzione(r.v), xv = x0 + (doppia ? 210 : 440), wv = W - (doppia ? 210 : 440) - 10;
    if (x != r.serie) t.rettangolo(x0 + 3, y0 + 9, 3, 6, ACQUA);  // diversa da com'era
    zone_.push_back({x0, y0, W, H, scegli_riga, i});
    for (const int d : {-1, 1}) {
      const int xf = d < 0 ? xv : xv + wv - 22;
      const bool si = !r.scelte.empty() || (d < 0 ? x > r.da : x < r.a);
      medio_.scrivi(t, xf + 7, y0 + 4, d < 0 ? "<" : ">", !si ? BORDO : viva ? AMBRA : SPENTO);
      zone_.push_back({xf, y0, 22, H, [this, i, d] { regola_voce_ = i; cambia_linea(d); }, i});
    }
    const std::string s = I::valore(r, x, t_.italiano);
    if (r.scelte.empty()) {
      const int xb = xv + 30, wb = wv - 118;
      t.rettangolo(xb, y0 + 9, wb, 6, BUIO);
      t.rettangolo(xb, y0 + 9, wb * (x - r.da) / (r.a - r.da), 6, viva ? AMBRA : ACQUA);
      t.rettangolo(xb + wb * (r.serie - r.da) / (r.a - r.da), y0 + 6, 1, 12, SPENTO);                 // dove stava
      medio_.a_destra(t, xv + wv - 30, y0 + 4, s, c);
      zone_.push_back({xb - 4, y0, wb + 8, H, [this, i, xb, wb] {
        regola_voce_ = i;
        const auto& g = I::righe()[u(linee()[u(i)].i)];
        opzione(g.v, g.da + (std::clamp(mx_ - xb, 0, wb) * (g.a - g.da) + wb * g.passo / 2) / wb / g.passo * g.passo);
      }, i});
    } else {
      medio_.scrivi(t, xv + (wv - medio_.misura(s)) / 2, y0 + 4, s, viva ? BIANCO : x != r.serie ? ACQUA : CREMA);
      zone_.push_back({xv + 22, y0, wv - 44, H, [this, i] { regola_voce_ = i; cambia_linea(1); }, i});
    }
  }
  t.rettangolo(0, 484, LARGO, 1, BORDO);
  piccolo_.paragrafo(t, 16, 490, 928, spiega, CREMA, 2);
  piccolo_.scrivi(t, 16, 523, T("{Frecce} scegli e cambia · {Invio} conferma · 1–6 o {J}/{G} pagina · {F8} mod · {Esc} chiudi", "{Arrows} choose and change · {Enter} confirm · 1–6 or {J}/{G} page · {F8} mods · {Esc} close"), SPENTO);
}

// ---- Mod -----------------------------------------------------------------------------------------------------------

void Gioco::rinasci(Mod::Due avviso, std::string mod) {
  if (in_minigioco()) { avvisa(T("Prima finisci la prova: le mod cambiano il gioco da capo", "Finish this challenge first: mods rebuild the whole game")); return; }
  notizia_mod_ = std::move(avviso); mod_dopo_ = std::move(mod); rinasce_ = true;
}

Gioco::Eredita Gioco::lascia() {
  salva_in(file_.empty() ? "" : file_ + ".ripresa");
  scrivi_annali();
  return {mod_.regole_attive(), mod_dopo_, "", notizia_mod_};
}

void Gioco::eredita(const Eredita& e) {
  annali_.avvii = std::max(0L, static_cast<long>(annali_.avvii) - 1);                // non è un avvio nuovo
  const std::string r = file_.empty() ? "" : file_ + ".ripresa";
  std::error_code x;
  const bool c = !r.empty() && std::filesystem::exists(r, x);
  if (c) { carica_da(r); std::filesystem::remove(r, x); } else riprendi_automatico();
  salvato_.reset();
  foglio_ = Foglio::mod;
  mod_voce_ = std::max(0, mod_.trova(e.mod));
  avvisa(e.regole != mod_.regole_attive() ? std::string(T(e.avviso[0].c_str(), e.avviso[1].c_str())) + T(". Con altre regole si gioca una partita a parte", ". Different rules use a separate game") : T(e.avviso[0].c_str(), e.avviso[1].c_str()));
}

void Gioco::lasciato_cadere(const std::string& percorso) {
  if (in_minigioco()) { rinasci({}, ""); return; }
  std::string id = std::filesystem::path(percorso).stem().string();
  const Mod::Due d = mod_.installa(percorso);
  if (const auto c = d[0].find(' '); d[0].starts_with("Installata ") || d[0].starts_with("Aggiornata ")) { id = d[0].substr(c + 1, d[0].find(':') - c - 1); rinasci(d, id); }
  else avvisa(T(d[0].c_str(), d[1].c_str()));
}

std::string Gioco::mia_mod() const {
  if (!mia_.empty()) return mia_;
  for (auto i = mod_.mod().rbegin(); i != mod_.mod().rend(); ++i) if (!i->compresa) return i->id;
  return "";
}

void Gioco::mossa_mod(int q) {
  const auto& m = mod_.mod();
  const auto di = [&](const Mod::Due& d) { avvisa(T(d[0].c_str(), d[1].c_str())); };
  const bool c = !m.empty();
  const auto i = u(std::clamp(mod_voce_, 0, std::max(0, static_cast<int>(m.size()) - 1)));
  if (q != 6) sicuro_ = false;
  if (in_minigioco() && q != 2 && q != 5 && q != 7) { rinasci({}, ""); return; }
  switch (q) {
    case 0: if (c) { const bool guasta = !m[i].accesa && !m[i].errori.empty(); const std::string id = m[i].id; const auto d = mod_.accendi(i); if (guasta) di(d); else rinasci(d, id); } break;
    case 1: case 8: if (c) {
      const std::string id = m[i].id;
      const bool viva = m[i].attiva;
      if (!mod_.sposta(i, q == 1 ? -1 : 1)) break;
      mod_voce_ += q == 1 ? -1 : 1;
      if (viva) rinasci({q == 1 ? "Spostata più in alto: vince meno" : "Spostata più in basso: vince di più", q == 1 ? "Moved up: it wins less" : "Moved down: it wins more"}, id);
    } break;
    case 2: apri_studio(genere_); break;
    case 3: { const std::string id = mod_.crea(); if (id.empty()) di({"Qui non si può scrivere", "Can’t write here"}); else rinasci({"Creata " + id + ": adesso si studia il gioco e si copiano i pezzi", "Created " + id + ": now study the game and copy its parts"}, id); } break;
    case 4: if (c) di(mod_.esporta(i)); break;
    case 5: if (mod_.scrivibile()) { std::error_code e; std::filesystem::create_directories(mod_.casa() + "/mod", e); da_aprire_ = c && !m[i].compresa ? m[i].cartella : mod_.casa() + "/mod"; di({"Cartella: " + da_aprire_, "Folder: " + da_aprire_}); } break;
    case 6: if (c) { if (!sicuro_ && !m[i].compresa) { sicuro_ = true; di({"Ancora una volta per metterla nel cestino", "Once more to move it to the bin"}); break; } sicuro_ = false; const bool sua = !m[i].compresa; const auto d = mod_.cestina(i); if (sua) rinasci(d, ""); else di(d); } break;
    case 7: guida_mod_ = !guida_mod_; break;
    case 9: rinasci({"Rilette dal disco", "Read again from disk"}, c ? m[i].id : ""); break;
    default: break;
  }
}

void Gioco::premi_mod(Tasto k) {
  const int m = static_cast<int>(mod_.mod().size());
  if (guida_mod_ && (k == Tasto::esc || k == Tasto::invio)) { guida_mod_ = false; return; }
  switch (k) {
    case Tasto::esc: case Tasto::mod: chiudi_foglio(); return;
    case Tasto::impostazioni: apri_impostazioni(); return;
    case Tasto::su: if (m) mod_voce_ = (mod_voce_ + m - 1) % m; sicuro_ = false; return;
    case Tasto::giu: if (m) mod_voce_ = (mod_voce_ + 1) % m; sicuro_ = false; return;
    case Tasto::invio: case Tasto::spazio: mossa_mod(0); return;
    case Tasto::sinistra: mossa_mod(1); return;
    case Tasto::destra: mossa_mod(8); return;
    case Tasto::guida: mossa_mod(2); return;
    case Tasto::usa: mossa_mod(3); return;
    case Tasto::segnale: mossa_mod(4); return;
    case Tasto::taccuino: mossa_mod(5); return;
    case Tasto::getto: mossa_mod(6); return;
    case Tasto::aiuto: mossa_mod(7); return;
    case Tasto::carica: mossa_mod(9); return;
    default: return;
  }
}

void Gioco::vista_mod(Tela& t) {
  titolo(t, T("Mod", "Mods"));
  zone_.back().fai = [this] { chiudi_foglio(); };
  const auto& m = mod_.mod();
  const int quante = static_cast<int>(m.size());
  constexpr int X = 16, W = 380, D = 412, DW = 532, H = 26, POSTI = 14;
  piccolo_.scrivi(t, X, 50, T("La più in basso vince sulle altre", "The lowest one wins over the others"), SPENTO);
  piccolo_.a_destra(t, X + W, 50, n(mod_.attive()) + T(" in gioco", " in use"), mod_.attive() ? VERDE : SPENTO);
  const int cima = std::clamp(mod_voce_ - POSTI / 2, 0, std::max(0, quante - POSTI));
  for (int i = cima; i < std::min(quante, cima + POSTI); ++i) {
    const Mod& q = m[u(i)];
    const int y = 70 + (i - cima) * H;
    const bool viva = i == mod_voce_;
    t.rettangolo(X, y, W, H - 2, viva ? TASTO_VIVO : TASTO); t.cornice(X, y, W, H - 2, viva ? AMBRA : BORDO);
    t.rettangolo(X + 8, y + 6, 12, 12, BUIO); t.cornice(X + 8, y + 6, 12, 12, SPENTO);
    if (q.accesa) t.rettangolo(X + 11, y + 9, 6, 6, q.attiva ? VERDE : ROSSO);
    medio_.scrivi(t, X + 28, y + 4, T(q.nome[0].c_str(), q.nome[1].c_str()), viva ? BIANCO : q.errori.empty() ? CREMA : ROSSO);
    piccolo_.a_destra(t, X + W - 8, y + 5, !q.errori.empty() ? T("da correggere", "needs fixing") : q.compresa ? T("compresa", "bundled") : T("tua", "yours"), q.errori.empty() ? SPENTO : ROSSO);
    zone_.push_back({X, y, W, H - 2, [this, i] { if (mod_voce_ == i) mossa_mod(0); else { mod_voce_ = i; sicuro_ = false; } }, i});
  }
  t.rettangolo(D, 50, DW, 386, BUIO); t.cornice(D, 50, DW, 386, BORDO);
  int y = 60;
  if (guida_mod_ || !quante) {
    medio_.scrivi(t, D + 12, y, T("Come si fa una mod", "How to make a mod"), AMBRA); y += 24;
    std::string s = guide_[Catalogo::GENERI][t_.italiano ? 0 : 1];
    for (std::size_t a = 0; a < s.size();) { const auto b = std::min(s.find('|', a), s.size()); y = piccolo_.paragrafo(t, D + 12, y, DW - 24, s.substr(a, b - a), CREMA, 8) + 7; a = b + 1; }
  } else {
    const Mod& q = m[u(mod_voce_)];
    medio_.scrivi(t, D + 12, y, T(q.nome[0].c_str(), q.nome[1].c_str()), AMBRA);
    piccolo_.a_destra(t, D + DW - 12, y + 1, q.versione, SPENTO);
    piccolo_.scrivi(t, D + 12, y + 20, q.id + (q.autore.empty() ? "" : T(" · di ", " · by ") + q.autore) + " · " + n(static_cast<long>(q.file)) + " file" + (t_.italiano || q.file == 1 ? "" : "s"), SPENTO);
    y = piccolo_.paragrafo(t, D + 12, y + 42, DW - 24, T(q.descrizione[0].c_str(), q.descrizione[1].c_str()), CREMA, 6) + 8;
    const std::array<std::size_t, Catalogo::GENERI> quanto{q.testi.size(), q.immagini.size(), q.suoni.size(), q.brani.size(), q.obiettivi.empty() ? 0 : std::max<std::size_t>(1, u(q.quanti_obiettivi)), q.tinte.size(), q.orari.size() + (q.strade ? 1u : 0u), q.caratteri.size()};
    std::string s;
    for (std::size_t g = 0; g < quanto.size(); ++g) if (quanto[g]) s += (s.empty() ? "" : " · ") + std::string(T(Catalogo::generi()[g][1], Catalogo::generi()[g][2])) + " " + n(static_cast<long>(quanto[g]));
    if (!s.empty()) y = piccolo_.paragrafo(t, D + 12, y, DW - 24, s, ACQUA, 3) + 4;
    if (q.regole()) y = piccolo_.paragrafo(t, D + 12, y, DW - 24, T("Cambia le regole: accesa, la partita e gli annali sono a parte.", "It changes the rules: while on, the game and its records are kept separate."), VIOLA, 3) + 4;
    if (!q.richiede.empty()) { std::string r; for (const auto& k : q.richiede) r += (r.empty() ? "" : ", ") + k; y = piccolo_.paragrafo(t, D + 12, y, DW - 24, T("Ha bisogno di: ", "Needs: ") + r, SPENTO, 2) + 4; }
    if (q.accesa && !q.attiva && q.errori.empty()) y = piccolo_.paragrafo(t, D + 12, y, DW - 24, !mod_.prudenza().empty() ? T("Ferma per prudenza: l’ultima volta il gioco si è interrotto. {F9} per riprovare.", "Held back: the game stopped last time. {F9} to try again.") : T("Non è in gioco: ", "Not in use: ") + std::string(T(q.perche[0].c_str(), q.perche[1].c_str())), ROSSO, 3) + 4;
    const auto elenca = [&](const std::vector<std::string>& v, Colore c) { for (std::size_t k = 0; k < v.size() && y < 410; ++k) y = piccolo_.paragrafo(t, D + 12, y, DW - 24, k == 6 && v.size() > 7 ? "… " + n(static_cast<long>(v.size() - k)) : v[k], c, 2) + 2, k = k == 6 ? v.size() : k; };
    std::vector<std::string> e, a;
    for (const auto& d : q.errori) e.push_back(d[t_.italiano ? 0 : 1]);
    for (const auto& d : q.avvisi) a.push_back(d[t_.italiano ? 0 : 1]);
    elenca(e, ROSSO); elenca(a, AMBRA);
    if (q.attiva) if (const auto c = mod_.coperte(u(mod_voce_)); !c.empty()) { if (y < 400) { piccolo_.scrivi(t, D + 12, y, T("Coperte da una più in basso:", "Covered by a lower one:"), SPENTO); y += 16; } elenca(c, SPENTO); }
  }
  struct Comando { int q; const char *it, *en; };
  const bool ce = quante > 0, accesa = ce && m[u(mod_voce_)].accesa;
  const std::array<Comando, 10> v{{{0, accesa ? "{Invio} Spegni" : "{Invio} Accendi", accesa ? "{Enter} Turn off" : "{Enter} Turn on"}, {1, "{←} Più in alto", "{←} Move up"}, {8, "{→} Più in basso", "{→} Move down"}, {2, "{G} Studia il gioco", "{G} Study the game"}, {3, "{E} Nuova mod", "{E} New mod"},
      {4, "{R} Esporta", "{R} Export"}, {5, "{J} Apri la cartella", "{J} Open folder"}, {6, sicuro_ ? "{F} Sicuro?" : "{F} Nel cestino", sicuro_ ? "{F} Sure?" : "{F} To the bin"}, {9, "{F9} Rileggi", "{F9} Reload"}, {7, "{F1} Come si fa", "{F1} How to"}}};
  for (std::size_t i = 0; i < v.size(); ++i) {
    const int x0 = 16 + static_cast<int>(i % 5) * 186, y0 = 446 + static_cast<int>(i / 5) * 30;
    const int q = v[i].q;
    bottone(t, x0, y0, 182, 26, {T(v[i].it, v[i].en), "", [this, q] { mossa_mod(q); }, q == 6 ? ROSSO : CREMA}, -1, false);
  }
  piccolo_.scrivi(t, 16, 514, T("Per installarne una basta trascinarne qui sopra la cartella o il pacco .segnale57", "To install one, drop its folder or .segnale57 package onto this window"), SPENTO);
}

// ---- Studia il gioco -----------------------------------------------------------------------------------------------

void Gioco::copia_studio() {
  if (!mod_.scrivibile()) { avvisa(T("Qui non si può scrivere", "Can’t write here")); return; }
  mia_ = mia_mod();
  if (mia_.empty()) mia_ = mod_.crea();
  if (mia_.empty() || pezzi_[u(genere_)].empty()) return;
  const auto d = mod_.copia(mia_, static_cast<Catalogo::Genere>(genere_), pezzi_[u(genere_)][u(pezzo_)]);
  copiato_ = copiato_ || d[0].starts_with("Copiato");
  avvisa(T(d[0].c_str(), d[1].c_str()));
}

void Gioco::premi_studio(Tasto k) {
  const auto& v = pezzi_[u(genere_)];
  const int m = static_cast<int>(v.size());
  const auto gira = [&](int d) {
    if (dentro_) pezzo_ = std::clamp(pezzo_ + d, 0, std::max(0, m - 1));
    else { genere_ = (genere_ + d + Catalogo::GENERI) % Catalogo::GENERI; pezzo_ = 0; }
    disco_ = -1;
  };
  switch (k) {
    case Tasto::esc: if (dentro_) dentro_ = false; else chiudi_foglio(); return;
    case Tasto::su: gira(-1); return;
    case Tasto::giu: gira(1); return;
    case Tasto::sinistra: if (dentro_ && pezzo_ >= altezza_elenco()) gira(-altezza_elenco()); else dentro_ = false; return;
    case Tasto::destra: if (dentro_) gira(altezza_elenco()); else dentro_ = true; return;
    case Tasto::invio: if (dentro_) copia_studio(); else dentro_ = true; return;
    case Tasto::spazio:
      if (genere_ == Catalogo::suoni && m) suoni_.push_back(a_.suoni().find("suono/" + v[u(pezzo_)])->first);
      if (genere_ == Catalogo::musica && m) disco_ = disco_ >= 0 ? -1 : Musica::numero(v[u(pezzo_)]);
      return;
    case Tasto::mod: chiudi_foglio(); return;
    default: return;
  }
}

void Gioco::anteprima_studio(Tela& t, Tavolozza& p, const std::string& nome, int x, int y, int w) {
  constexpr int H = 262;
  t.rettangolo(x, y, w, H, BUIO); t.cornice(x, y, w, H, BORDO);
  const int ix = x + 10, iw = w - 20;
  switch (genere_) {
    case Catalogo::testi: {
      int q = y + 8;
      for (auto i = t_.tutti().lower_bound(nome + "."); i != t_.tutti().end() && i->first.starts_with(nome + ".") && q < y + H - 40; ++i) { piccolo_.scrivi(t, ix, q, i->first, AMBRA); q = piccolo_.paragrafo(t, ix, q + 14, iw, i->second[t_.italiano ? 0 : 1], CREMA, 2) + 4; }
    } break;
    case Catalogo::immagini: {
      const Immagine& i = a_.immagine(nome);
      for (std::size_t c = 0; c < 224; ++c) p[c] = c * 3 + 2 < i.colori.size() ? static_cast<std::uint32_t>(i.colori[c * 3] << 16 | i.colori[c * 3 + 1] << 8 | i.colori[c * 3 + 2]) : static_cast<std::uint32_t>(std::min<std::size_t>(255, c * 8)) * 0x10101u;
      const int hh = H - 34, k = std::max(1, std::min(iw / std::max(1, i.w), hh / std::max(1, i.h))), d = std::max(1, std::max((i.w + iw - 1) / iw, (i.h + hh - 1) / hh));
      const int lw = d > 1 ? i.w / d : i.w * k, lh = d > 1 ? i.h / d : i.h * k, x0 = x + (w - lw) / 2, y0 = y + 6 + (hh - lh) / 2;
      for (int b = 0; b < lh; ++b) for (int a = 0; a < lw; ++a) {
        const int v = i.px[u(d > 1 ? b * d : b / k) * u(i.w) + u(d > 1 ? a * d : a / k)];
        t.pixel(x0 + a, y0 + b, v == i.chiave ? static_cast<Colore>((a / 6 + b / 6) & 1 ? TASTO : NOTTE) : static_cast<Colore>(std::min(v, 223)));
      }
      piccolo_.scrivi(t, ix, y + H - 20, n(i.w) + " × " + n(i.h) + " · " + (i.colori.empty() ? T("colori della scena", "scene colors") : n(static_cast<long>(i.colori.size() / 3)) + T(" colori", " colors")) + (i.chiave >= 0 ? T(" · trasparente il ", " · transparent: ") + n(i.chiave) : ""), SPENTO);
    } break;
    case Catalogo::suoni: {
      const Suono& s = a_.suoni().at("suono/" + nome);
      const int metà = y + 120;
      for (int a = 0; a < iw && !s.pcm.empty(); ++a) {
        const std::size_t da = s.pcm.size() * u(a) / u(iw), fino = std::max(da + 1, s.pcm.size() * u(a + 1) / u(iw));
        const auto [b, c] = std::minmax_element(s.pcm.begin() + static_cast<std::ptrdiff_t>(da), s.pcm.begin() + static_cast<std::ptrdiff_t>(std::min(fino, s.pcm.size())));
        t.rettangolo(ix + a, metà - (*c - 128) * 90 / 128, 1, (*c - *b) * 90 / 128 + 1, ACQUA);
      }
      std::array<char, 16> b{}; std::snprintf(b.data(), b.size(), "%.2f s", static_cast<double>(s.pcm.size()) / std::max(1, s.hz));
      piccolo_.scrivi(t, ix, y + H - 20, n(s.hz) + " Hz · " + b.data() + T(" · {Spazio}: ascolta", " · {Space}: listen"), SPENTO);
    } break;
    case Catalogo::musica: {
      const auto& b = Musica::brani()[u(Musica::numero(nome))];
      medio_.scrivi(t, ix, y + 10, T(b.it, b.en), AMBRA);
      piccolo_.paragrafo(t, ix, y + 32, iw, T(b.dove, b.where), CREMA, 3);
      int prima = y + 140;
      if (disco_ >= 0) for (int a = 0; a < iw; ++a) { const int q = y + 140 - static_cast<int>(std::clamp(musica_.onda()[u(a % 400)], -1.f, 1.f) * 60); t.rettangolo(ix + a, std::min(prima, q), 1, std::abs(q - prima) + 2, ACQUA); prima = q; }
      piccolo_.scrivi(t, ix, y + H - 20, disco_ >= 0 ? T("{Spazio}: ferma", "{Space}: stop") : T("{Spazio}: ascolta · la copia può arrivare a 28 MB", "{Space}: listen · the copy can reach 28 MB"), SPENTO);
    } break;
    case Catalogo::obiettivi: {
      const int c = pezzo_;
      int k = 0;
      for (std::size_t i = 0; i < medaglie_.elenco().size() && k < 32; ++i) if (medaglie_.elenco()[i].categoria == c) { medaglie_.disegna(t, ix + k % 8 * 53, y + 10 + k / 8 * 56, i, 1, false, &p); ++k; }
      piccolo_.scrivi(t, ix, y + H - 20, n(std::count_if(medaglie_.elenco().begin(), medaglie_.elenco().end(), [&](const auto& o) { return o.categoria == c; })) + T(" obiettivi", " achievements"), SPENTO);
    } break;
    case Catalogo::colori:
      for (int i = 0; i < 13; ++i) { const int x0 = ix + i % 2 * 216, y0 = y + 12 + i / 2 * 34; t.rettangolo(x0, y0, 26, 26, static_cast<Colore>(CREMA + i)); t.cornice(x0, y0, 26, 26, SPENTO); piccolo_.scrivi(t, x0 + 34, y0, Catalogo::nomi_tinte()[u(i)][0], CREMA); piccolo_.scrivi(t, x0 + 34, y0 + 13, T(Catalogo::nomi_tinte()[u(i)][1], Catalogo::nomi_tinte()[u(i)][2]), SPENTO); }
      break;
    case Catalogo::regole: {
      int k = 0;
      for (int i = 1; i < nucleo::LUOGHI; ++i) if (a_.orari().posti[u(i)].visibile && k < 36) {
        const int x0 = ix + k / 18 * 224, y0 = y + 5 + k % 18 * 14; ++k;
        const auto& l = a_.luogo(i);
        std::string s = n(i) + " " + luogo(i);
        if (piccolo_.misura(s) > 160) { while (piccolo_.misura(s) > 152) { do s.pop_back(); while (!s.empty() && (s.back() & 0xc0) == 0x80); if (!s.empty() && (s.back() & 0x80)) s.pop_back(); } s += "…"; }
        piccolo_.scrivi(t, x0, y0, s, CREMA);
        piccolo_.a_destra(t, x0 + 208, y0, l.apre == 0 && l.chiude >= 24 ? T("sempre", "always") : n(l.apre) + "–" + n(l.chiude % 24), SPENTO);
      }
    } break;
    default: {
      const Carattere& c = nome == "t14" ? piccolo_ : nome == "t16" ? medio_ : grande_;
      int q = y + 12;
      for (const char* s : {"Lizard Breath, 1951", "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "0123456789 .,:;!?()/%+-", "àèéìòù ÀÈÉÌÒÙ «» “” ’ … · –"}) q = c.paragrafo(t, ix, q, iw, s, CREMA, 2) + 6;
      piccolo_.scrivi(t, ix, y + H - 20, n(c.w()) + " × " + n(c.h()), SPENTO);
    }
  }
}

void Gioco::vista_studio(Tela& t, Tavolozza& p) {
  titolo(t, T("Studia il gioco", "Study the game"));
  zone_.back().fai = [this] { chiudi_foglio(); };
  const auto& v = pezzi_[u(genere_)];
  const int m = static_cast<int>(v.size());
  pezzo_ = std::clamp(pezzo_, 0, std::max(0, m - 1));
  for (int i = 0; i < Catalogo::GENERI; ++i) {
    const bool viva = i == genere_;
    const int y = 56 + i * 30;
    t.rettangolo(16, y, 170, 26, viva ? TASTO_VIVO : TASTO); t.cornice(16, y, 170, 26, viva ? (dentro_ ? SPENTO : AMBRA) : BORDO);
    medio_.scrivi(t, 26, y + 5, T(Catalogo::generi()[u(i)][1], Catalogo::generi()[u(i)][2]), viva ? BIANCO : CREMA);
    piccolo_.a_destra(t, 178, y + 6, n(static_cast<long>(pezzi_[u(i)].size())), SPENTO);
    zone_.push_back({16, y, 170, 26, [this, i] { genere_ = i; pezzo_ = 0; dentro_ = false; disco_ = -1; }, i});
  }
  constexpr int X = 198, W = 268, H = 24;
  const int posti = altezza_elenco(), cima = pezzo_ / posti * posti;
  for (int i = cima; i < std::min(m, cima + posti); ++i) {
    const bool viva = i == pezzo_;
    const int y = 56 + (i - cima) * H;
    t.rettangolo(X, y, W, H - 2, viva && dentro_ ? TASTO_VIVO : TASTO); t.cornice(X, y, W, H - 2, viva ? (dentro_ ? AMBRA : SPENTO) : BORDO);
    std::string s = v[u(i)];
    if (genere_ == Catalogo::musica) { const auto& b = Musica::brani()[u(Musica::numero(s))]; s = T(b.it, b.en); }
    piccolo_.scrivi(t, X + 8, y + 4, piccolo_.righe(s, W - 16).front(), viva ? BIANCO : CREMA);
    zone_.push_back({X, y, W, H - 2, [this, i] { pezzo_ = i; dentro_ = true; disco_ = -1; }, i});
  }
  if (m > posti) piccolo_.scrivi(t, X, 56 + posti * H + 2, T("pagina ", "page ") + n(cima / posti + 1) + "/" + n((m + posti - 1) / posti) + T(" · {←} {→} pagine", " · {←} {→} pages"), SPENTO);
  constexpr int D = 478, DW = 466;
  if (m) anteprima_studio(t, p, v[u(pezzo_)], D, 56, DW);
  int y = 326;
  const std::string g = guide_[u(genere_)][t_.italiano ? 0 : 1];
  for (std::size_t a = 0; a < g.size();) { const auto b = std::min(g.find('|', a), g.size()); y = piccolo_.paragrafo(t, D, y, DW, g.substr(a, b - a), CREMA, 6) + 5; a = b + 1; }
  bottone(t, D, 466, 290, 28, {T("{Invio} Copia nella mia mod", "{Enter} Copy into my mod"), "", [this] { copia_studio(); }, VERDE}, -1, false);
  if (genere_ == Catalogo::suoni || genere_ == Catalogo::musica) bottone(t, D + 298, 466, 168, 28, {T("{Spazio} Ascolta", "{Space} Listen"), "", [this] { premi_studio(Tasto::spazio); }, CREMA}, -1, false);
  const std::string mia = mia_mod();
  piccolo_.scrivi(t, D, 502, mia.empty() ? T("Se ne crea una nuova, tua, vuota.", "A new, empty mod of yours will be created.") : T("Va in: ", "Goes to: ") + mia, SPENTO);
  piccolo_.scrivi(t, 16, 523, T("{Frecce} scegli · {Invio} entra, poi copia · {Esc} indietro. Gli originali restano intatti: si lavora sempre sulla copia.", "{Arrows} choose · {Enter} go in, then copy · {Esc} back. Originals are never touched: you always work on the copy."), SPENTO);
}
