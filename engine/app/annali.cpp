#include "app/annali.hpp"

#include <algorithm>
#include <sstream>

using namespace nucleo;

const std::vector<Annali::Misura>& Annali::misure() {
  static const std::vector<Misura> M{
      {"pellicole", "Pellicole finite", "Reels finished", 0}, {"finali", "Finali diversi", "Different endings", 0, true}, {"segreti_finali", "Quarte bobine", "Fourth reels", 0},
      {"giorni", "Giorni vissuti", "Days lived", 0}, {"scelte", "Scelte fatte", "Choices made", 0}, {"punti", "Punteggio migliore", "Best score", 0, true},
      {"prove", "Prove decisive superate", "Decisive tests passed", 0}, {"indizi", "Indizi trovati", "Leads found", 0}, {"promesse", "Promesse mantenute", "Promises kept", 0}, {"nastri", "Anomalie registrate", "Anomalies recorded", 0},
      {"bobine_giuste", "Nastri contesi risolti", "Disputed tapes settled", 0},
      {"notti_salve", "Notti senza danni", "Nights without damage", 1}, {"danni", "Danni subiti", "Damage taken", 1}, {"presidi", "Turni di guardia", "Guard shifts", 1}, {"centri", "Raid respinti col mirino", "Raids stopped by aim", 1},
      {"mine", "Strade minate", "Roads mined", 1}, {"riparazioni", "Riparazioni", "Repairs", 1}, {"ronde", "Ronde che hanno tenuto", "Watches that held", 1}, {"colonne", "Colonne respinte", "Columns repelled", 1},
      {"liberati", "Luoghi liberati", "Sites freed", 1}, {"esche", "Esche piazzate", "Lures set", 1}, {"distretti", "Distretti intatti alla fine", "Districts intact at the end", 1, true},
      {"viaggi", "Viaggi", "Trips", 2}, {"guida", "Minuti al volante", "Minutes at the wheel", 2}, {"luoghi", "Luoghi visti in una pellicola", "Sites seen in one reel", 2, true}, {"lavori", "Lavori finiti", "Jobs done", 2},
      {"ricambi", "Ricambi trovati", "Parts found", 2}, {"emergenze", "Emergenze risolte da te", "Emergencies you handled", 2}, {"insieme", "Ore di lavoro insieme", "Hours of teamwork", 2}, {"passaggi", "Passaggi dati", "Rides given", 2},
      {"taniche", "Taniche di Elmer", "Elmer’s cans", 2}, {"generatori", "Generatori accesi", "Generators started", 2}, {"passaporto", "Luoghi sul passaporto", "Passport sites", 2, true},
      {"aiuti", "Contatti aiutati", "Contacts helped", 3}, {"intese", "Coppie riconciliate", "Pairs reconciled", 3}, {"ascolti", "Persone ascoltate", "People heard", 3}, {"mani", "Aiuti dati in paese", "Hands lent in town", 3},
      {"segreti", "Segreti affidati", "Secrets shared", 3}, {"tradimenti", "Segreti traditi", "Secrets betrayed", 3}, {"biglietti", "Biglietti consegnati", "Notes delivered", 3}, {"patti", "Piste finite bene", "Leads that ended well", 3},
      {"verifiche", "Voci verificate", "Rumors verified", 3}, {"smentite", "Voci chiarite", "Rumors set straight", 3}, {"onde", "Notizie mandate in onda", "Stories aired", 3}, {"jackie", "Volte che Jackie ha parlato", "Times Jackie talked", 3},
      {"visite", "Serate a casa d’altri", "Evenings spent visiting", 4}, {"documenti", "Documenti guardati", "Documents seen", 4}, {"fascicoli", "Fascicoli chiusi", "Files closed", 4}, {"resi", "Prove restituite", "Evidence returned", 4},
      {"ricatti", "Ricatti", "Blackmails", 4}, {"inchieste", "Inchieste chiuse da te", "Cases you closed", 4}, {"accordi", "Accordi trovati", "Settlements made", 4},
      {"notti_fuori", "Uscite notturne", "Nights out", 5}, {"convegni", "Incontri uditi", "Meetings overheard", 5}, {"custoditi", "Segreti custoditi", "Secrets kept", 5}, {"formiche", "Incontri con le formiche", "Ants met at night", 5},
      {"turni", "Notturni in salvo", "Night workers safe", 5}, {"eredi", "Promesse agli eredi", "Promises to the heirs", 5}, {"soffiate", "Coppie messe in guardia", "Couples warned", 5},
      {"melville", "Fughe dal Melville", "Melville escapes", 6}, {"ice", "Sfide vinte contro Ice", "Races won against Ice", 6}, {"lame", "Duelli al coltello vinti", "Knife fights won", 6}, {"fuochi", "Incendi spenti", "Fires put out", 6},
      {"quaderni", "Quaderni di Biff salvati", "Biff’s notebooks saved", 6}, {"voli", "Ricognizioni riuscite", "Flights completed", 6}, {"convogli", "Convogli indenni", "Convoys unharmed", 6}, {"soccorsi", "Contatti riportati a casa", "Contacts brought home", 6},
      {"nidi", "Discese riuscite", "Nests survived", 6}, {"minatori", "Minatori salvati", "Miners rescued", 6}, {"foto", "Luoghi nell’album", "Sites in the album", 6, true}, {"stelle", "Stelle nell’album", "Stars in the album", 6, true},
      {"giochi", "Minigiochi riusciti", "Minigames won", 6}, {"tipi", "Minigiochi diversi vinti", "Different minigames won", 6, true}, {"serie", "Serie migliore", "Best streak", 6, true}, {"carri", "Formiche abbattute dai carri", "Ants shot by tanks", 6, true}, {"firme", "Firme sul sedile", "Signatures on the seat", 6, true},
      // queste servono solo agli obiettivi: nelle pagine non si mostrano
      {"chiave_jackie", "", "", -1}, {"referti", "", "", -1}, {"bob", "", "", -1}, {"testimone", "", "", -1}, {"fine0", "", "", -1}, {"fine1", "", "", -1}, {"fine2", "", "", -1}, {"fine3", "", "", -1}, {"fine4", "", "", -1}, {"fine5", "", "", -1}, {"fine6", "", "", -1}, {"pulita", "", "", -1}, {"solitaria", "", "", -1}, {"alleati", "", "", -1, true},
  };
  return M;
}

const std::array<std::array<const char*, 2>, 7>& Annali::gruppi() {
  static constexpr std::array<std::array<const char*, 2>, 7> G{{{"Il caso", "The case"}, {"Difesa", "Defense"}, {"La valle", "The valley"}, {"Il paese", "The town"}, {"Carte e inchieste", "Papers and cases"}, {"La notte", "The night"}, {"Azione", "Action"}}};
  return G;
}

const std::array<std::array<const char*, 2>, Annali::GIOCHI>& Annali::giochi() {
  static constexpr std::array<std::array<const char*, 2>, GIOCHI> G{{{"Discesa nel nido", "Into the nest"}, {"Fuga dal Melville", "Melville escape"}, {"Sfida in auto", "Car duel"}, {"Duello al coltello", "Knife fight"}, {"Incendio", "Fire"}, {"Volo", "Flight"}, {"Convoglio", "Convoy"}, {"Soccorso", "Rescue"}}};
  return G;
}

const std::array<std::array<const char*, 2>, 6>& Annali::attivita() {
  static constexpr std::array<std::array<const char*, 2>, 6> A{{{"Scene e scelte", "Scenes and choices"}, {"Carta della valle", "Valley map"}, {"Pagine del paese", "Town pages"}, {"Visite", "House calls"}, {"Uscite notturne", "Nights out"}, {"Taccuino e menu", "Notebook and menus"}}};
  return A;
}

bool Annali::nota(const std::string& k) { return std::any_of(misure().begin(), misure().end(), [&](const Misura& m) { return k == m.chiave; }); }

namespace {
bool massima(const std::string& k) { const auto& m = Annali::misure(); const auto i = std::find_if(m.begin(), m.end(), [&](const auto& q) { return k == q.chiave; }); return i != m.end() && i->massimo; }
template <class V, class F> long quanti(const V& v, F f) { return static_cast<long>(std::count_if(v.begin(), v.end(), f)); }
}  // namespace

Annali::Conto Annali::leggi(const Campagna& c) {
  Conto q;
  const Stato& s = c.stato();
  const bool fine = s.fase == Fase::conclusa;
  const auto piu = [&](const char* k, long v = 1) { if (v) q[k] += v; };
  piu("pellicole", fine); piu("segreti_finali", fine && c.segreto()); piu("giorni", s.giorno + fine); piu("scelte", static_cast<long>(s.registro.size())); if (fine) piu("punti", punti(c));
  piu("prove", quanti(s.prove, [](bool b) { return b; })); piu("promesse", quanti(s.fili, [](const Filo& f) { return f.aiutato; })); piu("nastri", c.nastri()); piu("notti_salve", s.notti_salve);
  if (fine) {
    piu(("fine" + std::to_string(c.finale())).c_str());
    const long amici = quanti(s.fiducia, [](int f) { return f > 0; });
    piu("alleati", amici); piu("solitaria", !amici);
    piu("pulita", std::none_of(s.eventi.begin(), s.eventi.end(), [](const Evento& e) { return e.fatto == Fatto::notte && e.dati[1]; }) && quanti(s.distretti, [](int d) { return d == 4; }) == 3);
  }
  if (fine) piu("distretti", quanti(s.distretti, [](int d) { return d == 4; }));
  for (const Evento& e : s.eventi) switch (e.fatto) {
    case Fatto::indizio: piu("indizi"); break;
    case Fatto::notte: piu("danni", e.dati[1]); break;
    case Fatto::presidio: piu("presidi"); break;
    case Fatto::centro: piu("centri"); break;
    case Fatto::mine: piu("mine"); break;
    case Fatto::riparazione: piu("riparazioni"); break;
    case Fatto::aiuto: piu("aiuti"); break;
    case Fatto::strada: if (e.dati.size() > 3) piu("guida", e.dati[3]); break;
    case Fatto::valle: if (e.dati[0] == FRUGA) piu("ricambi", e.dati[2]); break;
    default: break;
  }
  for (const int id : s.registro) {
    if (id >= LASCITO) piu("eredi", (id - LASCITO) % 10 == MANTIENI);
    else if (id >= INCHIESTA) piu("accordi", (id - INCHIESTA) % 10 == MEDIA);
    else if (id >= FASCICOLO) { piu("resi", (id - FASCICOLO) % 10 == RESTITUISCI); piu("ricatti", (id - FASCICOLO) % 10 == RICATTA); }
    else if (id >= VOCE) { const int k = (id - VOCE) % 100; piu("verifiche", k == VERIFICA); piu("onde", k == IN_ONDA); piu("smentite", k >= CHIARISCI && k < VERIFICA); }
    else if (id >= GUARDA && id < SALUTA) piu("documenti");
    else if (id >= CONSEGNA && id < CONSEGNA + ABITANTI) piu("biglietti");
    else if (id >= TRADISCI && id < TRADISCI + ABITANTI) piu("tradimenti");
    else if (id >= SEGRETO && id < SEGRETO + ABITANTI) piu("segreti");
    else if (id >= DAGLI_UNA_MANO && id < DAGLI_UNA_MANO + ABITANTI) piu("mani");
    else if (id >= ASCOLTA && id < ASCOLTA + ABITANTI) piu("ascolti");
    else if (id >= PARLATENE && id < PARLATENE + 5) piu("intese");
    else if ((id > VAI && id < LAVORA) || (id > VAI_VIA && id < VAI_VIA + LUOGHI)) piu("viaggi");
    else if (id >= ACCOMPAGNA && id < ACCOMPAGNA + 5) { piu("viaggi"); piu("passaggi"); }
    else if (id >= COLLABORA && id < COLLABORA + 5) piu("insieme");
    else if (id >= GENERATORE && id < GENERATORE + 3) piu("generatori");
    else if (id == LAVORA) piu("lavori");
    else if (id == LIBERA) piu("liberati");
    else if (id == ESCA) piu("esche");
  }
  const Contea& k = s.contea;
  piu("emergenze", k.aiuti); piu("luoghi", static_cast<long>(k.visti.size())); piu("taniche", static_cast<long>(k.ritiri.size()));
  piu("ronde", quanti(k.ronde, [](const Ronda& r) { return r.esito == TIENE; })); piu("colonne", quanti(k.colonne, [](const Colonna& w) { return w.esito == TIENE; }));
  piu("bobine_giuste", quanti(s.nastri, [](const Nastro& f) { return f.modo && f.giusta; }));
  for (const Abitante& r : s.gente) {
    piu("patti", r.trama.esito == Trama::patto); piu("visite", r.casa.visite); piu("fascicoli", r.fascicolo.chiuso > 0);
  }
  piu("inchieste", quanti(s.ombre, [](const Ombra& f) { return f.chiusa && f.chiusa_da < 0; }));
  piu("notti_fuori", static_cast<long>(s.notti.size()));
  for (const Notte& w : s.notti) {
    piu("formiche", quanti(w.righe, [](const Riga& r) { return r.formiche; }));
    for (const Convegno& p : w.convegni) { piu("convegni", p.ascoltato); piu("custoditi", p.scelta == CUSTODISCI); piu("soffiate", p.avvisato); }
  }
  if (fine) piu("turni", quanti(s.lasciti, [](const Lascito& f) { return f.stato == Lascito::lavora || f.stato == Lascito::salvo; }));
  piu("melville", s.ricovero == EVASO || s.ricovero == EVASO_KIT); piu("ice", quanti(s.duelli, [](const Duello& d) { return d.esito == ICE_STERZA; })); piu("lame", (s.lama == LAMA_VINTA) + (s.nettuno.duello == BOB_VINTO));
  piu("jackie", s.nettuno.trovata); piu("chiave_jackie", s.nettuno.via == CHIAVE && s.nettuno.trovata); piu("referti", s.nettuno.via == LIQUIDO && s.giorno > 4); piu("bob", s.nettuno.duello == BOB_VINTO);
  piu("testimone", quanti(s.nastri, [](const Nastro& f) { return f.prova == CHIEDI_JACKIE && f.modo && f.giusta; }));
  piu("fuochi", (s.incendio == FUOCO_SPENTO || s.incendio == QUADERNO_SALVO) + quanti(s.roghi, [](const Rogo& r) { return r.esito == Rogo::salvo; })); piu("quaderni", s.incendio == QUADERNO_SALVO);
  piu("voli", quanti(s.voli, [](const Ricognizione& r) { return r.esito == VOLO_RIUSCITO; })); piu("convogli", quanti(s.fronti, [](const Battaglia& b) { return b.esito == CONVOGLIO_SALVO; }));
  piu("soccorsi", quanti(s.brecce, [](const Breccia& b) { return b.esito == SOCCORSO_RIUSCITO; })); piu("nidi", s.spedizione == 1); piu("minatori", s.spedizione == 1 && (s.soccorsi & 1));
  return q;
}

int Annali::punti(const Campagna& c) {
  const Stato& s = c.stato();
  int p = s.notti_salve * 40 + s.contea.aiuti * 15 + c.nastri() * 50 + (c.segreto() ? 400 : 0) + (s.spedizione == 1 ? 250 : 0) + static_cast<int>(quanti(s.prove, [](bool b) { return b; })) * 150;
  for (const int d : s.distretti) p += d * 60;
  for (const int f : s.fiducia) p += f * 20;
  return p;
}

std::uint32_t Annali::impronta(const std::vector<int>& r, std::uint32_t seme, std::size_t quante) {
  std::uint32_t h = 2166136261u ^ seme;
  for (std::size_t i = 0; i < std::min(quante, r.size()); ++i) h = (h ^ static_cast<std::uint32_t>(r[i])) * 16777619u;
  return h;
}

std::vector<Annali::Giornata> Annali::giornate(const Orari& o, const Campagna& c) {
  std::vector<Giornata> v;
  Campagna q(o, c.stato().seme, c.episodi());
  Giornata g;
  const auto chiudi = [&] {
    const Stato& s = q.stato();
    g.distretti = s.distretti; g.cariche = s.cariche; g.fiducia = 0;
    for (const int f : s.fiducia) g.fiducia += f;
    g.umore = g.tensione = 0;
    for (const Abitante& r : s.gente) { g.umore += r.umore; g.tensione += r.animo.tensione; }
    v.push_back(g);
    g = {};
  };
  std::size_t visti = 0;
  int prima = 0, aiuti = 0, perse = 0;
  for (const int id : c.stato().registro) {
    if (!q.scegli(id)) return v;
    ++g.scelte;
    const Stato& s = q.stato();
    for (; visti < s.eventi.size(); ++visti) {                    // la notte appartiene al giorno che chiude
      const Evento& e = s.eventi[visti];
      if (e.fatto == Fatto::notte) g.danno += e.dati[1];
      if (e.fatto == Fatto::strada && e.dati.size() > 3) g.minuti += e.dati[3];
    }
    g.emergenze += s.contea.aiuti - aiuti; aiuti = s.contea.aiuti;
    g.perse += s.contea.perse - perse; perse = s.contea.perse;
    if (s.giorno != prima || s.fase == Fase::conclusa) { chiudi(); prima = s.giorno; }
    if (s.fase == Fase::conclusa) return v;
  }
  if (g.scelte) chiudi();
  return v;
}

bool Annali::archiviata(const Campagna& c) const {
  const auto h = impronta(c.stato().registro, c.stato().seme, ~std::size_t{0});
  return std::any_of(storia.begin(), storia.end(), [&](const Pellicola& p) { return p.seme == c.stato().seme && p.impronta == h && p.scelte == static_cast<int>(c.stato().registro.size()); });
}

bool Annali::prosegue(const Pellicola& p, const Campagna& c) {
  const auto& r = c.stato().registro;
  const auto n = static_cast<std::size_t>(p.scelte);
  return p.finale < 0 && p.seme == c.stato().seme && p.episodi == c.episodi() && n <= r.size() && p.impronta == impronta(r, p.seme, n);
}

bool Annali::archivia(const Campagna& c, int secondi, const std::string& data) {
  const Stato& s = c.stato();
  if (s.registro.empty() || archiviata(c)) return false;
  for (auto p = storia.begin(); p != storia.end();) {
    if (prosegue(*p, c)) { for (const auto& [k, v] : p->conto) somma_[k] -= v; secondi += p->secondi; p = storia.erase(p); } else ++p;
  }
  for (const auto& [k, v] : leggi(c)) { somma_[k] += v; long& m = meglio_[k]; m = std::max(m, v); }
  Pellicola p;
  p.seme = s.seme; p.episodi = c.episodi(); p.scelte = static_cast<int>(s.registro.size()); p.impronta = impronta(s.registro, s.seme, s.registro.size());
  p.finale = s.fase == Fase::conclusa ? c.finale() : -1; p.giorno = s.giorno; p.notti = s.notti_salve; p.nastri = c.nastri(); p.punti = punti(c); p.segreto = c.segreto(); p.secondi = secondi; p.data = data;
  for (const int d : s.distretti) p.distretti += d;
  for (const int f : s.fiducia) p.fiducia += f;
  if (p.finale < 0) p.conto = leggi(c);
  storia.push_back(std::move(p));
  if (storia.size() > 400) { const auto i = std::find_if(storia.begin(), storia.end(), [](const Pellicola& q) { return q.finale < 0; }); storia.erase(i == storia.end() ? storia.begin() : i); }
  return true;
}

void Annali::segna(const Prova& p) {
  prove.push_back(p);
  if (prove.size() > 500) prove.erase(prove.begin());
  Primato& r = (p.lenta ? lente : primato)[static_cast<std::size_t>(p.gioco)];
  ++r.prove;
  if (p.esito == 1) { ++r.riuscite; r.serie_migliore = std::max(r.serie_migliore, ++r.serie); r.migliore = std::max(r.migliore, p.valore); }
  else if (p.esito == 0) r.serie = 0;
}

Annali::Conto Annali::totali(const Campagna& c, const Conto& raccolte) const {
  Conto t = somma_;
  for (auto& [k, v] : t) if (massima(k)) { const auto i = meglio_.find(k); v = i == meglio_.end() ? 0 : i->second; }
  if (!archiviata(c)) {
    for (const Pellicola& p : storia) if (prosegue(p, c)) for (const auto& [k, v] : p.conto) if (!massima(k)) t[k] -= v;
    for (const auto& [k, v] : leggi(c)) if (massima(k)) t[k] = std::max(t[k], v); else t[k] += v;
  }
  std::set<int> f;
  for (const Pellicola& p : storia) if (p.finale >= 0) f.insert(p.segreto ? 100 : p.finale);
  t["finali"] = static_cast<long>(f.size());
  for (const Primato& r : primato) { t["giochi"] += r.riuscite; t["tipi"] += r.riuscite > 0; t["serie"] = std::max(t["serie"], static_cast<long>(r.serie_migliore)); }
  for (const auto& [k, v] : raccolte) t[k] = v;
  return t;
}

Annali::Conto Annali::primati(const Campagna& c, const Conto& raccolte) const {
  Conto m = meglio_;
  for (const auto& [k, v] : leggi(c)) m[k] = std::max(m[k], v);
  for (const auto& [k, v] : raccolte) m[k] = std::max(m[k], v);
  return m;
}

std::string Annali::scrivi() const {
  std::ostringstream o;
  o << "annali57 2\n" << avvii << ' ' << tasti << ' ' << clic << '\n';
  for (const long t : tempo) o << t << ' ';
  o << '\n';
  for (const auto* v : {&primato, &lente}) for (const Primato& r : *v) o << r.prove << ' ' << r.riuscite << ' ' << r.migliore << ' ' << r.serie << ' ' << r.serie_migliore << ' ';
  for (const Conto* q : {&somma_, &meglio_}) { o << '\n' << q->size(); for (const auto& [k, v] : *q) o << ' ' << k << ' ' << v; }
  o << '\n' << prove.size();
  for (const Prova& p : prove) o << ' ' << p.gioco << ' ' << p.esito << ' ' << p.valore << ' ' << p.libera + 2 * p.lenta;
  o << '\n' << storia.size() << '\n';
  for (const Pellicola& p : storia) {
    o << p.seme << ' ' << p.impronta << ' ' << p.episodi << ' ' << p.finale << ' ' << p.giorno << ' ' << p.notti << ' ' << p.distretti << ' ' << p.fiducia << ' ' << p.nastri << ' ' << p.punti << ' ' << p.scelte << ' ' << p.secondi << ' ' << p.segreto << ' ' << (p.data.empty() ? "-" : p.data) << ' ' << p.conto.size();
    for (const auto& [k, v] : p.conto) o << ' ' << k << ' ' << v;
    o << '\n';
  }
  o << ottenuti.size();
  for (const auto& [k, d] : ottenuti) o << ' ' << k << ' ' << (d.empty() ? "-" : d);
  o << '\n';
  return o.str();
}

bool Annali::leggi_testo(const std::string& testo) {
  std::istringstream f(testo);
  Annali a;
  std::string firma; int versione = 0; std::size_t n = 0;
  if (!(f >> firma >> versione >> a.avvii >> a.tasti >> a.clic) || firma != "annali57" || versione < 1 || versione > 2) return false;
  for (long& t : a.tempo) if (!(f >> t) || t < 0) return false;
  for (auto* v : {&a.primato, &a.lente}) if (v == &a.primato || versione > 1) for (Primato& r : *v) if (!(f >> r.prove >> r.riuscite >> r.migliore >> r.serie >> r.serie_migliore) || r.prove < 0 || r.riuscite < 0) return false;
  for (Conto* q : {&a.somma_, &a.meglio_}) { if (!(f >> n) || n > 1000) return false; for (; n--;) { std::string k; long v = 0; if (!(f >> k >> v)) return false; (*q)[k] = v; } }
  if (!(f >> n) || n > 500) return false;
  for (a.prove.resize(n); auto& p : a.prove) { int come = 0; if (!(f >> p.gioco >> p.esito >> p.valore >> come) || p.gioco < 0 || p.gioco >= GIOCHI || come < 0 || come > 3) return false; p.libera = come & 1; p.lenta = come & 2; }
  if (!(f >> n) || n > 400) return false;
  for (a.storia.resize(n); auto& p : a.storia) {
    if (!(f >> p.seme >> p.impronta >> p.episodi >> p.finale >> p.giorno >> p.notti >> p.distretti >> p.fiducia >> p.nastri >> p.punti >> p.scelte >> p.secondi >> p.segreto >> p.data >> n) || p.finale > 6 || p.scelte < 0 || n > 1000) return false;
    for (; n--;) { std::string k; long v = 0; if (!(f >> k >> v)) return false; p.conto[k] = v; }
  }
  if (!(f >> n) || n > 5000) return false;
  for (; n--;) { std::string k, d; if (!(f >> k >> d)) return false; a.ottenuti[k] = d; }
  *this = std::move(a);
  return true;
}
