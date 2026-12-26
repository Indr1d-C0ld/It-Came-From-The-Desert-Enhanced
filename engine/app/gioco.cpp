#include "app/gioco.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

using namespace nucleo;
using namespace grafica;

namespace {
constexpr std::array<const char*, 5> NOMI{"Dusty", "Louie", "Ken", "Biff", "Wells"};
std::string n(long v) { return std::to_string(v); }
std::string nome_di(int i) { return NOMI[static_cast<std::size_t>(i)]; }
std::string ore(int h) { return (h < 10 ? "0" : "") + n(h) + ":00"; }
std::string minuti(int m) { return (m < 600 ? "0" : "") + n(m / 60) + ":" + (m % 60 < 10 ? "0" : "") + n(m % 60); }
bool noto(const std::vector<int>& v, int k) { return std::find(v.begin(), v.end(), k) != v.end(); }
}  // namespace

Gioco::Gioco(const std::string& dati, const std::string& salvataggio, const std::string& casa)
    : mod_(dati, dati + "/../mod", casa), base_(salvataggio), file_(salvataggio.empty() || mod_.regole_attive().empty() ? salvataggio : salvataggio + "." + mod_.regole_attive()),
      a_(mod_.prendi_archivio()), t_(mod_.prendi_testi()), piccolo_(mod_.carattere("t14")), medio_(mod_.carattere("t16")),
      grande_(mod_.carattere("t24")), scena_(a_), formicaio_(a_), corsia_(a_), strada_(a_), arena_(a_), stanza_(a_), valle_(a_), campo_(a_, valle_), pista_(a_, valle_), mappa_(a_), interno_(a_), viale_(a_), musica_(a_), medaglie_(dati + "/obiettivi.tsv", a_, mod_.obiettivi_in_piu()), c_(a_.orari(), 195707) {
  leggi_album();
  leggi_ruolino();
  leggi_firme();
  leggi_passaporto();
  leggi_permanenti(dati + "/guida.tsv");
  scena_.passo(quadro());
}

void Gioco::nuova(std::uint32_t seme) {
  archivia();
  c_ = Campagna(a_.orari(), seme % 1000000);
  nido_.reset(); fuga_.reset(); sfida_.reset(); duello_.reset(); azione_.reset(); foglietto_ = -1; seguito_nettuno_ = 0; fuoco_.reset(); capitolo_ = -1; volo_.reset(); tappa_ = -1; fronte_.reset(); schiera_ = -1; soccorso_.reset(); rientro_ = -1; via_.clear(); meta_ritorno_.reset(); libera_ = album_aperto_ = segue_ = false; tenuti_.clear(); pausa_ = carta_ = false;
  vista_ = Vista::scena; mira_ = false; scelta_ = 0; visti_ = 0; notizia_ = dicitore_ = 0; mostrato_ = -1; fascicolo_ = ombra_ = lascito_ = 0; interno_.congeda(); viale_.ferma(); pista_sua_ = false; anteprima_.reset(); sala_ = -1; stanza_.arreda(0, 28);
  apri_valle(); vista_ = Vista::scena;
  scena_.riparti();
}

bool Gioco::salva_in(const std::string& file) const {
  if (file.empty()) return false;
  const std::string nuovo = file + ".nuovo";        // prima il file nuovo per intero, poi il cambio di nome
  {
    std::ofstream f(nuovo);
    f << "segnale57 13 " << c_.stato().seme << ' ' << c_.episodi() << ' ' << c_.stato().registro.size();
    for (const int id : c_.stato().registro) f << ' ' << id;
    f << "\n" << (nido_ ? 1 : 0);
    if (nido_) {                                     // la spedizione si salva come elenco di mosse, e si rigioca al caricamento
      f << ' ' << nido_->tempo() << ' ' << nido_->mosse().size();
      for (const auto& m : nido_->mosse()) f << ' ' << m.tempo << ' ' << m.tipo << ' ' << m.dato;
    }
    const bool in_fuga = fuga_ && !libera_;          // la corsa con Ice dura dieci secondi e non si salva a metà
    f << '\n' << in_fuga;
    if (in_fuga) {
      f << ' ' << fuga_->registro().size();
      for (const int d : fuga_->registro()) f << ' ' << d;
    }
    const int in_duello = duello_ && !libera_ && ritmo_ >= 0 ? da_bob() ? 2 : 1 : 0;      // 2: con Billy Bob
    f << '\n' << in_duello;
    if (in_duello) {
      f << ' ' << ritmo_ << ' ' << resta_ << ' ' << duello_->registro().size();
      for (const int m : duello_->registro()) f << ' ' << m;
    }
    const bool in_fuoco = capitolo_ == 2 && !libera_;
    f << '\n' << (in_fuoco ? sala_ + 2 : 0);              // 1 casa del Doc, da 2 le stanze del paese
    if (in_fuoco) {
      f << ' ' << quaderno_ << ' ' << tempo_reale_ << ' ' << iniziato_ << ' ' << burst_ << ' ' << fuoco_->stato().tempo << ' ' << fuoco_->registro().size();
      for (const Ordine& o : fuoco_->registro()) f << ' ' << o.tempo << ' ' << o.tipo << ' ' << o.a << ' ' << o.b;
    }
    const bool in_volo = tappa_ == 1 && !libera_;
    f << '\n' << in_volo;
    if (in_volo) {
      f << ' ' << cloche_ << ' ' << voto_foto_ << ' ' << volo_->registro().size();
      for (const int v : volo_->registro()) f << ' ' << v;
    }
    const bool in_fronte = schiera_ == 1 && !libera_ && !fronte_->stato().esito;
    f << '\n' << in_fronte;
    if (in_fronte) {
      f << ' ' << a_tempo_ << ' ' << fronte_->registro().size();
      for (const int o : fronte_->registro()) f << ' ' << o;
    }
    const bool in_corsa = rientro_ == 1 && !libera_ && !soccorso_->stato().esito;
    f << '\n' << in_corsa;
    if (in_corsa) {
      f << ' ' << a_tempo_ << ' ' << soccorso_->registro().size();
      for (const int o : soccorso_->registro()) f << ' ' << o;
    }
    f << '\n';
    if (!f.flush()) return false;
  }
  std::error_code e;
  std::filesystem::rename(nuovo, file, e);
  return !e;
}

bool Gioco::carica_da(const std::string& file) {
  std::ifstream f(file);
  std::string firma;
  int versione = 0;
  std::uint32_t seme = 0;
  std::size_t quante = 0;
  unsigned episodi = 0;                              // fino alla versione 2 l'ospedale non c'era: quelle partite proseguono senza
  if (!(f >> firma >> versione >> seme) || firma != "segnale57" || versione < 1 || versione > 13) return false;
  if (versione >= 3 && !(f >> episodi)) return false;
  constexpr std::array<unsigned, 15> PUBBLICATI{0, 1, 3, 7, 15, 31, 63, 127, 1023, 16383, 131071, 1048575, 8388607, 16777215, TUTTI};      // gli episodi di ogni versione uscita: una partita prosegue con i suoi
  if (std::find(PUBBLICATI.begin(), PUBBLICATI.end(), episodi) == PUBBLICATI.end() || !(f >> quante) || quante > 5000) return false;
  std::vector<int> r(quante);
  for (int& id : r) if (!(f >> id)) return false;
  auto c = Campagna::riprendi(a_.orari(), seme, r, episodi);
  if (!c) return false;
  int nel_nido = 0, tempo = 0;
  std::vector<Mossa> mosse;
  if (versione >= 2) {
    if (!(f >> nel_nido)) return false;
    if (nel_nido) {
      if (c->stato().fase != Fase::finale || !(f >> tempo >> quante) || quante > 200000) return false;
      mosse.resize(quante);
      for (auto& m : mosse) if (!(f >> m.tempo >> m.tipo >> m.dato)) return false;
    }
  }
  std::optional<Fuga> fuga;
  if (versione >= 3) {
    int in_fuga = 0;
    if (!(f >> in_fuga)) return false;
    if (in_fuga) {
      if (nel_nido || !c->ricoverato() || !(f >> quante) || quante > 100000) return false;
      std::vector<int> passi(quante);
      for (int& d : passi) if (!(f >> d)) return false;
      if (!fuga.emplace(seme_fuga(*c)).ripeti(passi)) return false;
    }
  }
  std::optional<Lame> duello;
  int in_duello = 0, ritmo = -1, resta = 0;
  if (versione >= 4) {
    if (!(f >> in_duello)) return false;
    if (in_duello) {
      if (const auto b = c->mosse_nettuno(); nel_nido || fuga || in_duello < 0 || in_duello > 2 || !(in_duello == 2 ? noto(b, BOB_VINTO) : c->duello()) || !(f >> ritmo >> resta >> quante) || ritmo < 0 || ritmo > 2 || resta < 0 || resta > 70 || quante > 18) return false;
      std::vector<int> m(quante);
      for (int& k : m) if (!(f >> k)) return false;
      if (!duello.emplace(seme, in_duello == 1).ripeti(m)) return false;
    }
  }
  std::optional<Incendio> fuoco;
  int in_fuoco = 0;
  std::array<int, 4> come{};                         // quaderno, tempo reale, iniziato, passi al fine turno
  if (versione >= 5) {
    if (!(f >> in_fuoco)) return false;
    if (in_fuoco) {
      if (nel_nido || fuga || duello || in_fuoco > 4) return false;
      const Rogo* a = in_fuoco > 1 && versione > 10 ? c->rogo() : nullptr;
      const auto g = c->gesti();
      if (in_fuoco == 1 ? !c->incendio() : !a || a->sala != in_fuoco - 2 || std::find(g.begin(), g.end(), ROGO_SPENTO) == g.end()) return false;
      for (int& k : come) if (!(f >> k) || k < 0 || k > Incendio::TURNO) return false;
      if (!(f >> tempo >> quante) || tempo < 0 || tempo > 1000000 || quante > 100000) return false;
      std::vector<Ordine> o(quante);
      for (Ordine& k : o) if (!(f >> k.tempo >> k.tipo >> k.a >> k.b)) return false;
      if (a) fuoco.emplace((seme + 37u * static_cast<std::uint32_t>(a->giorno) + static_cast<std::uint32_t>(sale()[static_cast<std::size_t>(a->sala)].luogo)) % 1000000u, a->livello, a->sala + 1, a->isolata);
      else fuoco.emplace(seme, come[0] ? 4 : 2);
      if (!fuoco->ripeti(o, tempo)) return false;
    }
  }
  std::optional<Volo> volo;
  int in_volo = 0, cloche = 0, voto = 0;
  if (versione >= 6) {
    if (!(f >> in_volo)) return false;
    if (in_volo) {
      if (nel_nido || fuga || duello || fuoco || !c->volo() || !(f >> cloche >> voto >> quante) || voto < 0 || voto > 3 || quante > 1000) return false;
      std::vector<int> v(quante);
      for (int& k : v) if (!(f >> k)) return false;
      if (!volo.emplace(a_.terra(), seme, c->stato().atto()).ripeti(v) || volo->stato().esito) return false;
    }
  }
  std::vector<int> ordini;
  int in_fronte = 0, a_tempo = 0;
  if (versione >= 7) {
    if (!(f >> in_fronte)) return false;
    if (in_fronte) {
      if (nel_nido || fuga || duello || fuoco || volo || !c->convoglio() || !(f >> a_tempo >> quante) || quante > Fronte::TURNI) return false;
      ordini.resize(quante);
      for (int& o : ordini) if (!(f >> o)) return false;
    }
  }
  std::vector<int> passi_corsa;
  int in_corsa = 0;
  if (versione >= 8) {
    if (!(f >> in_corsa)) return false;
    if (in_corsa) {
      if (nel_nido || fuga || duello || fuoco || volo || in_fronte || !c->soccorso() || !(f >> a_tempo >> quante) || quante > static_cast<std::size_t>(Soccorso::PASSI)) return false;
      passi_corsa.resize(quante);
      for (int& o : passi_corsa) if (!(f >> o)) return false;
    }
  }
  // chi ricarica la stessa pellicola torna indietro, non la abbandona
  const auto& qui = c_.stato().registro;
  const auto uguali = std::min(qui.size(), r.size());
  const bool stessa = seme == c_.stato().seme && episodi == c_.episodi() && std::equal(r.begin(), r.begin() + static_cast<std::ptrdiff_t>(uguali), qui.begin());
  std::swap(c_, *c);
  std::optional<Soccorso> soccorso;
  if (in_corsa) {
    soccorso.emplace(chiamata());
    if (!soccorso->ripeti(passi_corsa) || soccorso->stato().esito) { std::swap(c_, *c); return false; }
  }
  std::optional<Fronte> fronte;
  if (in_fronte) {
    fronte.emplace(battaglia());
    if (!fronte->ripeti(ordini) || fronte->stato().esito) { std::swap(c_, *c); return false; }
  }
  std::optional<Discesa> nido;
  if (nel_nido) {
    nido.emplace(spedizione());
    if (!nido->ripeti(mosse, tempo) || nido->stato().esito) { std::swap(c_, *c); return false; }
  }
  if (!stessa) { std::swap(c_, *c); archivia(); std::swap(c_, *c); }
  nido_ = std::move(nido);
  fuga_ = std::move(fuga); sfida_.reset(); libera_ = false; corsia_.riparti();
  duello_ = std::move(duello); azione_.reset(); ultimo_.reset(); ritmo_ = ritmo; resta_ = resta; rivale_ = in_duello == 2 ? 2 : 3; fine_ = 0; foglietto_ = -1; seguito_nettuno_ = 0;
  if (duello_) { arena_.riparti(in_duello == 2 ? Rivale::billy : Rivale::ice, in_duello == 2); arena_.passo(*duello_, azione_, false); }
  fuoco_.reset(); capitolo_ = -1; sala_ = -1; stanza_.arreda(0, 28);
  volo_.reset(); tappa_ = -1; album_aperto_ = segue_ = false;
  fronte_.reset(); schiera_ = -1;
  if (fronte) {
    schiera(a_tempo);
    fronte_ = std::move(fronte);
    campo_.riparti(fronte_->stato());
  }
  soccorso_.reset(); rientro_ = -1;
  if (soccorso) {
    parti_ritorno(a_tempo);
    soccorso_ = std::move(soccorso);
    pista_.riparti(*soccorso_);
  }
  if (volo) {
    quota_ = 1; ora_volo_ = Valle::giorno;
    decolla(seme, c_.stato().atto());
    volo_ = std::move(volo);
    cloche_ = cloche;
    const int q = volo_->stato().posto, b = volo_->stato().bersaglio;
    aereo_.x = Valle::centro_x(q); aereo_.y = Valle::centro_y(q); aereo_.aria = 1; aereo_prima_ = aereo_;
    if (volo_->stato().foto) { voto_foto_ = std::max(1, voto); polaroid_ = valle_.scatta(*volo_, Valle::centro_x(b), Valle::centro_y(b), aereo_); }
  }
  if (fuoco) {
    accendi(fuoco->seme(), fuoco->focolai(), fuoco->stanza(), c_.rogo() && c_.rogo()->isolata);
    fuoco_ = std::move(fuoco); sala_ = in_fuoco - 2;
    quaderno_ = come[0]; tempo_reale_ = come[1]; iniziato_ = come[2]; burst_ = come[3]; mira_libera_ = false; scosse_viste_ = fuoco_->stato().scosse;
    for (int i = 0; i < 40; ++i) stanza_.passo(&*fuoco_, gx_, gy_ - Incendio::BOCCA);       // il fuoco riprende corpo
  }
  tenuti_.clear(); carta_ = false; pausa_ = nel_nido || in_duello || (fuoco_ && !fuoco_->stato().esito) || volo_ || fronte_ || soccorso_;      // si riprende con calma
  if (nido_) { formicaio_.riparti(); formicaio_.copre(c_.stato().gallerie[c_.stato().seme % 4], c_.stato().gallerie[static_cast<std::size_t>(4 + c_.stato().seme / 4 % 2)]); formicaio_.passo(*nido_); passi_meta_ = static_cast<int>(strada(nido_->grotta(), nido_->stato().pos, nido_->meta()).size()); }
  interno_.congeda(); viale_.ferma();
  mira_ = false; scelta_ = 0; visti_ = c_.stato().eventi.size(); apri_valle(); vista_ = Vista::scena;
  return true;
}

// Ogni ricovero ha i suoi turni di ronda; quello del quarto giorno resta quello di sempre
std::uint32_t Gioco::seme_fuga(const Campagna& c) { return c.stato().seme + (c.stato().giorno == 3 ? 0u : static_cast<std::uint32_t>(c.stato().giorno) * 101u); }

// ---- Racconto ------------------------------------------------------------------------------------------------------

std::string Gioco::candidato(int atto, int i) const {
  return atto == 0 ? luogo(i + 1) : atto == 1 ? n(540 + 20 * i) + " kHz" : n(5 + 5 * i) + " s";
}

std::string Gioco::riga(const Evento& e) const {
  const auto& d = e.dati;
  switch (e.fatto) {
    case Fatto::patto: case Fatto::ritorno: {
      const int chi = c_.stato().fili[static_cast<std::size_t>(d[0])].chi;
      return e.fatto == Fatto::patto ? nome_di(chi) + " · " + x("filo." + n(chi) + ".path." + n(d[1])) : x("filo." + n(chi) + ".result." + n(d[1]));
    }
    case Fatto::bobina: return x("bobina." + n(d[0]) + (d[1] ? ".rb" : ".ra"));
    case Fatto::indizio: return (d[2] < 0 ? luogo(d[3]) : nome_di(d[2])) + T(" · Da escludere: ", " · Ruled out: ") + candidato(d[0], d[1]);
    case Fatto::notte: return area(d[0]) + (d[1] ? T(" perde ", " loses ") + n(d[1]) : T(" al sicuro", " safe"));
    case Fatto::presidio: return T("Difesa: ", "Defending: ") + area(d[0]);
    case Fatto::centro: return T("Centro! Raid respinto.", "Direct hit! Raid repelled.");
    case Fatto::aiuto: return nome_di(d[0]) + " · " + x("aiuto." + n(d[0])) + T(" Fiducia ", " Trust ") + n(d[1]);
    case Fatto::silenzio: return nome_di(d[0]) + T(" aspettava aiuto. Fiducia −1.", " was waiting for help. Trust −1.");
    case Fatto::riparazione: return area(d[0]) + " +1";
    case Fatto::mine: return T("Mine posate: ", "Mines set: ") + area(d[0]);
    case Fatto::cariche: return T("Cariche disponibili: ", "Charges available: ") + n(d[0]);
    case Fatto::attesa: return T("Aspetto.", "I wait.");
    case Fatto::verdetto: return candidato(d[0], d[1]) + (d[2] ? T(" · Confermato. Carica recuperata.", " · Confirmed. Charge recovered.") : T(" · Errore. Danni al distretto.", " · Wrong. District damaged."));
    case Fatto::fine: return x("fine." + n(d[0]) + ".t");
    case Fatto::sfida: return luogo(d[1]) + " → " + luogo(d[2]) + ". " + (d[0] == ICE_STERZA ? T("Ice sterza. Carica +1, raid −1.", "Ice swerved. Charge +1, raid −1.") : d[0] == HAI_CEDUTO ? T("Hai ceduto: mattina persa.", "You yielded: morning lost.") : T("Schianto: ricovero al Melville.", "Crash: admitted to Melville."));
    case Fatto::lama: return d[0] == LAMA_VINTA ? T("Ice richiama la banda. Ken si fida di te.", "Ice calls off the gang. Ken trusts you.") : d[0] == LAMA_PERSA ? T("Ferito al drive-in: ricovero al Melville.", "Injured at the drive-in: admitted to Melville.") : T("La folla vi separa. È già pomeriggio.", "The crowd breaks it up. It’s afternoon already.");
    case Fatto::incendio: return d[0] == QUADERNO_SALVO ? T("Biff ritrova il quaderno. Fiducia +1 e una carica recuperata.", "Biff gets his notebook back. Trust +1 and one charge recovered.") : d[0] == FUOCO_SPENTO ? T("Fuoco spento. Recuperata una carica.", "Fire out. One charge recovered.") : T("Il fumo ti ha stordito: ricovero al Melville.", "Overcome by smoke: admitted to Melville.");
    case Fatto::fronte: return d[0] == CONVOGLIO_SALVO ? T("Il convoglio passa indenne. Raid fermato.", "The convoy gets through. Raid stopped.") : d[0] == CONVOGLIO_FERITO ? T("Un carro perduto. Danni ridotti di uno.", "One tank lost. Damage reduced by one.") : T("La colonna si ritira. Il raid passa.", "The column retreats. The raid gets through.");
    case Fatto::breccia: return T("Uno sciame supera la prima linea: domani punta su ", "A swarm breaks through: tomorrow it heads for ") + area(d[1]) + T(". Lì c’è ancora ", ". Still out there: ") + nome_di(d[2]) + ".";
    case Fatto::invasa: return T("Nessuno ha fermato lo sciame: ", "No one stopped the swarm: ") + area(d[0]) + " −1.";
    case Fatto::soccorso: return d[1] == SOCCORSO_RIUSCITO ? nome_di(d[0]) + T(" è a casa. Fiducia +1, distretto salvo.", " is home. Trust +1, district safe.") : T("Il furgone torna vuoto. ", "The truck comes back empty. ") + nome_di(d[0]) + T(" dovrà cavarsela senza di te.", " will have to manage alone.");
    case Fatto::volo: return d[0] == VOLO_RIUSCITO ? T("Foto dal biplano consegnate: si vedono i prossimi attacchi.", "Aerial photos delivered: they show the next attacks.") : T("Volo interrotto. Nessuna fotografia recuperata.", "Flight aborted. No photos recovered.");
    case Fatto::nettuno: return riga_nettuno(d[0], d[1]);
    case Fatto::referto: return T("Il referto di Wells: quel liquido brucia. ", "Wells’s report: the fluid burns. ") + std::string(d[0] ? T("Carica +1, fiducia +1.", "Charge +1, trust +1.") : T("Fiducia +1.", "Trust +1."));
    case Fatto::ricovero: return d[0] == RESTA ? T("Mattina al Melville", "Morning at Melville") : d[0] == EVASO ? T("Fuga dal Melville", "Escaped Melville") : T("Fuga dal Melville. Kit consegnato: ripara 1.", "Escaped Melville. Kit delivered: repairs 1.");
    case Fatto::valle: case Fatto::radio: case Fatto::strada: case Fatto::benzina: case Fatto::ronda: case Fatto::colonia: return riga_valle(e);
    case Fatto::legame: case Fatto::nastro: case Fatto::scia: case Fatto::paese: case Fatto::vicino: case Fatto::rogo: case Fatto::voce: case Fatto::casa: return riga_paese(e);
  }
  return {};
}

std::string Gioco::richiesta() const {
  const Stato& s = c_.stato();
  const Turno& d = s.turno();
  const int j = d.contatto;
  if (s.fatto_oggi & 4) return nome_di(j) + T(": «Ti devo un favore.»", ": “I owe you one.”");
  if (s.fatto_oggi & 64) return nome_di(j) + T(": «Ti ho passato la pista.»", ": “I gave you the lead.”");
  if (s.ora >= d.scadenza) return nome_di(j) + T(": la linea è caduta.", ": the line went dead.");
  return nome_di(j) + ": " + T("«", "“") + x("chiede." + n(j) + "." + n(s.atto())) + T("» Entro le ", "” By ") + ore(d.scadenza);
}

int Gioco::luogo_corrente() const {
  if (foglietto_ >= 0) return copione()[static_cast<std::size_t>(foglietto_)].dove;
  if (da_bob()) return 27;
  if (c_.in_valle() && vista_ == Vista::mappa) return meta_;
  if (vista_ == Vista::paese) {                       // i filmati hanno i colori del loro posto abituale; gli altri si vedono dove sono
    if (scheda_ == Scheda::nastri && !c_.stato().nastri.empty()) return c_.stato().nastri[static_cast<std::size_t>(nastro_)].luogo;
    if (scheda_ != Scheda::gente && (scheda_ != Scheda::voci || c_.stato().notizie.empty())) return 28;
    const int chi = scheda_ == Scheda::voci ? dicitore_ : persona_, qui = scena_.disegnato(chi) ? c_.dove_abitante(chi) : 0;
    return qui ? qui : profilo(chi).luoghi[0];
  }
  if (vista_ == Vista::radio) return 28;
  if (vista_ == Vista::elmer) return 31;
  if (rientro_ >= 0 && !libera_ && c_.incursione()) return LUOGO_DISTRETTO[static_cast<std::size_t>(c_.incursione()->zona)];
  if (schiera_ >= 0 && !libera_) return LUOGO_DISTRETTO[static_cast<std::size_t>(c_.stato().turno().zona)];
  if (tappa_ >= 0 && !libera_) return 21;             // l'aeroporto di Louie
  if (capitolo_ >= 0 && !libera_) return sala_ >= 0 ? sale()[static_cast<std::size_t>(sala_)].luogo : 24;           // casa
  if (c_.ricoverato()) return LUOGO_OSPEDALE;
  if (c_.interruzione()) return LUOGO_BOBINA[static_cast<std::size_t>(c_.bobina())];
  if (const Filo* q = c_.filo_aperto()) return LUOGO_CONTATTO[static_cast<std::size_t>(q->chi)];
  return mira_ ? LUOGO_DISTRETTO[static_cast<std::size_t>(c_.stato().turno().zona)] : c_.stato().luogo;
}

Quadro Gioco::quadro() const {
  const Stato& s = c_.stato();
  Quadro q;
  q.fondo = a_.luogo(luogo_corrente()).fondo;
  const Filo* f = c_.filo_aperto();
  q.attore = f ? f->chi : capitolo_ == 0 ? 3 : tappa_ == 0 ? 1 : -1;
  if (foglietto_ >= 0) { const auto v = copione()[static_cast<std::size_t>(foglietto_)].chi; q.attore = v == Volto_::giacca ? 7 : v == Volto_::sceriffo ? 2 : -1; q.abitante = v == Volto_::jackie ? 5 : v == Volto_::tunica ? 6 : -1; }
  if (vista_ == Vista::radio) q.attore = 6;
  if (vista_ == Vista::elmer) q.attore = 5;
  if (vista_ == Vista::paese) { q.attore = -1; q.abitante = scheda_ == Scheda::gente ? persona_ : scheda_ == Scheda::voci && !s.notizie.empty() ? dicitore_ : -1; q.giornale = scheda_ == Scheda::giornale || scheda_ == Scheda::ombre; }
  q.ora = minuto_mostrato() / 60.;
  q.carta = vista_ == Vista::mappa;
  q.tempesta = s.turno().tempesta;
  if (c_.episodi() & CLIMA) { const int h = static_cast<int>(q.ora); q.cielo = static_cast<int>(c_.cielo(h < 15 ? 9 : h < 21 ? 15 : 21)); q.tempesta = q.cielo == static_cast<int>(Cielo::polvere); }
  q.registratore = c_.interruzione();
  q.quarta = c_.segreto();
  q.mira = mira_;
  q.concluso = s.fase == Fase::conclusa;
  return q;
}

// ---- Scelte --------------------------------------------------------------------------------------------------------

Gioco::Voce Gioco::voce(int id) {
  const Stato& s = c_.stato();
  const Turno& d = s.turno();
  const std::string chi = nome_di(d.contatto);
  Voce v{"", "", [this, id] { scegli(id); }, CREMA};
  switch (id) {
    case INDAGA: v.nome = T("Indaga", "Investigate"); v.nota = luogo(d.luogo) + T(": esclude una risposta", ": rules out one answer"); break;
    case PRESIDIA: v.nome = T("Presidia", "Guard"); v.nota = area(d.zona) + T(": blocca 1 danno", ": blocks 1 damage"); break;
    case MIRA: v.nome = T("Mira tu", "Take aim"); v.nota = T("Tre colpi per fermare tutto il raid", "Three shots to stop the whole raid"); v.fai = [this] { mira_ = true; colpi_ = 3; mx_ = 480; my_ = 375; scena_.riparti(); }; break;
    case AIUTA: v.nome = T("Aiuta ", "Help ") + chi; v.nota = T("Fiducia +1. Se nessuno risponde, stasera −1", "Trust +1. Unanswered calls cost 1 tonight"); break;
    case RIFORNISCI: v.nome = T("Rifornisci", "Resupply"); v.nota = T("Carica +1, fino a quattro", "Charge +1, up to four"); break;
    case RIPARA: v.nome = T("Ripara", "Repair"); v.nota = area(c_.distretto_debole()) + " +1"; break;
    case MINA: v.nome = T("Mina la strada", "Mine the road"); v.nota = T("−1 carica, ferma il raid. Non consuma tempo", "−1 charge, stops the raid. Takes no time"); v.tinta = ACQUA; break;
    case TELEFONA: v.nome = T("Chiama ", "Call ") + chi; v.nota = T("−1 fiducia, dà l’indizio di oggi. Non consuma tempo", "−1 trust, gives today’s lead. Takes no time"); v.tinta = ACQUA; break;
    case ASPETTA: v.nome = T("Aspetta", "Wait"); v.nota = T("Lascia passare il turno", "Let the shift go by"); break;
    case NIDO: {
      const auto prove = std::count(s.prove.begin(), s.prove.end(), true), promesse = std::count_if(s.fili.begin(), s.fili.end(), [](const Filo& f) { return f.aiutato; });
      v.nome = T("Entra nel nido", "Enter the nest"); v.fai = [this] { scendi(); };
      v.nota = T("Due livelli da giocare. Prove superate: ", "Two playable levels. Tests passed: ") + n(prove) + T(" (vita, getti, tempo). Promesse mantenute: ", " (health, bursts, time). Promises kept: ") + n(promesse) + (c_.episodi() & RISERVA ? T(". Taniche di Elmer: ", ". Elmer’s cans: ") + n(s.contea.taniche) : "");
      break;
    }
    case PONTE_AEREO: v.nome = T("Ponte aereo", "Airlift"); v.nota = T("Servono 2 alleati", "Needs 2 allies"); break;
    case BARRICATE: v.nome = T("Barricate", "Barricades"); v.nota = T("Servono 2 distretti e 2 cariche", "Needs 2 districts and 2 charges"); break;
    case REGISTRA: v.nome = x("bobina." + n(c_.bobina()) + ".a"); v.nota = T("Nastro +1, il raid fra due giorni +1", "Tape +1, raid in two days +1"); break;
    case CONTIENI: v.nome = x("bobina." + n(c_.bobina()) + ".b"); v.nota = T("Il raid fra due giorni −1", "Raid in two days −1"); break;
    case RESTA: v.nome = T("Resta a letto", "Stay in bed"); v.nota = T("Perdi il turno del mattino e riprendi alle 15", "Lose the morning shift and resume at 15:00"); break;
    case EVASO: v.nome = T("Cerca il pass", "Find the pass"); v.nota = T("Fuga a turni su due piani. Due fermi costano la mattina. Il kit facoltativo ripara 1 punto", "Turn-based escape over two floors. Two stops cost the morning. An optional kit repairs 1 point"); v.tinta = AMBRA; v.fai = [this] { entra_reparto(false); }; break;
    case SOCCORSO_RIUSCITO: {
      const Breccia& b = *c_.incursione();
      v.nome = T("Soccorri ", "Rescue ") + nome_di(b.chi); v.tinta = ROSSO; v.fai = [this] { entra_ritorno(false); };
      v.nota = T("Uno sciame punta su ", "A swarm is heading for ") + area(b.zona) + T(". Riporta a casa ", ". Bring home ") + nome_di(b.chi) + T(": fiducia +1. Altrimenti stasera −1. Non consuma tempo", ": trust +1. Otherwise −1 tonight. Takes no time");
      break;
    }
    case CONVOGLIO_SALVO: v.nome = T("Schiera i carri", "Deploy tanks"); v.tinta = ACQUA; v.fai = [this] { entra_fronte(false); }; v.nota = T("Scorta un convoglio: 1 turno, jet ", "Escort a convoy: 1 shift, jets ") + n(c_.jet()) + T(". Tutti salvi: niente raid. Una volta per atto", ". All safe: no raid. Once per act"); break;
    case VOLO_RIUSCITO: v.nome = T("Vola con Louie", "Fly with Louie"); v.tinta = ACQUA; v.fai = [this] { entra_volo(false); }; v.nota = T("Una volta per atto, senza perdere tempo: le foto mostrano dove colpiranno nei prossimi tre giorni", "Once per act, no time lost: the photos show where they will strike over the next three days"); break;
    case FUOCO_SPENTO: v.nome = T("Esamina il campione", "Inspect the sample"); v.tinta = AMBRA; v.fai = [this] { entra_incendio(false); }; v.nota = T("Biff ha trovato una pietra che scotta. Se finisce bene: carica +1, senza perdere la mattina. Se finisce male: Melville", "Biff found a stone that burns. If it ends well: charge +1, without losing the morning. If not: Melville"); break;
    case LAMA_VINTA: v.nome = T("Affronta Ice", "Face Ice"); v.tinta = AMBRA; v.fai = [this] { entra_duello(false); }; v.nota = T("Coltelli al drive-in, una volta sola. Vinci: Ken +1, niente raid oggi. Perdi: Melville. Pari: mattina persa", "Knives at the drive-in, once only. Win: Ken +1, no raid today. Lose: Melville. Draw: morning lost"); break;
    case ICE_STERZA: {
      v.nome = T("Sfida Ice", "Challenge Ice"); v.tinta = AMBRA; v.fai = [this] { entra_sfida(false); };
      const auto w = c_.viaggio();
      v.nota = (w ? luogo(w->a) + ". " : std::string()) + T("Se sterza: carica +1, raid −1. Se freni perdi la mattina, se ti schianti c’è il Melville", "If he swerves: charge +1, raid −1. Brake and lose the morning, crash and wake up at Melville");
      break;
    }
    default: break;
  }
  if (id >= RISPOSTA && id < NIDO) { v.nome = candidato(s.atto(), id - RISPOSTA); v.nota = T("Una risposta sbagliata costa 2 punti a ", "A wrong answer costs 2 points: ") + area(d.zona); }
  if (id >= PATTO && id < REGISTRA) {
    const Filo& f = s.fili[static_cast<std::size_t>(s.atto())];
    const Turno& domani = s.giorni[static_cast<std::size_t>(s.giorno + 1)];
    v.nome = x("filo." + n(f.chi) + (id < RITORNO ? ".path." : ".close.") + n(id % 2));
    if (id == PATTO) v.nota = T("Domani il raid va su ", "Tomorrow’s raid moves to ") + area((domani.zona + 1) % 3) + T(", forza 1", ", strength 1");
    else if (id == PATTO + 1) v.nota = T("Carica +1, ma domani il raid ha forza 2", "Charge +1, but tomorrow’s raid has strength 2");
    else if (id == RITORNO) v.nota = std::string(f.aiutato ? "" : T("−1 carica. ", "−1 charge. ")) + T("Fiducia +1, oggi il raid ha forza 1", "Trust +1, today’s raid has strength 1");
    else v.nota = std::string(T("Indizio di oggi, ripara 1, fiducia −1. Domani: ", "Today’s lead, repair 1, trust −1. Tomorrow: ")) + (f.via == 0 ? area(d.zona) : T("forza ", "strength ") + n(2 + domani.delta));
  }
  return v;
}

std::vector<Gioco::Voce> Gioco::voci() {
  std::vector<Voce> v;
  if (vista_ == Vista::menu) {
    const auto metti = [&](const char* it, const char* en, std::function<void()> f) { v.push_back({T(it, en), "", std::move(f), CREMA}); };
    metti("Riprendi", "Resume", [this] { vista_ = Vista::scena; });
    metti("Nuova pellicola", "New reel", [this] { nuova(c_.stato().seme * 1664525u + 1013904223u + static_cast<std::uint32_t>(mx_ * 541 + my_)); });
    metti("Rigioca questa pellicola", "Replay this reel", [this] { nuova(c_.stato().seme); });
    metti("Salva", "Save", [this] { avvisa(salva() ? T("Partita salvata", "Game saved") : T("Salvataggio non riuscito", "Could not save")); vista_ = Vista::scena; });
    metti("Carica", "Load", [this] { const bool si = carica(); vista_ = Vista::scena; avvisa(si ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); });
    metti("Obiettivi", "Achievements", [this] { apri_pagina(Vista::medaglie); });
    metti("Annali e statistiche", "Records and statistics", [this] { apri_pagina(Vista::annali); });
    metti("Musica e suoni", "Music and sound", [this] { apri_pagina(Vista::musica); });
    metti("Impostazioni", "Settings", [this] { apri_impostazioni(); });
    metti("Mod", "Mods", [this] { apri_mod(); });
    metti("English", "Italiano", [this] { opzione(Impostazioni::lingua, t_.italiano); });
    metti("Come si gioca", "How to play", [this] { vista_ = Vista::aiuto; });
    metti("Minigiochi liberi", "Free minigames", [this] { vista_ = Vista::prove; scelta_ = 0; });
    metti("Esci dal gioco", "Quit game", [this] { finito_ = true; });
    return v;
  }
  if (vista_ == Vista::prove) {
    v.push_back({T("Turno di notte · la fuga dal Melville", "Night Shift · escape from Melville"), "", [this] { entra_reparto(true); }, CREMA});
    v.push_back({T("Polvere e cromo · sei sfide con Ice", "Dust and Chrome · six duels with Ice"), "", [this] { entra_sfida(true); }, CREMA});
    v.push_back({T("Lame al drive-in · quattro rivali", "Drive-in Blades · four rivals"), "", [this] { entra_duello(true, 0); }, CREMA});
    v.push_back({T("Stanze in fiamme · sei allarmi", "Burning rooms · six alarms"), "", [this] { entra_incendio(true); }, CREMA});
    v.push_back({T("Ali sulla valle · volo libero", "Wings over the Valley · free flight"), "", [this] { entra_volo(true); }, CREMA});
    v.push_back({T("Fronte di sabbia · convogli liberi", "Sand Front · free convoys"), "", [this] { entra_fronte(true); }, CREMA});
    v.push_back({T("La strada del ritorno · soccorsi liberi", "The Road Back · free rescues"), "", [this] { entra_ritorno(true); }, CREMA});
    v.push_back({T("Indietro", "Back"), "", [this] { vista_ = Vista::menu; scelta_ = 0; }, CREMA});
    return v;
  }
  if (c_.in_valle() && vista_ == Vista::mappa) return tragitto_.via.empty() ? voci_valle() : v;
  if (vista_ == Vista::radio) return voci_radio();
  if (vista_ == Vista::elmer) return voci_elmer();
  if (vista_ == Vista::musica) return voci_musica();
  if (vista_ == Vista::paese) return voci_paese();
  if (vista_ != Vista::scena || mira_) return v;
  if (c_.stato().visita) return voci_casa();
  if (c_.stato().notte) return voci_notte();
  if (c_.stato().fase == Fase::conclusa) {
    v.push_back({T("Nuova pellicola", "New reel"), "", [this] { nuova(c_.stato().seme * 1664525u + 1013904223u); }, AMBRA});
    v.push_back({T("Rigioca", "Replay") + std::string(" #") + n(c_.stato().seme), "", [this] { nuova(c_.stato().seme); }, CREMA});
    if (c_.episodi() & VALLE) v.push_back({T("Registro della valle", "Valley logbook"), "", [this] { da_registro_ = Vista::scena; vista_ = Vista::registro; }, CREMA});
    if (c_.episodi() & PAESE) v.push_back({c_.episodi() & EREDITA ? T("Che ne è stato di loro", "What became of them") : T("Gente del paese", "Townsfolk"), "", [this] { apri_paese(Scheda::gente); }, CREMA});
    return v;
  }
  if (c_.ricoverato()) return {voce(EVASO), voce(RESTA)};
  for (const int id : c_.scelte()) if (id != HAI_CEDUTO && id != IMPATTO && (id < CHIAVE || id > JACKIE_PARLA) && id != LAMA_PERSA && id != LAMA_PARI && id != VOLO_PERSO && id != CONVOGLIO_FERITO && id != CONVOGLIO_PERSO && id != SOCCORSO_PERSO && (id <= FUOCO_SPENTO || id > QUADERNO_PERSO)) v.push_back(voce(id));
  if (!c_.mosse_nettuno().empty()) v.insert(v.begin(), voce_nettuno());
  if (c_.episodi() & VALLE) {                                   // si può anche dire di no
    if (c_.filo_aperto()) v.push_back({T("Riaggancia", "Hang up"), T("Nessun patto e nessun ritorno fra due giorni", "No deal, and no return in two days"), [this] { scegli(RIAGGANCIA); }, SPENTO});
    else if (c_.interruzione()) v.push_back({T("Spegni la radio", "Switch off the radio"), T("Nessun nastro, il raid resta com’è", "No tape, the raid stays as it is"), [this] { scegli(SPEGNI); }, SPENTO});
  }
  return v;
}

bool Gioco::apri(int id) {
  const auto v = c_.scelte();
  if (vista_ != Vista::scena) vista_ = Vista::scena;
  if (mira_ || !noto(v, id)) return false;
  if (id >= CHIAVE && id <= JACKIE_PARLA) { entra_nettuno(); return true; }
  const auto f = voce(id).fai;
  f();
  return true;
}

bool Gioco::scegli(int id) {
  if (c_.stato().notte) return muovi_notte(id);
  if (c_.stato().visita) return muovi_casa(id);
  if (id == ESCI) return c_.scegli(id);
  if (id >= CAMBIA_RISERVA) return muovi_paese(id);
  if (id >= VAI && id < VAI_VIA + LUOGHI && id != RIAGGANCIA && id != SPEGNI) return muovi_valle(id);
  const std::size_t prima = c_.stato().eventi.size();
  if (!c_.scegli(id)) return false;
  visti_ = prima;
  scelta_ = 0; mira_ = false; vista_ = Vista::scena;
  suoni_.push_back((id >= PATTO && id < RESTA) || id == TELEFONA ? "suono/elbell" : id == MIRA ? "suono/exp" : id == PRESIDIA ? "suono/ants" : id >= RISPOSTA ? "suono/met" : "suono/click");
  return true;
}

void Gioco::spara(int px, int py) {
  suoni_.push_back("suono/gunshot");
  if (std::abs(px - scena_.bersaglio_x()) < 96 && std::abs(py - scena_.bersaglio_y()) < 54) { scegli(MIRA); return; }
  if (--colpi_ <= 0) scegli(PRESIDIA);
}

// ---- Comandi -------------------------------------------------------------------------------------------------------

void Gioco::muovi(int px, int py) {
  if (px == mx_ && py == my_) return;
  mx_ = px; my_ = py;
  provato_ = -1;
  if (foglio_ != Foglio::nessuno) {
    if (!ascolta_) for (const Zona& z : zone_) if (z.voce >= 0 && px >= z.x && py >= z.y && px < z.x + z.w && py < z.y + z.h) {
      if (foglio_ == Foglio::regole) regola_voce_ = z.voce;
      else if (foglio_ == Foglio::mod) { if (z.voce != mod_voce_) sicuro_ = false; }
    }
    return;
  }
  if (c_.in_valle() && vista_ == Vista::mappa) { mouse_valle(); if (px >= 664) messaggio_ = false; }
  for (const Zona& z : zone_) if (z.voce >= 0 && px >= z.x && py >= z.y && px < z.x + z.w && py < z.y + z.h) { if (z.voce >= 100) provato_ = z.voce - 100; else scelta_ = z.voce; }
  if (schiera_ == 1 && !pausa_ && py >= Campo::Y0 && py < Campo::Y1) fila_ = std::clamp((py - Campo::fila(0) + 69) / 138, 0, 2);
}

// Un numero diverso per ogni schermata: il minigioco aperto, e la sua fase; altrimenti la pagina e la serata
int Gioco::schermata() const {
  if (foglio_ != Foglio::nessuno) return 5000 + static_cast<int>(foglio_) * 10 + regola_pagina_;
  if (nido_) return 100;
  if (fuga_) return 200;
  if (sfida_) return 300;
  if (duello_) return 400;
  if (foglietto_ >= 0) return 900;
  if (capitolo_ >= 0) return 500 + capitolo_;
  if (tappa_ >= 0) return 600 + tappa_;
  if (schiera_ >= 0) return 700 + schiera_;
  if (rientro_ >= 0) return 800 + rientro_;
  return 1000 + static_cast<int>(vista_) * 8 + (in_visita() ? 1 : 0) + (in_notte() ? 2 : 0) + (mira_ ? 4 : 0);
}

void Gioco::clic(int px, int py) {
  mx_ = px; my_ = py;
  if (schermata() != zone_di_ || pausa_ != zone_in_pausa_) zone_.clear();        // la schermata è cambiata e il quadro nuovo non c'è ancora
  for (auto z = zone_.rbegin(); z != zone_.rend(); ++z) if (px >= z->x && py >= z->y && px < z->x + z->w && py < z->y + z->h) { const auto f = z->fai; f(); return; }
  if (foglio_ != Foglio::nessuno) return;
  if (nido_) clic_nido(px, py);
  else if (fuga_) clic_reparto(px, py);
  else if (capitolo_ >= 0) clic_incendio(px, py);
  else if (tappa_ >= 0) clic_volo(px, py);
  else if (schiera_ >= 0) clic_fronte(px, py);
  else if (rientro_ >= 0) clic_ritorno(px, py);
  else if (sfida_ || duello_ || foglietto_ >= 0) return;
  else if (mira_) spara(px, py);
  else if (c_.in_valle() && vista_ == Vista::mappa) clic_valle(px, py);
}

void Gioco::premi(Tasto k) {
  sorveglia();
  if (k == Tasto::lingua) { opzione(Impostazioni::lingua, t_.italiano); return; }
  if (k == Tasto::schermo) { opzione(Impostazioni::intero, !opzione(Impostazioni::intero)); return; }
  if (foglio_ != Foglio::nessuno) { premi_foglio(k); return; }
  if (k == Tasto::impostazioni) { apri_impostazioni(); return; }
  if (k == Tasto::mod) { apri_mod(); return; }
  if (nido_) { premi_nido(k); return; }
  if (fuga_) { premi_reparto(k); return; }
  if (sfida_) { premi_sfida(k); return; }
  if (duello_) { premi_duello(k); return; }
  if (foglietto_ >= 0) { premi_nettuno(k); return; }
  if (capitolo_ >= 0) { premi_incendio(k); return; }
  if (tappa_ >= 0) { premi_volo(k); return; }
  if (schiera_ >= 0) { premi_fronte(k); return; }
  if (rientro_ >= 0) { premi_ritorno(k); return; }
  if (vista_ == Vista::musica && k != Tasto::lingua) { premi_musica(k); return; }
  if (vista_ == Vista::annali && k != Tasto::lingua) { premi_annali(k); return; }
  if (vista_ == Vista::medaglie && k != Tasto::lingua) { premi_medaglie(k); return; }
  if (!mira_ && (k == Tasto::obiettivi || k == Tasto::annali || k == Tasto::musica)) { apri_pagina(k == Tasto::obiettivi ? Vista::medaglie : k == Tasto::annali ? Vista::annali : Vista::musica); return; }
  if ((in_visita() || in_notte()) && (vista_ == Vista::mappa || vista_ == Vista::paese)) vista_ = Vista::scena;       // la sera comincia mentre si guarda la carta
  if (in_visita() && vista_ == Vista::scena) { premi_casa(k); return; }
  if (in_notte() && vista_ == Vista::scena) { premi_notte(k); return; }
  if (vista_ == Vista::notti && (k == Tasto::esc || k == Tasto::taccuino || k == Tasto::invio)) { vista_ = da_notti_; scelta_ = 0; return; }
  if (mira_) {
    if (k == Tasto::spazio || k == Tasto::invio) spara(mx_, my_);
    else if (k == Tasto::esc) mira_ = false;                    // ripensarci è gratis finché non si spara
    if (k == Tasto::esc && colpi_ < 3) scegli(PRESIDIA);
    return;
  }
  const auto apri = [&](Vista v) { vista_ = vista_ == v ? Vista::scena : v; scelta_ = 0; };
  if (vista_ == Vista::taccuino && (k == Tasto::giu || k == Tasto::su)) { sfoglia(k == Tasto::giu); return; }
  if (vista_ == Vista::taccuino) pagine_ = {0};
  if (vista_ == Vista::aiuto && (k == Tasto::mappa || k == Tasto::destra || k == Tasto::sinistra)) { pagina_aiuto_ = (pagina_aiuto_ + (k == Tasto::sinistra ? 3 : 1)) % 4; return; }
  if (vista_ == Vista::registro && (k == Tasto::esc || k == Tasto::segnale || k == Tasto::invio)) { vista_ = da_registro_; scelta_ = 0; return; }
  if (vista_ == Vista::radio && (k == Tasto::esc || k == Tasto::radio)) { vista_ = da_radio_; scelta_ = 0; return; }
  if (vista_ == Vista::paese && (k != Tasto::taccuino || (scheda_ == Scheda::gente && (c_.episodi() & PISTE))) && k != Tasto::aiuto && k != Tasto::lingua && k != Tasto::salva && k != Tasto::carica) { premi_paese(k); return; }
  if (vista_ == Vista::elmer && k == Tasto::esc) { vista_ = Vista::mappa; scelta_ = 0; return; }
  if (c_.in_valle() && vista_ == Vista::mappa && k != Tasto::taccuino && k != Tasto::aiuto && k != Tasto::lingua && k != Tasto::salva && k != Tasto::carica) { premi_valle(k); return; }
  if (k == Tasto::pausa && vista_ != Vista::menu && vista_ != Vista::prove && (c_.episodi() & PAESE)) { apri_paese(Scheda::gente); return; }
  if ((k == Tasto::radio || k == Tasto::colonia || k == Tasto::segnale) && vista_ != Vista::menu && vista_ != Vista::prove && (c_.episodi() & VALLE)) {
    if (k == Tasto::radio) apri_radio();
    else if (k == Tasto::colonia && c_.in_valle() && c_.colonna()) { apri_valle(); pagina_ = Pagina::colonia; }
    else if (k == Tasto::segnale) { da_registro_ = vista_ == Vista::registro ? da_registro_ : vista_; vista_ = Vista::registro; }
    return;
  }
  switch (k) {
    case Tasto::esc: vista_ = vista_ == Vista::scena ? Vista::menu : Vista::scena; scelta_ = 0; return;
    case Tasto::mappa: if (vista_ != Vista::mappa) apri_valle(); else vista_ = Vista::scena; segnato_ = 0; return;
    case Tasto::taccuino: apri(Vista::taccuino); return;
    case Tasto::aiuto: apri(Vista::aiuto); return;
    case Tasto::pannello: nascosto_ = !nascosto_; return;
    case Tasto::salva: avvisa(salva() ? T("Partita salvata", "Game saved") : T("Salvataggio non riuscito", "Could not save")); return;
    case Tasto::carica: avvisa(carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save")); return;
    default: break;
  }
  if (vista_ == Vista::mappa) {
    const auto s = segni();
    if (s.empty()) return;
    const int m = static_cast<int>(s.size());
    if (k == Tasto::giu || k == Tasto::destra) segnato_ = (segnato_ + 1) % m;
    if (k == Tasto::su || k == Tasto::sinistra) segnato_ = (segnato_ + m - 1) % m;
    const auto& q = s[static_cast<std::size_t>(std::min(segnato_, m - 1))].scelte;
    const int i = k == Tasto::invio ? 0 : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
    if (i >= 0 && i < static_cast<int>(q.size())) { const auto f = voce(q[static_cast<std::size_t>(i)]).fai; vista_ = Vista::scena; f(); }
    return;
  }
  const auto v = voci();
  if (v.empty() || (nascosto_ && vista_ == Vista::scena)) return;
  const int m = static_cast<int>(v.size());
  if (k == Tasto::giu) scelta_ = (scelta_ + 1) % m;
  if (k == Tasto::su) scelta_ = (scelta_ + m - 1) % m;
  if (k == Tasto::destra) scelta_ = std::min(m - 1, scelta_ + (m > 14 ? 8 : m > 12 ? 7 : m > 10 ? 6 : 5));
  if (k == Tasto::sinistra) scelta_ = std::max(0, scelta_ - (m > 14 ? 8 : m > 12 ? 7 : m > 10 ? 6 : 5));
  int i = k == Tasto::invio ? scelta_ : -1;
  if (k >= Tasto::n1 && k <= Tasto::n9) i = static_cast<int>(k) - static_cast<int>(Tasto::n1);
  if (i >= 0 && i < m) v[static_cast<std::size_t>(i)].fai();
}

void Gioco::battuta() {
  if (avviso_t_) --avviso_t_;
  sorveglia();
  salva_da_solo();
  passo_musica();
}

void Gioco::avanza() {
  if (foglio_ != Foglio::nessuno) return;
  if (imp_.percento() < 100 && a_orologio()) if (const auto q = prova_in_corso(); q && !q->second) lenta_ = true;
  if (nido_) { passo_nido(); return; }
  if (fuga_) { corsia_.passo(); return; }
  if (sfida_) { passo_sfida(); return; }
  if (duello_) { passo_duello(); return; }
  if (capitolo_ >= 0) { passo_incendio(); return; }
  if (tappa_ >= 0) { passo_volo(); return; }
  if (schiera_ >= 0) { passo_fronte(); return; }
  if (rientro_ >= 0) { passo_ritorno(); return; }
  ++battito_;
  if (c_.stato().visita) { if (vista_ == Vista::mappa || vista_ == Vista::paese) vista_ = Vista::scena; prepara_casa(); interno_.passo(); }
  if (c_.stato().notte) { if (vista_ == Vista::mappa || vista_ == Vista::paese) vista_ = Vista::scena; viale_.passo(); }
  if (vista_ == Vista::paese && scheda_ == Scheda::lasciti) interno_.passo();
  passo_anteprima();
  scena_.passo(quadro());
  passo_valle();
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

void Gioco::bottone(Tela& t, int px, int py, int w, int h, const Voce& v, int i, bool numero) {
  const bool vivo = i >= 0 && i == scelta_;
  t.rettangolo(px, py, w, h, vivo ? TASTO_VIVO : TASTO);
  t.cornice(px, py, w, h, vivo ? AMBRA : BORDO);
  const Carattere& c = h < 15 ? piccolo_ : medio_;
  const int ty = py + (h - c.h()) / 2;
  int tx = px + 8;
  if (numero) { if (i < 9) c.scrivi(t, tx, ty, n(i + 1), vivo ? AMBRA : SPENTO); tx += 16; }
  c.scrivi(t, tx, ty, v.nome, vivo ? static_cast<Colore>(BIANCO) : v.tinta);
  zone_.push_back({px, py, w, h, v.fai, i});
}

void Gioco::barra(Tela& t) {
  const Stato& s = c_.stato();
  scena_.velo(t, 0, 30);
  t.rettangolo(0, 30, LARGO, 1, AMBRA);
  int px = medio_.scrivi(t, 12, 7, T("Giorno ", "Day ") + n(s.giorno + 1) + "/15", AMBRA);
  px = medio_.scrivi(t, px + 16, 7, minuti(minuto_mostrato()), CREMA);
  medio_.scrivi(t, px + 16, 7, luogo(vista_ == Vista::scena ? luogo_corrente() : s.luogo), CREMA);
  px = 520;
  for (int i = 0; i < 3; ++i) {
    const int v = s.distretti[static_cast<std::size_t>(i)];
    const bool sotto = s.fase == Fase::giornata && s.turno().zona == i && c_.danno_previsto() > 0;
    px = piccolo_.scrivi(t, px, 8, area(i), v <= 1 || sotto ? ROSSO : CREMA) + 5;
    for (int k = 0; k < 4; ++k) { t.rettangolo(px + k * 7, 10, 5, 11, k < v ? (v <= 1 ? ROSSO : VERDE) : BORDO); }
    px += 38;
  }
  piccolo_.scrivi(t, px, 8, T("Cariche", "Charges"), CREMA);
  px += piccolo_.misura(T("Cariche", "Charges")) + 5;
  for (int k = 0; k < 4; ++k) t.rettangolo(px + k * 7, 10, 5, 11, k < s.cariche ? AMBRA : BORDO);
}

// Sopra il pannello: che cosa succede nella valle, e le porte per andarci
void Gioco::striscia_valle(Tela& t, int y) {
  const Contea& k = c_.stato().contea;
  scena_.velo(t, y, 26);
  std::string r = "KBUG: ";
  for (std::size_t i = 0; i < k.oggi.luoghi.size(); ++i) r += (i ? "; " : "") + luogo(k.oggi.luoghi[i]) + ", " + esito_chiamata(i);
  bottone(t, LARGO - 298, y + 3, 170, 20, {T("{M} Valle: ", "{M} Valley: ") + n((Campagna::TEMPO - c_.spesi()) / 60) + " h " + n((Campagna::TEMPO - c_.spesi()) % 60) + " min", "", [this] { apri_valle(); }, AMBRA}, -1, false);
  bottone(t, LARGO - 122, y + 3, 106, 20, {T("{K} Radio", "{K} Radio"), "", [this] { apri_radio(); }, AMBRA}, -1, false);
  if (piccolo_.misura(r) > LARGO - 330) {                       // due chiamate con nomi lunghi: bastano i luoghi
    r = "KBUG: ";
    for (std::size_t i = 0; i < k.oggi.luoghi.size(); ++i) r += (i ? "; " : "") + luogo(k.oggi.luoghi[i]) + (k.oggi.esiti[i] == Esito::attesa ? "" : k.oggi.esiti[i] == Esito::perso ? " (−)" : " (+)");
  }
  if (const auto& i = c_.stato().invito) { const std::string q = T("21:00 da ", "21:00 at ") + gente(i->chi); piccolo_.scrivi(t, 16, y + 6, q, VERDE); const int px = 16 + piccolo_.misura(q) + 14; piccolo_.scrivi(t, px, y + 6, piccolo_.righe(r, LARGO - 314 - px).front(), SPENTO); return; }
  piccolo_.scrivi(t, 16, y + 6, piccolo_.righe(r, LARGO - 330).front(), SPENTO);
}

void Gioco::pannello(Tela& t) {
  const Stato& s = c_.stato();
  constexpr int Y = 384, H = ALTO - Y;
  // che cosa è successo con l'ultima scelta
  if (s.eventi.size() > visti_ && !c_.filo_aperto() && !c_.interruzione()) {
    std::string e;
    for (std::size_t i = visti_; i < s.eventi.size(); ++i) if (const auto q = riga(s.eventi[i]); !q.empty()) e += (e.empty() ? "" : "  ·  ") + q;
    if (const auto q2 = mattina_dopo(); !q2.empty()) e += (e.empty() ? "" : "  ·  ") + q2;
    const auto r = medio_.righe(e, 920);
    if (!e.empty()) { scena_.velo(t, 31, static_cast<int>(r.size()) * 17 + 10); medio_.paragrafo(t, 16, 36, 920, e, ACQUA); }
  }
  scena_.velo(t, Y, H);
  t.rettangolo(0, Y, LARGO, 1, AMBRA);
  if (c_.in_valle()) striscia_valle(t, Y - 26);

  std::string capo, testo, sotto;
  const Filo* q = c_.filo_aperto();
  const auto cap = "cap." + n(s.giorno);
  if (q) {
    const auto f = "filo." + n(q->chi);
    capo = nome_di(q->chi) + " · " + x(f + ".t");
    testo = q->via < 0 ? x(f + ".ask") : x(f + ".return." + n(q->via));
    sotto = q->via < 0 ? T("Chiamata riservata. Aiuta questo contatto oggi: fra due giorni non dovrai spendere una carica.", "Private call. Help this contact today and you won’t need a charge in two days.")
                       : q->aiutato ? T("Hai mantenuto la promessa.", "You kept your promise.") : T("Due giorni dopo. Nessuno ha mantenuto la promessa.", "Two days later. The promise was not kept.");
  } else if (c_.ricoverato()) {
    capo = T("Risveglio al Melville", "Waking up at Melville"); testo = x("ricovero." + n(c_.diagnosi()));
    sotto = T("Il personale cambia turno. Se esci in tempo puoi ancora difendere la città stamattina.", "The shift is changing. Escape in time to defend the town this morning.");
  } else if (c_.interruzione()) {
    const auto b = "bobina." + n(c_.bobina());
    capo = x(b + ".t"); testo = x(b + ".x");
    sotto = T("Interferenza KBUG. Tre nastri, un uomo salvo e una radio accesa aprono la quarta bobina.", "KBUG interference. Three tapes, one rescue and a live radio unlock the fourth reel.");
  } else if (s.fase == Fase::prova) {
    capo = T("Prova decisiva", "Decisive test"); testo = x("prova." + n(s.atto()));
    sotto = T("Restano le risposte che non hai escluso.", "Only the answers you haven’t ruled out remain.");
  } else if (s.fase == Fase::finale) {
    capo = T("L’ultima scelta", "The final decision"); testo = x(cap + ".x");
    sotto = T("Scegli come affrontare la notte.", "Choose how to face the night.");
  } else {
    capo = x(cap + ".t"); testo = x(cap + ".x"); sotto = richiesta();
  }
  const auto v = voci();
  const bool due = v.size() > 3;
  const int largo = due ? 500 : 530;
  if (s.fase == Fase::giornata && !q && !c_.interruzione() && !c_.ricoverato()) {
    grande_.scrivi(t, 16, Y + 8, capo, AMBRA);
    int y = medio_.paragrafo(t, 16, Y + 36, largo, testo, CREMA, 3) + 5;
    scena_.ritratto(t, 12, ALTO - 74, s.turno().contatto);
    y = std::max(y, ALTO - 66);
    y = medio_.paragrafo(t, 98, y, largo - 82, sotto, ACQUA, 2);
    const int m = c_.danno_previsto();
    const Breccia* b = c_.incursione();
    const std::string dopo = b && b->esito != SOCCORSO_RIUSCITO ? area(b->zona) + " −1" : "";                 // lo sciame che ha sfondato ieri
    medio_.scrivi(t, 98, ALTO - 24, m || !dopo.empty() ? T("Attacco alle 21: ", "Attack at 21:00: ") + (m ? area(s.turno().zona) + " −" + n(m) : "") + (m && !dopo.empty() ? ", " : "") + dopo + (!dopo.empty() || !s.colonia ? "" : s.colonia > 0 ? T(" · colonia in forza", " · strong colony") : T(" · colonia debole", " · weak colony")) : std::string(T("Stasera il raid non passa.", "Tonight’s raid is stopped.")), m || !dopo.empty() ? ROSSO : VERDE);
  } else {
    grande_.scrivi(t, 16, Y + 8, capo, AMBRA);
    const int y = medio_.paragrafo(t, 16, Y + 38, largo, testo, CREMA, 5) + 6;
    medio_.paragrafo(t, 16, std::max(y, ALTO - 40), largo, sotto, ACQUA, 2);
  }
  // le scelte
  scelta_ = std::clamp(scelta_, 0, std::max(0, static_cast<int>(v.size()) - 1));
  const int X = 16 + largo + 16, W = LARGO - X - 16;
  for (int i = 0; i < static_cast<int>(v.size()); ++i) {
    const int w = due ? (W - 8) / 2 : W;
    const int fila = v.size() > 14 ? 8 : v.size() > 12 ? 7 : v.size() > 10 ? 6 : 5, alta = fila == 8 ? 14 : fila == 7 ? 16 : fila == 6 ? 19 : 23;       // nelle mattine piene le voci sono tredici, di rado quindici
    bottone(t, due ? X + i / fila * (w + 8) : X, Y + 10 + (due ? i % fila * alta : i * 34), w, due ? alta - (fila >= 7 ? 1 : 2) : 28, v[static_cast<std::size_t>(i)], i, true);
  }
  if (!v.empty()) piccolo_.paragrafo(t, X, Y + (due ? 126 : 118), W, v[static_cast<std::size_t>(scelta_)].nota, SPENTO, 2);
}

std::vector<Gioco::Segno> Gioco::segni() const {
  const Stato& s = c_.stato();
  if (s.fase != Fase::giornata || c_.filo_aperto() || c_.interruzione() || c_.ricoverato()) return {};
  const auto possibili = c_.scelte();
  const auto solo = [&](std::initializer_list<int> v) { std::vector<int> o; for (const int i : v) if (noto(possibili, i)) o.push_back(i); return o; };
  const Turno& d = s.turno();
  const auto L = [](const auto& a, int i) { return a[static_cast<std::size_t>(i)]; };
  std::vector<Segno> v{{d.luogo, T("Pista", "Lead"), ACQUA, solo({INDAGA})},
                       {L(LUOGO_DISTRETTO, d.zona), T("Raid", "Raid"), ROSSO, solo({PRESIDIA, MIRA, MINA})},
                       {L(LUOGO_CONTATTO, d.contatto), nome_di(d.contatto), VERDE, solo({AIUTA, TELEFONA})},
                       {22, T("Cariche", "Charges"), VIOLA, solo({RIFORNISCI})}};
  if (s.distretti[static_cast<std::size_t>(c_.distretto_debole())] < 4) v.push_back({L(LUOGO_DISTRETTO, c_.distretto_debole()), T("Ripara", "Repair"), BIANCO, solo({RIPARA})});
  return v;
}

void Gioco::titolo(Tela& t, const std::string& s) {
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  t.rettangolo(0, 40, LARGO, 1, AMBRA);
  grande_.scrivi(t, 16, 8, s, AMBRA);
  bottone(t, LARGO - 128, 7, 112, 26, {T("Chiudi", "Close"), "", [this] { vista_ = Vista::scena; }, CREMA}, -1, false);
}

void Gioco::vista_mappa(Tela& t) {
  constexpr int X = 16, Y = 56;
  titolo(t, std::string("Lizard Breath · ") + T("giorno ", "day ") + n(c_.stato().giorno + 1) + ", " + ore(c_.stato().ora));
  scena_.carta(t, X, Y);
  t.cornice(X - 1, Y - 1, 642, 402, BORDO);
  const auto v = segni();
  const auto centro = [&](int l) { const auto& q = a_.luogo(l); return std::pair{X + (q.x0 + q.x1) / 2, Y + (q.y0 + q.y1) / 2}; };
  const auto segna = [&](int cx, int cy, int r, Colore c) { for (int k = 0; k < 4; ++k) t.cornice(cx - r - 1 + k, cy - r - 1 + k, 2 * r + 3 - 2 * k, 2 * r + 3 - 2 * k, k == 0 || k == 3 ? static_cast<Colore>(BUIO) : c); };
  // tutti i luoghi: passandoci sopra si legge nome e orario
  int vicino = -1, meglio = 200;
  for (int l = 1; l < LUOGHI; ++l) {
    const auto& q = a_.luogo(l);
    if (!q.x1) continue;
    const auto [cx, cy] = centro(l);
    t.rettangolo(cx - 2, cy - 2, 5, 5, BUIO); t.rettangolo(cx - 1, cy - 1, 3, 3, BIANCO);
    const int dd = (cx - mx_) * (cx - mx_) + (cy - my_) * (cy - my_);
    if (dd < meglio) { meglio = dd; vicino = l; }
  }
  int i = 0;
  for (const auto& s : v) {
    const auto [cx, cy] = centro(s.luogo);
    segna(cx, cy, 8 + i * 2 + (i == segnato_ ? 2 : 0), s.tinta);
    zone_.push_back({cx - 12, cy - 12, 25, 25, [this, i] { segnato_ = i; }, -1});
    ++i;
  }
  const int px = X + 640 + 20, w = LARGO - px - 16;
  if (v.empty()) medio_.paragrafo(t, px, Y, w, T("Carta in consultazione. Concludi prima la conversazione o la prova.", "For reference only. Finish the conversation or the test first."), SPENTO);
  else {
    segnato_ = std::clamp(segnato_, 0, static_cast<int>(v.size()) - 1);
    int y = Y;
    for (int k = 0; k < static_cast<int>(v.size()); ++k) {
      const auto& s = v[static_cast<std::size_t>(k)];
      if (k == segnato_) t.rettangolo(px - 6, y - 3, w + 12, 40, TASTO_VIVO);
      t.rettangolo(px, y + 3, 10, 10, s.tinta);
      medio_.scrivi(t, px + 18, y, s.nome, CREMA);
      piccolo_.scrivi(t, px + 18, y + 18, luogo(s.luogo), SPENTO);
      zone_.push_back({px - 6, y - 3, w + 12, 40, [this, k] { segnato_ = k; }, -1});
      y += 44;
    }
    const auto& s = v[static_cast<std::size_t>(segnato_)];
    y += 8;
    if (s.scelte.empty()) medio_.paragrafo(t, px, y, w, s.luogo == c_.stato().turno().luogo && !c_.pista_aperta() ? T("La pista si apre alle 15.", "The lead opens at 15:00.") : T("Per oggi qui non c’è altro da fare.", "Nothing more to do here today."), SPENTO);
    for (std::size_t k = 0; k < s.scelte.size(); ++k) {
      const Voce b = voce(s.scelte[k]);
      bottone(t, px, y, w, 26, {n(static_cast<long>(k) + 1) + " " + b.nome, "", [this, f = b.fai] { vista_ = Vista::scena; f(); }, b.tinta}, -1, false);
      y = piccolo_.paragrafo(t, px, y + 30, w, b.nota, SPENTO, 3) + 6;
    }
  }
  std::string r = T("Passa sui luoghi per leggerne il nome. {Frecce} e {Invio}, oppure il mouse.", "Hover over a place to read its name. {Arrows} and {Enter}, or the mouse.");
  if (vicino > 0) {
    const auto& q = a_.luogo(vicino);
    r = luogo(vicino) + " · " + (q.apre == 0 && q.chiude >= 24 ? std::string(T("sempre aperto", "open all day")) : ore(q.apre) + " – " + ore(q.chiude));
    const auto [cx, cy] = centro(vicino);
    segna(cx, cy, 6, BIANCO);
  }
  medio_.scrivi(t, X, Y + 410, r, CREMA);
}

void Gioco::vista_taccuino(Tela& t) {
  const Stato& s = c_.stato();
  titolo(t, T("Taccuino del Doc", "Doc’s notebook"));
  for (int i = 0; i < 5; ++i) {
    const int px = 16 + i * 92;
    scena_.ritratto(t, px + 4, 54, i);
    medio_.al_centro(t, px + 42, 126, nome_di(i), i == s.turno().contatto ? AMBRA : CREMA);
    for (int k = 0; k < 5; ++k) t.rettangolo(px + 19 + k * 9, 146, 7, 7, k < s.fiducia[static_cast<std::size_t>(i)] ? ACQUA : TASTO_VIVO);
  }
  if (c_.episodi() & VALLE) bottone(t, LARGO - 300, 7, 160, 26, {T("{R} Registro", "{R} Logbook"), "", [this] { da_registro_ = Vista::taccuino; vista_ = Vista::registro; }, CREMA}, -1, false);
  if (c_.episodi() & NOTTURNE) bottone(t, LARGO - 472, 7, 160, 26, {T("Uscite notturne", "Nights out"), "", [this] { apri_notti(); }, CREMA}, -1, false);
  int y = 172;
  for (int a = 0; a < 3; ++a) {
    const bool ora = a == s.atto() && s.fase != Fase::conclusa, fatto = a < static_cast<int>(s.prove.size());
    medio_.scrivi(t, 16, y, x("prova." + n(a)), ora ? AMBRA : SPENTO);
    if (fatto) medio_.scrivi(t, 420, y, s.prove[static_cast<std::size_t>(a)] ? T("risolto", "solved") : T("fallito", "failed"), s.prove[static_cast<std::size_t>(a)] ? VERDE : ROSSO);
    y += 20;
    if (a > s.atto()) { piccolo_.scrivi(t, 16, y, T("Nessun indizio ancora.", "No leads yet."), BORDO); y += 34; continue; }
    int px = 16;
    for (int i = 0; i < 5; ++i) {
      const bool no = noto(s.indizi[static_cast<std::size_t>(a)], i);
      const auto c = candidato(a, i);
      t.rettangolo(px, y, 90, 22, no ? NOTTE : TASTO); t.cornice(px, y, 90, 22, no ? static_cast<Colore>(TASTO) : static_cast<Colore>(BORDO));
      piccolo_.al_centro(t, px + 45, y + 4, c, no ? BORDO : CREMA);
      if (no) t.rettangolo(px + 8, y + 11, 74, 1, ROSSO);
      px += 95;
    }
    y += 34;
  }
  medio_.scrivi(t, 16, y + 6, T("Nastri registrati: ", "Tapes recorded: ") + n(c_.nastri()) + "/3", CREMA);
  medio_.scrivi(t, 16, y + 28, T("Notti senza danni: ", "Nights without damage: ") + n(s.notti_salve) + "/15", CREMA);
  if (!s.duelli.empty()) {
    int dx = medio_.scrivi(t, 250, y + 6, T("Sfide con Ice", "Duels with Ice"), CREMA) + 10;
    for (const Duello& d : s.duelli) { t.rettangolo(dx, y + 8, 11, 11, d.esito == ICE_STERZA ? VERDE : d.esito == HAI_CEDUTO ? AMBRA : ROSSO); dx += 15; }
    if (s.lama) medio_.scrivi(t, 250, y + 28, std::string(T("Duello: ", "Knife duel: ")) + (s.lama == LAMA_VINTA ? T("vinto", "won") : s.lama == LAMA_PERSA ? T("perso", "lost") : T("interrotto", "broken up")), s.lama == LAMA_VINTA ? VERDE : s.lama == LAMA_PERSA ? ROSSO : AMBRA);
  }
  if (s.incendio) medio_.scrivi(t, 250, y + 50, std::string(T("Incendio: ", "Fire: ")) + (s.incendio == QUADERNO_SALVO ? T("quaderno salvo", "notebook saved") : s.incendio == FUOCO_SPENTO ? T("spento", "out") : T("perso", "lost")), s.incendio == QUADERNO_SALVO || s.incendio == FUOCO_SPENTO ? VERDE : ROSSO);
  medio_.scrivi(t, 16, y + 50, T("Pellicola: ", "Reel: ") + n(s.seme), CREMA);
  if (!s.voli.empty()) {
    int dx = medio_.scrivi(t, 16, y + 72, T("Voli con Louie", "Flights with Louie"), CREMA) + 10;
    for (const Ricognizione& r : s.voli) { t.rettangolo(dx, y + 74, 11, 11, r.esito == VOLO_RIUSCITO ? VERDE : ROSSO); dx += 15; }
  }
  if (!s.fronti.empty()) {
    int dx = medio_.scrivi(t, 250, y + 72, T("Convogli", "Convoys"), CREMA) + 10;
    for (const Battaglia& b : s.fronti) { t.rettangolo(dx, y + 74, 11, 11, b.esito == CONVOGLIO_SALVO ? VERDE : b.esito == CONVOGLIO_FERITO ? AMBRA : ROSSO); dx += 15; }
  }
  if (!s.brecce.empty()) {
    int dx = medio_.scrivi(t, 378, y + 72, T("Soccorsi", "Rescues"), CREMA) + 10;
    for (const Breccia& b : s.brecce) { t.rettangolo(dx, y + 74, 11, 11, b.esito == SOCCORSO_RIUSCITO ? VERDE : b.esito || b.giorno < s.giorno ? ROSSO : AMBRA); dx += 15; }
  }
  if (const auto p = previsioni(); !p.empty()) {
    std::string r;
    for (const auto& q : p) r += (r.empty() ? "" : " · ") + q;
    medio_.paragrafo(t, 16, y + 94, 440, T("Dal biplano: ", "From the biplane: ") + r, ACQUA, 3);
  }
  // diario, dal più recente
  constexpr int X = 520;
  t.rettangolo(X - 16, 52, 1, ALTO - 66, BORDO);
  medio_.scrivi(t, X, 54, T("Diario", "Log"), AMBRA);
  y = 78;
  seguito_ = 0;
  if (pagine_.back() >= s.eventi.size()) pagine_ = {0};
  for (auto e = s.eventi.rbegin() + static_cast<std::ptrdiff_t>(pagine_.back()); e != s.eventi.rend(); ++e) {
    const auto testo = riga(*e);
    if (testo.empty()) continue;                           // le brevi attese non si scrivono
    const auto r = piccolo_.righe(testo, LARGO - X - 96);
    if (y + static_cast<int>(r.size()) * 15 > ALTO - 12) { seguito_ = static_cast<std::size_t>(e - s.eventi.rbegin()); break; }
    piccolo_.scrivi(t, X, y, n(e->giorno + 1) + T("° ", "  ") + minuti(e->minuto), SPENTO);
    for (const auto& l : r) { piccolo_.scrivi(t, X + 80, y, l, CREMA); y += 15; }
    y += 4;
  }
  if (seguito_) bottone(t, LARGO - 136, 50, 120, 20, {T("↓ Prima", "↓ Earlier"), "", [this] { sfoglia(true); }, CREMA}, -1, false);
  if (pagine_.size() > 1) bottone(t, LARGO - 262, 50, 120, 20, {T("↑ Dopo", "↑ Later"), "", [this] { sfoglia(false); }, CREMA}, -1, false);
  if (s.eventi.empty()) piccolo_.scrivi(t, X, y, T("Pagina bianca.", "Blank page."), SPENTO);
}

void Gioco::vista_aiuto(Tela& t) {
  titolo(t, pagina_aiuto_ == 1 ? T("La valle", "The valley") : pagina_aiuto_ == 2 ? T("Il paese", "The town") : pagina_aiuto_ == 3 ? T("La notte", "The night") : T("Come si gioca", "How to play"));
  bottone(t, LARGO - 316, 7, 176, 26, {pagina_aiuto_ == 0 ? T("{M} La valle", "{M} The valley") : pagina_aiuto_ == 1 ? T("{M} Il paese", "{M} The town") : pagina_aiuto_ == 2 ? T("{M} La notte", "{M} The night") : T("{M} Le regole", "{M} The rules"), "", [this] { pagina_aiuto_ = (pagina_aiuto_ + 1) % 4; }, AMBRA}, -1, false);
  if (pagina_aiuto_ == 1) { aiuto_valle(t); return; }
  if (pagina_aiuto_ == 2) { aiuto_paese(t); return; }
  if (pagina_aiuto_ == 3) { aiuto_notte(t); return; }
  int y = 54;
  for (const char* r : {
         T("Hai quindici giorni, due turni al giorno: alle 9 e alle 15. Alle 21 le formiche attaccano un distretto. Dopo i giorni 5 e 10 la colonia si adatta: più forte se la città è quasi intatta, più debole se è in ginocchio.", "You have fifteen days, two shifts each, at 9:00 and 15:00. At 21:00 the ants attack a district. After days 5 and 10 the colony adapts: a nearly intact town makes it stronger, a battered one weaker."),
         T("Indaga per escludere una risposta. Al termine dei giorni 5, 10 e 15 devi indovinare quella rimasta: chi sbaglia paga con 2 punti del distretto sotto attacco.", "Investigate to rule out answers. After days 5, 10 and 15 you must name the one left: a mistake costs the threatened district 2 points."),
         T("Presidia blocca 1 danno. Mira tu può fermare tutto il raid, se colpisci la formica con tre colpi. Mina la strada spende una carica e non consuma tempo.", "Guard blocks 1 damage. Take aim can stop the whole raid if you hit the ant within three shots. Mine the road spends a charge and takes no time."),
         T("Aiuta chi chiama prima della scadenza e si fiderà di te. Un punto di fiducia vale un indizio al telefono.", "Help callers before the deadline to earn trust. One point of trust buys a lead over the phone."),
         T("Tre volte qualcuno ti farà una proposta, e tornerà due giorni dopo. Tre volte KBUG capterà un’anomalia: registrarla è pericoloso, ma i nastri raccontano qualcosa.", "Three times someone will offer you a deal and return two days later. Three times KBUG will pick up an anomaly: recording it is dangerous, but the tapes tell a story."),
         T("Se una delle prime tre notti fa danni, il quarto giorno ti svegli in ospedale. Le pattuglie si muovono solo quando ti muovi tu, e le torce mostrano dove andranno.", "If one of the first three nights does damage, you wake up in hospital on day four. Patrols move only when you do, and their flashlights show where they are heading."),
         T("Sei mattine Ice ti aspetta per strada. Accetta la sfida, resta nella fascia verde e sterzerà lui.", "On six mornings Ice waits on the road. Accept the challenge, stay in the green band and he will swerve."),
         T("Dopo una corsa Ice ti aspetta al drive-in: schiva l’affondo, para il fendente, poi colpisci.", "After a race Ice waits at the drive-in: dodge the thrust, block the slash, then strike."),
         T("Se Biff ti chiede di esaminare il campione, tieni d’occhio la presa in corto: l’acqua conduce. La schiuma no, ma basta per tre getti.", "If Biff asks you to inspect the sample, mind the shorted outlet: water conducts. Foam doesn’t, but there are only three shots."),
         T("Una volta per atto Louie ti presta il biplano: ogni settore costa carburante, il triplo fra le raffiche.", "Once per act Louie lends you the biplane: every sector costs fuel, three times as much where it gusts."),
         T("Una volta per atto i carri scortano un convoglio: un ordine per turno, prima alla formica con la barra rossa.", "Once per act tanks escort a convoy: one order per turn, starting with the ant under a red bar."),
         T("Se un raid fa danni, o la colonia è in forza, uno sciame può sfondare e tagliare fuori un contatto. Raggiungilo e riportalo al furgone: i razzi attirano le formiche.", "When a raid does damage, or the colony is strong, a swarm may break through and cut off a contact. Reach them and get back to the truck: flares draw the ants away."),
         T("L’ultima notte puoi scendere nel nido: {Frecce} per muoverti, {G} segue la pista, {Spazio} fuoco, {E} agisci, {R} soccorso, {F} getto breve o lungo, {M} carta, {P} pausa.", "On the last night you can enter the nest: {Arrows} to move, {G} follows the trail, {Space} flame, {E} act, {R} rescue, {F} short or long burst, {M} map, {P} pause."),
       }) y = medio_.paragrafo(t, 24, y, 912, r, CREMA) + 3;
  y += 2;
  int colonna = 0;
  for (const auto& [k, d] : std::initializer_list<std::pair<const char*, const char*>>{
         {"1–9", T("scegli", "choose")}, {"{M} / {Tab}", T("mappa della valle", "valley map")}, {"{J}", T("taccuino", "notebook")}, {"{H}", T("guarda la scena", "watch the scene")},
         {"{L}", T("italiano / inglese", "Italian / English")}, {"{F5} / {F9}", T("salva / carica", "save / load")}, {"{F2} / {F3}", T("obiettivi / annali", "achievements / records")}, {"{F4}", T("musica e suoni", "music and sound")}, {"{F8} / {F10}", T("mod / impostazioni", "mods / settings")}, {"{F11}", T("schermo intero", "full screen")}, {"{Esc}", T("menu", "menu")}}) {
    medio_.scrivi(t, 24 + colonna * 280, y, k, AMBRA); medio_.scrivi(t, 98 + colonna * 280, y, d, CREMA);
    if (colonna == 2) y += 20;
    colonna = (colonna + 1) % 3;
  }
}

void Gioco::vista_menu(Tela& t) {
  scena_.velo(t, 0, ALTO);
  const auto v = voci();
  constexpr int W = 340, X = (LARGO - W) / 2;
  grande_.al_centro(t, LARGO / 2, 60, "SEGNALE 57", AMBRA);
  medio_.al_centro(t, LARGO / 2, 92, T("Tributo non ufficiale a It Came from the Desert", "An unofficial tribute to It Came from the Desert"), SPENTO);
  for (int i = 0; i < static_cast<int>(v.size()); ++i) bottone(t, X, 116 + i * (v.size() > 11 ? 30 : 36), W, v.size() > 11 ? 26 : 30, v[static_cast<std::size_t>(i)], i, true);
}

void Gioco::vista_fine(Tela& t) {
  const Stato& s = c_.stato();
  constexpr int X = 90, W = 780;
  if (c_.segreto()) t.rettangolo(X - 24, 44, W + 48, ALTO - 60, NOTTE);      // dietro c'è il registratore: si guarda con H
  else t.velo(X - 24, 44, W + 48, ALTO - 60);
  t.cornice(X - 24, 44, W + 48, ALTO - 60, AMBRA);
  const auto f = "fine." + n(c_.finale());
  grande_.scrivi(t, X, 58, c_.segreto() ? T("La quarta bobina", "The Fourth Reel") : x(f + ".t"), AMBRA);
  medio_.a_destra(t, X + W, 62, T("FINE", "THE END"), SPENTO);
  int y = 96;
  std::string storia = s.spedizione == -1 ? std::string(T("Il collegamento si interrompe nelle gallerie. Sul nastro resta solo il canto della regina.", "The link goes dead underground. Only the queen’s song remains on tape.")) : x(f + ".x");
  if (s.spedizione == 1) {
    storia += s.soccorsi & 1 ? T(" Il minatore del pozzo nove raggiunge il paese. Nella fodera del casco conserva la foto dei figli.", " The miner from shaft nine makes it home. Under his helmet he carries a photo of his children.") : T(" Alla centrale aspettano ancora la chiamata dal pozzo nove.", " Dispatch is still waiting for a call from shaft nine.");
    if (s.soccorsi & 2) storia += T(" A mezzanotte KBUG capta il richiamo del diversivo, trenta metri sotto la sabbia.", " At midnight KBUG picks up the decoy call, a hundred feet below the sand.");
  }
  if (c_.segreto()) y = medio_.paragrafo(t, X, y, W, T("Il minatore monta i tre nastri sulla stessa macchina. Dalla radio sepolta arriva una quarta traccia. È il rumore di un proiettore. Sul muro appare la sala dove siete seduti. In ultima fila, qualcosa cambia la bobina.", "The miner threads all three tapes through one machine. The buried radio picks up a fourth track. A projector rattles. On the wall you see the room you are sitting in. In the back row, something changes the reel."), ACQUA) + 4;
  y = medio_.paragrafo(t, X, y, W, storia, CREMA) + 6;
  if (s.ricovero >= 0) y = medio_.paragrafo(t, X, y, W, s.ricovero == RESTA ? T("Judy ha tenuto il tuo letto libero fino all’alba.", "Judy kept your bed free until dawn.") : s.ricovero == EVASO ? T("Judy ritrova il pass nella cassetta delle lettere.", "Judy finds the pass in her mailbox.") : T("Alla clinica da campo arriva una scatola con il timbro del Melville. Dentro c’è un biglietto di Judy: «La prossima volta, chieda.»", "A box stamped Melville reaches the field clinic. A note from Judy reads, “Next time, just ask.”"), CREMA) + 4;
  if (s.incendio) y = medio_.paragrafo(t, X, y, W, s.incendio == QUADERNO_SALVO ? T("Biff sfoglia il quaderno annerito. Sull’ultima pagina, accanto a una seconda traiettoria, è scritto «Domani».", "Biff opens the scorched notebook. On the last page, beside a second trajectory, someone wrote “Tomorrow”.")
      : s.incendio == FUOCO_SPENTO ? T("Fra le ceneri del soggiorno è rimasto un solo negativo. Mostra una seconda scia nel cielo.", "One negative survived the living-room fire. It shows a second streak in the sky.") : T("Judy apre la finestra del reparto. Per la prima volta da giorni non sente odore di fumo.", "Judy opens the ward window. For the first time in days she smells no smoke."), CREMA) + 4;
  if (s.lama) y = medio_.paragrafo(t, X, y, W, s.lama == LAMA_VINTA ? T("Ken trova Ice davanti al drive-in. Sta facendo passare i superstiti dal cancello di servizio, uno alla volta.", "Ken finds Ice at the drive-in, letting survivors through the service gate one at a time.")
      : s.lama == LAMA_PERSA ? T("Il braccialetto del Melville è ancora al tuo polso. Sul retro Judy ha scritto il numero di casa.", "You still wear the Melville bracelet. Judy wrote her home number on the back.") : T("Al drive-in riparte il proiettore. In prima fila due posti restano vuoti.", "The projector starts again. Two seats in the front row stay empty."), CREMA) + 4;
  else if (!s.duelli.empty()) {
    const auto vinte = std::count_if(s.duelli.begin(), s.duelli.end(), [](const Duello& d) { return d.esito == ICE_STERZA; });
    y = medio_.paragrafo(t, X, y, W, T("Sfide vinte contro Ice: ", "Duels won against Ice: ") + n(vinte) + "/" + n(static_cast<long>(s.duelli.size())) + ". " + (vinte >= 3 ? T("Al drive-in, Ice usa i fari per proiettare un messaggio sul telo: «Stavolta guidi tu, Doc.»", "At the drive-in, Ice flashes a message on the screen: “You drive this time, Doc.”") : T("Sul sedile del camion trovi due biglietti per il drive-in.", "On the truck seat you find two drive-in tickets.")), CREMA) + 4;
  }
  if (const auto rese = std::count_if(s.voli.begin(), s.voli.end(), [](const Ricognizione& r) { return r.esito == VOLO_RIUSCITO; }); !s.voli.empty())
    y = medio_.paragrafo(t, X, y, W, rese >= 3 ? T("Louie ha appeso tre lastre nell’hangar. In ognuna c’è l’ombra di un secondo aereo.", "Louie hung three plates in the hangar. Each one shows the shadow of a second plane.") : rese ? T("Louie tiene una tua lastra nel cruscotto del biplano.", "Louie keeps one of your plates on the biplane’s dashboard.") : T("Louie sta ancora togliendo sabbia dal motore del biplano.", "Louie is still cleaning sand out of the biplane’s engine."), CREMA) + 4;
  if (!s.fronti.empty()) y = medio_.paragrafo(t, X, y, W, T("Sul retro della foto il sergente ha segnato i convogli rientrati senza perdite: ", "On the back of the photo the sergeant tallied the convoys that returned without losses: ") + n(std::count_if(s.fronti.begin(), s.fronti.end(), [](const Battaglia& b) { return b.esito == CONVOGLIO_SALVO; })) + "/" + n(static_cast<long>(s.fronti.size())) + ".", CREMA) + 4;
  if (!s.brecce.empty()) {
    std::string firme;
    for (const Breccia& b : s.brecce) if (b.esito == SOCCORSO_RIUSCITO && firme.find(nome_di(b.chi)) == std::string::npos) firme += (firme.empty() ? "" : ", ") + nome_di(b.chi);
    y = medio_.paragrafo(t, X, y, W, firme.empty() ? std::string(T("Il sedile del camion è rimasto vuoto.", "The truck seat stayed empty.")) : T("Sul sedile del camion restano le firme di chi hai salvato lungo la strada: ", "On the truck seat are the signatures of those you rescued on the road: ") + firme + ".", CREMA) + 4;
  }
  if (s.nettuno.trovata) y = medio_.paragrafo(t, X, y, W, T("Jackie spedisce allo Star il registro delle pattuglie di suo padre. Firma col proprio nome.", "Jackie sends her father’s patrol log to the Star. She signs her own name."), CREMA) + 2;
  else if (s.nettuno.via) y = medio_.paragrafo(t, X, y, W, T("Sulla corriera per la costa c’è un posto prenotato a nome di Jackie. Parte vuoto.", "There is a seat on the coast bus booked in Jackie’s name. It leaves empty."), CREMA) + 2;
  std::string amici, persi;
  for (int i = 0; i < 5; ++i) if (s.fiducia[static_cast<std::size_t>(i)] > 0) amici += (amici.empty() ? "" : ", ") + nome_di(i);
  for (int i = 0; i < 3; ++i) if (!s.distretti[static_cast<std::size_t>(i)]) persi += (persi.empty() ? "" : ", ") + area(i);
  y = medio_.paragrafo(t, X, y, W, amici.empty() ? std::string(T("Nessuno risponde alla radio.", "No one answers the radio.")) : T("Alla radio rispondono: ", "On the radio: ") + amici + ".", ACQUA) + 2;
  if (!persi.empty()) y = medio_.paragrafo(t, X, y, W, T("Distretti perduti: ", "Districts lost: ") + persi + ".", ROSSO) + 2;
  y += 6;
  int posti = 0;                                       // le storie chiuse, due per riga
  const auto chiuse = std::count_if(s.fili.begin(), s.fili.end(), [](const Filo& q) { return q.risposta == 0 || q.risposta == 1; });
  const bool stretto = y + (static_cast<int>(chiuse) + 1) / 2 * 74 > ALTO - 86;             // nel finale segreto lo spazio può mancare: niente ritratti
  for (const Filo& q : s.fili) if (q.risposta == 0 || q.risposta == 1) {
    if (stretto) { y = medio_.paragrafo(t, X, y, W, x("filo." + n(q.chi) + ".credit." + n(q.risposta)), CREMA, 2); continue; }
    const int cx = X + posti % 2 * 396, cy = y + posti / 2 * 74;
    scena_.ritratto(t, cx, cy, q.chi);
    medio_.paragrafo(t, cx + 84, cy + 3, 300, x("filo." + n(q.chi) + ".credit." + n(q.risposta)), CREMA, 4);
    ++posti;
  }
  y += (posti + 1) / 2 * 74;
  medio_.scrivi(t, X, ALTO - 84, T("Notti senza danni: ", "Nights without damage: ") + n(s.notti_salve) + "/15    " + T("Nastri: ", "Tapes: ") + n(c_.nastri()) + "/3    " + T("Pellicola: ", "Reel: ") + n(s.seme) + (s.contea.partito ? T("    Luoghi: ", "    Sites: ") + n(static_cast<long>(s.contea.visti.size())) + T("/36    Emergenze: ", "/36    Emergencies: ") + n(s.contea.aiuti) : ""), SPENTO);
  const auto v = voci();
  const int passo = v.size() > 3 ? 196 : 260;
  for (int i = 0; i < static_cast<int>(v.size()); ++i) bottone(t, X + i * passo, ALTO - 62, passo - 12, 30, v[static_cast<std::size_t>(i)], i, true);
}

void Gioco::disegna(Tela& t, Tavolozza& p, float frazione) {
  zone_.clear();
  zone_di_ = schermata(); zone_in_pausa_ = pausa_;
  const Quadro q = quadro();
  aggiorna_sigle();
  scena_.colori(p, q);
  if (foglio_ == Foglio::regole) vista_regole(t);
  else if (foglio_ == Foglio::mod) vista_mod(t);
  else if (foglio_ == Foglio::studio) vista_studio(t, p);
  else if (nido_) disegna_nido(t, p, frazione);
  else if (fuga_) disegna_reparto(t, p, frazione);
  else if (sfida_) disegna_sfida(t, p, frazione);
  else if (duello_) disegna_duello(t, p);
  else if (foglietto_ >= 0) disegna_nettuno(t);
  else if (capitolo_ >= 0) disegna_incendio(t, p);
  else if (tappa_ >= 0) disegna_volo(t, p, frazione);
  else if (schiera_ >= 0) disegna_fronte(t, p);
  else if (rientro_ >= 0) disegna_ritorno(t, p, frazione);
  else switch (vista_) {
    case Vista::mappa: if (c_.in_valle()) vista_valle(t); else vista_mappa(t); break;
    case Vista::registro: vista_registro(t); break;
    case Vista::paese: vista_paese(t, p); break;
    case Vista::notti: vista_notti(t); break;
    case Vista::musica: vista_musica(t); break;
    case Vista::annali: vista_annali(t); break;
    case Vista::medaglie: vista_medaglie(t, p); break;
    case Vista::radio: scena_.disegna(t, q); vista_radio(t); break;
    case Vista::elmer: scena_.disegna(t, q); vista_elmer(t); break;
    case Vista::taccuino: vista_taccuino(t); break;
    case Vista::aiuto: vista_aiuto(t); break;
    case Vista::scena: case Vista::menu: case Vista::prove:
      if (vista_ == Vista::scena && c_.stato().visita) { disegna_casa(t, p); break; }
      if (vista_ == Vista::scena && c_.stato().notte) { disegna_notte(t, p); break; }
      scena_.disegna(t, q);
      if (vista_ != Vista::scena) { vista_menu(t); break; }
      if (mira_) {
        scena_.velo(t, ALTO - 40, 40);
        medio_.scrivi(t, 16, ALTO - 28, T("Colpisci la formica. Colpi: ", "Hit the ant. Shots: ") + n(colpi_) + T("   Clic o {Spazio} per sparare", "   Click or {Space} to fire"), CREMA);
        const int g = opzione(Impostazioni::mirino), b = 24 * g, v = 12 * g;
        for (const int d : {-1, 1}) {
          t.rettangolo(mx_ + (d > 0 ? v : -v - b), my_ - g, b, 2 * g + 1, BUIO); t.rettangolo(mx_ + (d > 0 ? v : -v - b), my_ - g + 1, b, 2 * g - 1, ACQUA);
          t.rettangolo(mx_ - g, my_ + (d > 0 ? v : -v - b), 2 * g + 1, b, BUIO); t.rettangolo(mx_ - g + 1, my_ + (d > 0 ? v : -v - b), 2 * g - 1, b, ACQUA);
        }
        t.rettangolo(mx_ - 1, my_ - 1, 3, 3, ROSSO);
        break;
      }
      barra(t);
      if (nascosto_) break;
      if (c_.stato().fase == Fase::conclusa) vista_fine(t);
      else pannello(t);
      break;
  }
  for (const auto& [k, c] : mod_.tinte()) p[static_cast<std::size_t>(CREMA + k)] = c;
  annuncio(t, p);
  if (quadri_ && opzione(Impostazioni::contaquadri)) { const std::string s = n(quadri_); t.rettangolo(LARGO - 36, ALTO - 16, 36, 16, BUIO); piccolo_.a_destra(t, LARGO - 4, ALTO - 15, s, quadri_ < 25 ? ROSSO : VERDE); }
  if (avviso_t_) {
    const int w = std::min(LARGO, medio_.misura(avviso_) + 32);
    t.rettangolo((LARGO - w) / 2, 250, w, 32, TASTO); t.cornice((LARGO - w) / 2, 250, w, 32, AMBRA);
    medio_.al_centro(t, LARGO / 2, 258, avviso_, BIANCO);
  }
}
