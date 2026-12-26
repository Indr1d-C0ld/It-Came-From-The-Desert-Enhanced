#include "app/mod.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>
#include <stdexcept>

#include "app/ingresso.hpp"
#include "app/medaglie.hpp"
#include "app/musica.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"
#include "nucleo/pacco.hpp"

namespace fs = std::filesystem;
using namespace grafica;
using Due = Mod::Due;

namespace {
constexpr std::size_t UNO = 32u << 20, TUTTI = 256u << 20, QUANTI = 2000;
const nucleo::Pacco::Limiti LIMITI{QUANTI, UNO, TUTTI};
std::size_t u(int i) { return static_cast<std::size_t>(i); }

struct Guaio : std::runtime_error {
  Due d;
  Guaio(std::string it, std::string en) : std::runtime_error(it), d{std::move(it), std::move(en)} {}
};
std::string prendi(const fs::path& p) {
  std::error_code e;
  if (fs::file_size(p, e) > UNO || e) throw Guaio("è troppo grande o non si legge", "is too big or can’t be read");
  std::ifstream f(p, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}
bool metti(const fs::path& p, const std::string& s) {            // prima il file nuovo per intero, poi il cambio di nome
  std::error_code e;
  fs::create_directories(p.parent_path(), e);
  const fs::path nuovo = p.string() + ".nuovo";
  { std::ofstream f(nuovo, std::ios::binary); f.write(s.data(), static_cast<std::streamsize>(s.size())); if (!f.flush()) return false; }
  fs::rename(nuovo, p, e);
  return !e;
}
std::string pulisci(std::string s) {
  while (!s.empty() && (s.back() == ' ' || s.back() == '\r' || s.back() == '\t')) s.pop_back();
  std::size_t i = 0; while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
  return s.substr(i);
}
std::vector<std::string> taglia(const std::string& s, char c) {
  std::vector<std::string> v(1);
  for (const char q : s) if (q == c) v.emplace_back(); else v.back() += q;
  return v;
}
// Le righe di un file di testo, col loro numero, senza commenti né righe vuote
std::vector<std::pair<int, std::string>> righe(const std::string& s) {
  std::vector<std::pair<int, std::string>> v;
  std::istringstream f(s.starts_with("\xef\xbb\xbf") ? s.substr(3) : s);
  int n = 0;
  for (std::string r; std::getline(f, r);) { ++n; if (!r.empty() && r.back() == '\r') r.pop_back(); if (!pulisci(r).empty() && r[0] != '#') v.emplace_back(n, r); }
  return v;
}
bool sigla_buona(const std::string& s) { return s.size() >= 2 && s.size() <= 32 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; }) && s[0] != '-' && s != "cestino"; }
std::uint32_t le(const std::string& b, std::size_t p, int n) {
  if (p + u(n) > b.size()) throw Guaio("è troncato", "is truncated");
  std::uint32_t v = 0;
  for (int i = n; i--;) v = v << 8 | static_cast<std::uint8_t>(b[p + u(i)]);
  return v;
}
void sc(std::string& s, std::uint32_t v, int n) { for (; n--; v >>= 8) s += static_cast<char>(v & 255); }
struct Onda { int hz = 0, canali = 1; std::vector<std::int16_t> v; };
Onda da_wav(const std::string& b) {
  if (b.size() < 44 || b.compare(0, 4, "RIFF") || b.compare(8, 4, "WAVE")) throw Guaio("non è un file WAV", "is not a WAV file");
  Onda o; int bit = 0;
  for (std::size_t p = 12; p + 8 <= b.size();) {
    const std::string n = b.substr(p, 4);
    const std::size_t q = le(b, p + 4, 4);
    if (n == "fmt ") {
      const auto tipo = le(b, p + 8, 2);
      o.canali = static_cast<int>(le(b, p + 10, 2)); o.hz = static_cast<int>(le(b, p + 12, 4)); bit = static_cast<int>(le(b, p + 22, 2));
      if (tipo != 1 && tipo != 0xfffe) throw Guaio("deve essere PCM, senza compressione", "must be uncompressed PCM");
      if ((bit != 8 && bit != 16) || o.canali < 1 || o.canali > 2 || o.hz < 4000 || o.hz > 96000) throw Guaio("servono 8 o 16 bit, uno o due canali, da 4000 a 96000 Hz", "needs 8 or 16 bits, one or two channels, 4000 to 96000 Hz");
    } else if (n == "data") {
      if (!bit) throw Guaio("manca la descrizione del formato", "has no format description");
      const std::size_t fine = std::min(b.size(), p + 8 + q);
      for (std::size_t i = p + 8; i + u(bit / 8) <= fine; i += u(bit / 8)) o.v.push_back(static_cast<std::int16_t>(bit == 8 ? (static_cast<std::uint8_t>(b[i]) - 128) * 256 : static_cast<std::int16_t>(le(b, i, 2))));
      break;
    }
    p += 8 + q + (q & 1);
  }
  o.v.resize(o.v.size() / u(o.canali) * u(o.canali));
  if (o.v.empty()) throw Guaio("è vuoto", "is empty");
  return o;
}
std::string wav(int hz, int canali, int bit, const std::string& dati) {
  std::string s = "RIFF"; sc(s, static_cast<std::uint32_t>(36 + dati.size()), 4); s += "WAVEfmt "; sc(s, 16, 4); sc(s, 1, 2); sc(s, static_cast<std::uint32_t>(canali), 2); sc(s, static_cast<std::uint32_t>(hz), 4);
  sc(s, static_cast<std::uint32_t>(hz * canali * bit / 8), 4); sc(s, static_cast<std::uint32_t>(canali * bit / 8), 2); sc(s, static_cast<std::uint32_t>(bit), 2); s += "data"; sc(s, static_cast<std::uint32_t>(dati.size()), 4);
  return s + dati + (dati.size() & 1 ? std::string(1, '\0') : "");
}
std::string n(long v) { return std::to_string(v); }
}  // namespace

const std::array<std::array<const char*, 3>, Catalogo::GENERI>& Catalogo::generi() {
  static const std::array<std::array<const char*, 3>, GENERI> v{{{"testi", "Parole", "Words"}, {"immagini", "Immagini", "Pictures"}, {"suoni", "Suoni", "Sounds"}, {"musica", "Musica", "Music"}, {"obiettivi", "Obiettivi", "Achievements"},
      {"colori", "Colori", "Colors"}, {"regole", "Orari e strade", "Hours and roads"}, {"caratteri", "Caratteri", "Fonts"}}};
  return v;
}
const std::array<std::array<const char*, 3>, 13>& Catalogo::nomi_tinte() {
  static const std::array<std::array<const char*, 3>, 13> v{{{"testo", "il testo", "text"}, {"spento", "il testo secondario", "secondary text"}, {"titolo", "titoli e scelta", "titles and selection"}, {"acqua", "azzurro: attivo", "cyan: active"}, {"rosso", "pericolo", "danger"},
      {"pagina", "il fondo delle pagine", "page background"}, {"buio", "il fondo più scuro", "darkest background"}, {"bordo", "i bordi", "borders"}, {"verde", "va bene", "all good"}, {"bianco", "la scritta scelta", "selected text"}, {"tasto", "i pulsanti", "buttons"},
      {"tasto-vivo", "il pulsante scelto", "selected button"}, {"viola", "Elmer e i segreti", "Elmer and secrets"}}};
  return v;
}

std::vector<std::string> Mod::cose() const {
  std::vector<std::string> v;
  for (const auto& [k, q] : testi) v.push_back("testi/" + k);
  for (const auto& [k, q] : immagini) v.push_back("immagini/" + k);
  for (const auto& [k, q] : suoni) v.push_back(k);
  for (const auto& [k, q] : brani) v.push_back("musica/" + k);
  for (const auto& [k, q] : tinte) v.push_back(std::string("colori/") + Catalogo::nomi_tinte()[u(k)][0]);
  for (const auto& [k, q] : orari) v.push_back("regole/luogo " + std::to_string(k));
  for (const auto& [k, q] : caratteri) v.push_back("caratteri/" + k);
  if (strade) v.emplace_back("regole/strade");
  return v;
}

// ---- Immagini ------------------------------------------------------------------------------------------------------

std::string Catalogo::bmp(const Immagine& i) {
  const std::size_t largo = u(i.w + 3) / 4 * 4;
  std::string s = "BM";
  sc(s, static_cast<std::uint32_t>(54 + 1024 + largo * u(i.h)), 4); sc(s, 0, 4); sc(s, 54 + 1024, 4); sc(s, 40, 4); sc(s, static_cast<std::uint32_t>(i.w), 4); sc(s, static_cast<std::uint32_t>(i.h), 4); sc(s, 1, 2); sc(s, 8, 2); sc(s, 0, 4);
  sc(s, static_cast<std::uint32_t>(largo * u(i.h)), 4); sc(s, 2835, 4); sc(s, 2835, 4); sc(s, 256, 4); sc(s, 0, 4);
  for (std::size_t c = 0; c < 256; ++c) {
    const bool sua = c * 3 + 2 < i.colori.size();                // senza colori suoi: una scala di grigi, contano solo i numeri
    for (const std::size_t k : {2u, 1u, 0u}) s += static_cast<char>(sua ? i.colori[c * 3 + k] : i.colori.empty() ? static_cast<std::uint8_t>(std::min<std::size_t>(255, c * 8)) : c == 255 ? 255 : 0);
    s += '\0';
  }
  for (int y = i.h; y--;) { s.append(reinterpret_cast<const char*>(i.px.data()) + u(y) * u(i.w), u(i.w)); s.append(largo - u(i.w), '\0'); }
  return s;
}

Immagine Catalogo::da_bmp(const std::string& b, const Immagine& come) {
  if (b.size() < 54 || b.compare(0, 2, "BM")) throw Guaio("non è un file BMP", "is not a BMP file");
  const std::size_t da = le(b, 10, 4), testa = le(b, 14, 4);
  const int w = static_cast<std::int32_t>(le(b, 18, 4)), hh = static_cast<std::int32_t>(le(b, 22, 4)), h = hh < 0 ? -hh : hh;
  if (le(b, 28, 2) != 8 || le(b, 30, 4) != 0) throw Guaio("deve avere una tavolozza (8 bit), senza compressione", "must be indexed (8 bits), uncompressed");
  if (w != come.w || h != come.h) throw Guaio("è " + n(w) + " × " + n(h) + ", deve essere " + n(come.w) + " × " + n(come.h), "is " + n(w) + " × " + n(h) + ", must be " + n(come.w) + " × " + n(come.h));
  const std::size_t largo = u(w + 3) / 4 * 4, quanti = le(b, 46, 4) ? std::min<std::size_t>(256, le(b, 46, 4)) : 256;
  if (da > b.size() || largo * u(h) > b.size() - da || 14 + testa + quanti * 4 > b.size()) throw Guaio("è troncato", "is truncated");
  Immagine i = come;
  int massimo = come.colori.empty() ? 31 : static_cast<int>(come.colori.size() / 3) - 1;
  for (const auto v : come.px) massimo = std::max(massimo, int{v});                                   // certi originali usano numeri oltre la loro tavolozza
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const auto v = static_cast<std::uint8_t>(b[da + largo * u(hh < 0 ? y : h - 1 - y) + u(x)]);
    if (v > massimo && v != come.chiave) throw Guaio("usa il colore numero " + n(v) + ": quelli ammessi vanno da 0 a " + n(massimo), "uses color number " + n(v) + ": allowed ones go from 0 to " + n(massimo));
    i.px[u(y) * u(w) + u(x)] = v;
  }
  for (std::size_t c = 0; c < come.colori.size() / 3 && c < quanti; ++c) for (const std::size_t k : {0u, 1u, 2u}) i.colori[c * 3 + k] = static_cast<std::uint8_t>(b[14 + testa + c * 4 + 2 - k]);
  return i;
}

// ---- Cercare e leggere ---------------------------------------------------------------------------------------------

Catalogo::Catalogo(std::string dati, std::string comprese, std::string casa) : dati_(std::move(dati)), comprese_(std::move(comprese)), casa_(std::move(casa)), estratti_(Ingresso::estratti(dati_, casa_)), archivio_(estratti_ + "/risorse.bin"), testi_(estratti_ + "/testi.tsv") {
  for (const auto& [k, i] : archivio_->immagini()) nomi_immagini_.push_back(k);
  for (const auto& [k, s] : archivio_->suoni()) nomi_suoni_.push_back(k);
  for (const auto& [k, t] : testi_->tutti()) { const std::string g = k.substr(0, k.find('.')); if (gruppi_testi_.empty() || gruppi_testi_.back() != g) gruppi_testi_.push_back(g); }
  { std::ifstream f(dati_ + "/obiettivi.tsv"); for (std::string r; std::getline(f, r);) if (r.starts_with("@\t")) categorie_.push_back(taglia(r, '\t')[1]); }
  cerca(comprese_, true);
  if (!casa_.empty()) cerca(casa_ + "/mod", false);
  leggi_ordine();
  for (Mod& m : m_) {
    try { leggi(m); } catch (const Guaio& g) { m.errori.push_back(g.d); } catch (const std::exception& e) { m.errori.push_back({e.what(), e.what()}); }
  }
  if (!casa_.empty()) if (std::ifstream f(casa_ + "/mod/in_carico.txt"); f) { std::getline(f, colpevoli_); if (colpevoli_.empty()) colpevoli_ = "?"; std::error_code e; f.close(); fs::remove(casa_ + "/mod/in_carico.txt", e); }
  for (Mod& m : m_) m.attiva = m.accesa && m.errori.empty() && colpevoli_.empty();
  for (bool ancora = true; ancora;) {                            // chi ha bisogno di una mod ferma si ferma anche lei
    ancora = false;
    for (Mod& m : m_) if (m.attiva) for (const auto& r : m.richiede) if (const int j = trova(r); j < 0 || !m_[u(j)].attiva) { m.attiva = false; ancora = true; m.perche = {"le serve la mod «" + r + "»", "it needs the mod “" + r + "”"}; break; }
  }
  if (attive() && !casa_.empty()) {
    std::string s; for (const Mod& m : m_) if (m.attiva) s += (s.empty() ? "" : ", ") + m.id;
    segnato_ = metti(casa_ + "/mod/in_carico.txt", s + "\n");
  }
  applica();
}

void Catalogo::scampato() { if (segnato_) { std::error_code e; fs::remove(casa_ + "/mod/in_carico.txt", e); segnato_ = false; } }
int Catalogo::attive() const { return static_cast<int>(std::count_if(m_.begin(), m_.end(), [](const Mod& m) { return m.attiva; })); }
int Catalogo::trova(const std::string& id) const { for (std::size_t i = 0; i < m_.size(); ++i) if (m_[i].id == id) return static_cast<int>(i); return -1; }

void Catalogo::cerca(const std::string& radice, bool compresa) {
  std::error_code e;
  std::vector<fs::path> v;
  for (fs::directory_iterator i(radice, e), fine; !e && i != fine; i.increment(e)) if (i->is_directory(e) && !i->is_symlink(e) && fs::exists(i->path() / "mod.txt", e)) v.push_back(i->path());
  std::sort(v.begin(), v.end());
  for (const auto& p : v) {
    Mod m;
    m.id = p.filename().string(); m.cartella = p.string(); m.compresa = compresa;
    if (m.id == "cestino") continue;
    if (const int j = trova(m.id); j >= 0) m_[u(j)] = std::move(m); else m_.push_back(std::move(m));                     // una propria con lo stesso nome prende il posto di quella compresa
  }
}

void Catalogo::leggi(Mod& m) const {
  if (!sigla_buona(m.id)) throw Guaio("la cartella deve chiamarsi con minuscole, cifre e trattini, da 2 a 32", "the folder name must be lowercase letters, digits and hyphens, 2 to 32");
  m.nome = {m.id, m.id};
  for (const auto& [k, r] : righe(prendi(fs::path(m.cartella) / "mod.txt"))) {
    const auto e = r.find('=');
    const auto male = [&](const std::string& it, const std::string& en) { m.errori.push_back({"mod.txt:" + n(k) + ": " + it, "mod.txt:" + n(k) + ": " + en}); };
    if (e == std::string::npos) { male("serve «chiave = valore»", "expected “key = value”"); continue; }
    const std::string c = pulisci(r.substr(0, e)), v = pulisci(r.substr(e + 1));
    if (utf8(v).size() > (c.starts_with("desc") ? 600u : 60u)) { male("troppo lungo", "too long"); continue; }
    if (c == "nome") { m.nome[0] = v; if (m.nome[1] == m.id) m.nome[1] = v; }
    else if (c == "name") m.nome[1] = v;
    else if (c == "autore") m.autore = v;
    else if (c == "versione") m.versione = v;
    else if (c == "descrizione") { m.descrizione[0] = v; if (m.descrizione[1].empty()) m.descrizione[1] = v; }
    else if (c == "description") m.descrizione[1] = v;
    else if (c == "richiede") { for (const auto& q : taglia(v, ',')) if (!pulisci(q).empty()) m.richiede.push_back(pulisci(q)); }
    else male("parola sconosciuta: " + c, "unknown key: " + c);
  }
  const Carattere lettere(dati_ + "/caratteri/t16.psf");
  std::error_code e;
  std::vector<fs::path> file;
  std::size_t tutti = 0;
  for (fs::recursive_directory_iterator i(m.cartella, e), fine; !e && i != fine; i.increment(e)) {
    if (i->is_symlink(e)) { m.avvisi.push_back({i->path().filename().string() + ": i collegamenti non si seguono", i->path().filename().string() + ": links are not followed"}); continue; }
    if (!i->is_regular_file(e)) continue;
    file.push_back(i->path()); tutti += i->file_size(e);
    if (file.size() > QUANTI || tutti > TUTTI) throw Guaio("troppi file, o troppo grandi: al massimo 2000 e 256 MB", "too many files, or too big: 2000 and 256 MB at most");
  }
  std::sort(file.begin(), file.end());
  m.file = file.size();
  for (const auto& p : file) {
    const std::string rel = fs::relative(p, m.cartella, e).generic_string(), est = p.extension().string();
    const auto barra = rel.find('/');
    if (rel == "mod.txt" || (barra == std::string::npos && (est == ".md" || est == ".txt"))) continue;
    const std::string dove = rel.substr(0, barra), nome = barra == std::string::npos ? "" : rel.substr(barra + 1, rel.size() - barra - 1 - est.size());
    const auto male = [&](int riga, const std::string& it, const std::string& en) { const std::string t = rel + (riga ? ":" + n(riga) : "") + ": "; if (m.errori.size() < 40) m.errori.push_back({t + it, t + en}); };
    const auto piano = [&](int riga, const std::string& it, const std::string& en) { const std::string t = rel + (riga ? ":" + n(riga) : "") + ": "; if (m.avvisi.size() < 40) m.avvisi.push_back({t + it, t + en}); };
    try {
      if (dove == "testi" && est == ".tsv") {
        for (const auto& [k, r] : righe(prendi(p))) {
          const auto c = taglia(r, '\t');
          if (c.size() != 3) { male(k, "servono tre colonne separate da tabulatori: chiave, italiano, inglese", "expected three tab-separated columns: key, Italian, English"); continue; }
          if (!testi_->ha(c[0])) { male(k, "il gioco non ha un testo «" + c[0] + "»", "the game has no text called “" + c[0] + "”"); continue; }
          if (c[1].empty() || c[2].empty()) { male(k, "manca una delle due lingue", "one of the two languages is missing"); continue; }
          for (std::size_t l = 0; l < 2; ++l) {
            for (const char32_t q : utf8(c[l + 1])) if (q < 32 || !lettere.ha(q)) { piano(k, "una lettera che i caratteri del gioco non hanno: si vedrà «?»", "a letter the game’s fonts lack: it will show as “?”"); break; }
            const std::size_t prima = utf8(testi_->tutti().at(c[0])[l]).size(), ora = utf8(c[l + 1]).size();
            if (ora > prima * 3 / 2 + 24) piano(k, "molto più lungo dell’originale (" + n(static_cast<long>(ora)) + " lettere invece di " + n(static_cast<long>(prima)) + "): può venire tagliato", "much longer than the original (" + n(static_cast<long>(ora)) + " letters instead of " + n(static_cast<long>(prima)) + "): it may be cut");
          }
          m.testi[c[0]] = {c[1], c[2]};
        }
      } else if (dove == "immagini" && est == ".bmp") {
        if (!archivio_->immagini().contains(nome)) male(0, "il gioco non ha un’immagine con questo nome", "the game has no picture by this name");
        else m.immagini[nome] = da_bmp(prendi(p), archivio_->immagine(nome));
      } else if (dove == "suoni" && est == ".wav") {
        if (!archivio_->suoni().contains("suono/" + nome)) { male(0, "il gioco non ha un suono con questo nome", "the game has no sound by this name"); continue; }
        const Onda o = da_wav(prendi(p));
        if (o.v.size() / u(o.canali) > u(o.hz) * 30) throw Guaio("dura più di 30 secondi", "is longer than 30 seconds");
        Suono s; s.hz = o.hz;
        for (std::size_t i = 0; i + u(o.canali) <= o.v.size(); i += u(o.canali)) { int q = o.v[i]; if (o.canali == 2) q = (q + o.v[i + 1]) / 2; s.pcm.push_back(static_cast<std::uint8_t>(std::clamp(q / 256 + 128, 0, 255))); }
        m.suoni["suono/" + nome] = std::move(s);
      } else if (dove == "musica" && est == ".wav") {
        if (Musica::numero(nome) < 0) { male(0, "il gioco non ha un brano con questo nome", "the game has no piece by this name"); continue; }
        const Onda o = da_wav(prendi(p));
        std::string b; sc(b, static_cast<std::uint32_t>(o.hz), 4); sc(b, static_cast<std::uint32_t>(o.canali), 1);
        for (const auto v : o.v) sc(b, static_cast<std::uint16_t>(v), 2);
        m.brani[nome] = {b.begin(), b.end()};
      } else if (dove == "obiettivi" && est == ".tsv") {
        const std::string t = prendi(p);
        const std::size_t base = Medaglie(dati_ + "/obiettivi.tsv", *archivio_).elenco().size(), con = Medaglie(dati_ + "/obiettivi.tsv", *archivio_, {{rel, t}}).elenco().size();
        m.quanti_obiettivi += static_cast<int>(con) - static_cast<int>(base);
        m.obiettivi.emplace_back(rel, t);
      } else if (dove == "colori" && est == ".txt") {
        for (const auto& [k, r] : righe(prendi(p))) {
          std::istringstream q(r); std::string c, v; q >> c >> v;
          const auto i = std::find_if(nomi_tinte().begin(), nomi_tinte().end(), [&](const auto& t) { return t[0] == c; });
          if (i == nomi_tinte().end()) { male(k, "colore sconosciuto: " + c, "unknown color: " + c); continue; }
          if (v.size() != 7 || v[0] != '#' || v.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) { male(k, "il colore si scrive #rrggbb", "write the color as #rrggbb"); continue; }
          m.tinte[static_cast<int>(i - nomi_tinte().begin())] = static_cast<std::uint32_t>(std::strtoul(v.c_str() + 1, nullptr, 16));
        }
      } else if (dove == "regole" && est == ".txt") {
        for (const auto& [k, r] : righe(prendi(p))) {
          std::istringstream q(r.substr(0, r.find('#'))); std::string c, resto; int a = 0, da = 0, fino = 0;
          q >> c;
          if (c == "strade") { if (!(q >> a) || a < 50 || a > 200 || q >> resto) male(k, "«strade» vuole un numero da 50 a 200", "“strade” takes a number from 50 to 200"); else m.strade = a; }
          else if (c == "luogo") {
            if (!(q >> a >> da >> fino) || q >> resto) male(k, "si scrive «luogo numero apre chiude»", "write “luogo number opens closes”");
            else if (a < 1 || a >= nucleo::LUOGHI || !archivio_->orari().posti[u(a)].visibile) male(k, "il luogo " + n(a) + " non è sulla carta", "place " + n(a) + " is not on the map");
            else if (da < 0 || da > 23 || fino < 1 || fino > 26 || (fino > da && fino - da < 4) || (fino <= da && fino > 6)) male(k, "l’apertura va da 0 a 23, la chiusura fino a 26, con almeno quattro ore in mezzo; oltre mezzanotte si può scrivere 1–6", "opening is 0 to 23, closing up to 26, with at least four hours between; past midnight you may write 1–6");
            else m.orari[a] = {da, fino};
          } else male(k, "parola sconosciuta: " + c, "unknown word: " + c);
        }
      } else if (dove == "caratteri" && est == ".psf") {
        if (nome != "t14" && nome != "t16" && nome != "t24") { male(0, "i caratteri si chiamano t14, t16 e t24", "fonts are called t14, t16 and t24"); continue; }
        const Carattere c(p.string()), base(dati_ + "/caratteri/" + nome + ".psf");
        if (c.w() != base.w() || c.h() != base.h()) throw Guaio("è " + n(c.w()) + " × " + n(c.h()) + ", deve essere " + n(base.w()) + " × " + n(base.h()), "is " + n(c.w()) + " × " + n(c.h()) + ", must be " + n(base.w()) + " × " + n(base.h()));
        for (char32_t q = 32; q < 127; ++q) if (!c.ha(q)) throw Guaio("mancano delle lettere semplici", "some plain letters are missing");
        m.caratteri[nome] = p.string();
      } else piano(0, "il gioco non lo usa", "the game doesn’t use it");
    } catch (const Guaio& g) { male(0, g.d[0], g.d[1]); } catch (const std::exception& x) { male(0, x.what(), x.what()); }
  }
  if (m.testi.empty() && m.immagini.empty() && m.suoni.empty() && m.brani.empty() && m.obiettivi.empty() && m.tinte.empty() && !m.regole() && m.caratteri.empty() && m.errori.empty()) m.avvisi.push_back({"È ancora vuota.", "It is still empty."});
}

void Catalogo::applica() {
  std::map<int, std::array<int, 2>> orari; int strade = 0;
  for (Mod& m : m_) {
    if (m.attiva) {
      for (const auto& [k, t] : m.testi) testi_->cambia(k, t);
      for (const auto& [k, i] : m.immagini) archivio_->cambia(k, i);
      for (const auto& [k, s] : m.suoni) archivio_->cambia(k, s);
      for (const auto& [k, b] : m.brani) archivio_->aggiungi("wav/" + k, b);
      for (const auto& [k, c] : m.tinte) tinte_[k] = c;
      for (const auto& [k, c] : m.caratteri) caratteri_[k] = c;
      for (const auto& [k, o] : m.orari) orari[k] = o;
      if (m.strade) strade = m.strade;
    }
    for (auto& [k, i] : m.immagini) { i.px.clear(); i.px.shrink_to_fit(); }                          // adesso bastano i nomi
    for (auto& [k, s] : m.suoni) { s.pcm.clear(); s.pcm.shrink_to_fit(); }
    for (auto& [k, b] : m.brani) { b.clear(); b.shrink_to_fit(); }
  }
  for (const auto& [k, o] : orari) archivio_->orario(k, o[0], o[1]);
  if (strade) archivio_->strade(strade);
}

std::string Catalogo::regole_attive() const {
  std::map<int, std::array<int, 2>> o; int s = 0;
  for (const Mod& m : m_) if (m.attiva) { for (const auto& [k, v] : m.orari) o[k] = v; if (m.strade) s = m.strade; }
  if (o.empty() && (!s || s == 100)) return "";
  std::string t = "strade " + n(s ? s : 100);
  for (const auto& [k, v] : o) t += ";" + n(k) + " " + n(v[0]) + " " + n(v[1]);
  std::ostringstream h; h << std::hex << nucleo::crc32(t);
  return h.str();
}

std::string Catalogo::carattere(const std::string& nome) const { const auto i = caratteri_.find(nome); return i == caratteri_.end() ? dati_ + "/caratteri/" + nome + ".psf" : i->second; }
std::vector<std::pair<std::string, std::string>> Catalogo::obiettivi_in_piu() const { std::vector<std::pair<std::string, std::string>> v; for (const Mod& m : m_) if (m.attiva) for (const auto& [f, t] : m.obiettivi) v.emplace_back(m.id + "/" + f, t); return v; }

std::vector<std::string> Catalogo::coperte(std::size_t i) const {
  std::vector<std::string> v;
  const auto mie = m_[i].cose();
  for (std::size_t j = i + 1; j < m_.size(); ++j) if (m_[j].attiva) { const auto sue = m_[j].cose(); const std::set<std::string> s(sue.begin(), sue.end()); for (const auto& c : mie) if (s.contains(c)) v.push_back(c + " ← " + m_[j].id); }
  return v;
}

// ---- Accendere, spostare, togliere ---------------------------------------------------------------------------------

void Catalogo::leggi_ordine() {
  if (casa_.empty()) return;
  std::ifstream f(casa_ + "/mod/ordine.txt");
  std::vector<Mod> v;
  for (std::string r; std::getline(f, r);) {
    if (r.size() < 3 || (r[0] != '+' && r[0] != '-')) continue;
    if (const int i = trova(pulisci(r.substr(1))); i >= 0) { m_[u(i)].accesa = r[0] == '+'; v.push_back(std::move(m_[u(i)])); m_.erase(m_.begin() + i); }
  }
  for (Mod& m : m_) v.push_back(std::move(m));
  m_ = std::move(v);
}

void Catalogo::scrivi_ordine() const {
  if (casa_.empty()) return;
  std::string s = "# Le mod, dalla prima all’ultima: se due cambiano la stessa cosa vince quella più in basso. + accesa, - spenta\n";
  for (const Mod& m : m_) s += std::string(m.accesa ? "+ " : "- ") + m.id + "\n";
  metti(casa_ + "/mod/ordine.txt", s);
}

Due Catalogo::accendi(std::size_t i) {
  Mod& m = m_[i];
  if (!m.accesa && !m.errori.empty()) return {"Ha degli errori: prima vanno corretti", "It has errors: fix them first"};
  m.accesa = !m.accesa;
  std::string anche;
  if (m.accesa) {
    std::vector<std::string> da = m.richiede;
    for (std::size_t k = 0; k < da.size() && k < 100; ++k) if (const int j = trova(da[k]); j >= 0 && !m_[u(j)].accesa) { m_[u(j)].accesa = true; anche += (anche.empty() ? "" : ", ") + m_[u(j)].nome[0]; da.insert(da.end(), m_[u(j)].richiede.begin(), m_[u(j)].richiede.end()); }
  }
  scrivi_ordine();
  if (!m.accesa) return {"Spenta: " + m.nome[0], "Off: " + m.nome[1]};
  return {"Accesa: " + m.nome[0] + (anche.empty() ? "" : ", con " + anche), "On: " + m.nome[1] + (anche.empty() ? "" : ", with " + anche)};
}

bool Catalogo::sposta(std::size_t i, int verso) {
  const std::size_t j = verso < 0 ? i - 1 : i + 1;
  if (j >= m_.size()) return false;                              // anche sotto zero
  std::swap(m_[i], m_[j]);
  scrivi_ordine();
  return true;
}

std::string Catalogo::in_cestino(const std::string& cartella) const {
  std::error_code e;
  const fs::path c = fs::path(casa_) / "mod" / "cestino";
  fs::create_directories(c, e);
  const std::time_t t = std::time(nullptr);
  std::array<char, 32> b{}; std::strftime(b.data(), b.size(), "%Y%m%d-%H%M%S", std::localtime(&t));
  for (int k = 0; k < 100; ++k) {
    const fs::path q = c / (fs::path(cartella).filename().string() + "-" + b.data() + (k ? "-" + n(k) : ""));
    if (fs::exists(q, e)) continue;
    fs::rename(cartella, q, e);
    return e ? "" : q.string();
  }
  return "";
}

Due Catalogo::cestina(std::size_t i) {
  if (m_[i].compresa) return {"È compresa col gioco: si può solo spegnere", "It comes with the game: you can only switch it off"};
  const Due nome = m_[i].nome;
  if (in_cestino(m_[i].cartella).empty()) return {"Non riesco a spostarla nel cestino", "Could not move it to the bin"};
  m_.erase(m_.begin() + static_cast<std::ptrdiff_t>(i));
  scrivi_ordine();
  return {nome[0] + " è in mod/cestino: per riaverla basta riportare lì fuori la sua cartella", nome[1] + " is in mod/cestino: move its folder back out to restore it"};
}

std::string Catalogo::crea() {
  if (casa_.empty()) return "";
  std::error_code e;
  for (int k = 1; k < 1000; ++k) {
    const std::string id = "mia-mod" + (k > 1 ? "-" + n(k) : "");
    const fs::path p = fs::path(casa_) / "mod" / id;
    if (trova(id) >= 0 || fs::exists(p, e)) continue;
    const std::string s = "# La carta d’identità della mod. La sigla è il nome della cartella: minuscole, cifre e trattini.\nnome = La mia mod" + (k > 1 ? " " + n(k) : "") + "\nname = My mod" + (k > 1 ? " " + n(k) : "") +
        "\nautore = \nversione = 1.0\ndescrizione = Che cosa cambia, in una o due frasi.\ndescription = What it changes, in a sentence or two.\n# richiede = altra-mod, un’altra-ancora\n";
    return metti(p / "mod.txt", s) ? id : "";
  }
  return "";
}

Due Catalogo::esporta(std::size_t i) const {
  if (casa_.empty()) return {"Qui non si può scrivere", "Can’t write here"};
  const Mod& m = m_[i];
  if (!m.errori.empty()) return {"Ha degli errori: prima vanno corretti", "It has errors: fix them first"};
  nucleo::Pacco p;
  std::error_code e;
  for (fs::recursive_directory_iterator k(m.cartella, e), fine; !e && k != fine; k.increment(e)) if (k->is_regular_file(e) && !k->is_symlink(e)) {
    const std::string rel = fs::relative(k->path(), m.cartella, e).generic_string();
    if (nucleo::percorso_sicuro(rel)) try { p.voci.push_back({m.id + "/" + rel, prendi(k->path())}); } catch (const Guaio& g) { return {rel + ": " + g.d[0], rel + ": " + g.d[1]}; }
  }
  const std::string dove = casa_ + "/esportate/" + m.id + (m.versione.empty() || m.versione.find_first_not_of("0123456789.") != std::string::npos ? "" : "-" + m.versione) + ".segnale57";
  if (p.voci.empty() || !metti(dove, p.zip())) return {"Non riesco a scrivere il pacco", "Could not write the package"};
  return {"Scritto " + dove, "Wrote " + dove};
}

Due Catalogo::installa(const std::string& percorso) {
  if (casa_.empty()) return {"Qui non si può scrivere", "Can’t write here"};
  std::error_code e;
  const fs::path prova = fs::path(casa_) / "mod" / "cestino" / "in-prova";
  fs::remove_all(prova, e);
  const auto via = [&](Due d) { std::error_code x; fs::remove_all(prova, x); return d; };
  try {
    std::string id;
    if (fs::is_directory(percorso, e)) {
      if (!fs::exists(fs::path(percorso) / "mod.txt", e)) return {"In quella cartella non c’è un mod.txt", "There is no mod.txt in that folder"};
      const fs::path vera = fs::canonical(percorso, e);
      id = vera.filename().string();
      if (vera.string().starts_with(fs::weakly_canonical(fs::path(casa_) / "mod", e).string())) return {"È già al suo posto", "It is already in place"};
      std::size_t quanti = 0, tutti = 0;
      for (fs::recursive_directory_iterator k(vera, e), fine; !e && k != fine; k.increment(e)) if (k->is_regular_file(e) && !k->is_symlink(e)) {
        if (++quanti > QUANTI || (tutti += k->file_size(e)) > TUTTI) return via({"Troppi file, o troppo grandi", "Too many files, or too big"});
        const std::string rel = fs::relative(k->path(), vera, e).generic_string();
        if (!nucleo::percorso_sicuro(rel) || !metti(prova / rel, prendi(k->path()))) return via({"Non riesco a copiare " + rel, "Could not copy " + rel});
      }
    } else {
      const auto p = nucleo::Pacco::apri(prendi(percorso), LIMITI);
      std::string cima;                                          // la cartella che contiene tutto, oppure niente
      for (const auto& v : p.voci) if (v.nome == "mod.txt" || (v.nome.ends_with("/mod.txt") && std::count(v.nome.begin(), v.nome.end(), '/') == 1)) cima = v.nome.substr(0, v.nome.size() - 7);
      if (std::none_of(p.voci.begin(), p.voci.end(), [&](const auto& v) { return v.nome == cima + "mod.txt"; })) return {"In quel pacco non c’è un mod.txt", "There is no mod.txt in that package"};
      id = cima.empty() ? fs::path(percorso).stem().string() : cima.substr(0, cima.size() - 1);
      for (const auto& v : p.voci) if (v.nome.starts_with(cima)) if (!metti(prova / v.nome.substr(cima.size()), v.dati)) return via({"Non riesco a scrivere", "Could not write"});
    }
    if (!sigla_buona(id)) return via({"La cartella della mod ha un nome non ammesso: " + id, "The mod’s folder has a name that is not allowed: " + id});
    const fs::path posto = fs::path(casa_) / "mod" / id;
    const bool prima = fs::exists(posto, e);
    if (prima && in_cestino(posto.string()).empty()) return via({"Non riesco a togliere la versione di prima", "Could not move the previous version"});
    fs::rename(prova, posto, e);
    if (e) return via({"Non riesco a metterla al suo posto", "Could not put it in place"});
    return prima ? Due{"Aggiornata " + id + ": quella di prima è nel cestino", "Updated " + id + ": the previous one is in the bin"} : Due{"Installata " + id + ": adesso si può accendere", "Installed " + id + ": you can switch it on now"};
  } catch (const Guaio& g) { return via(g.d); } catch (const std::exception& x) { return via({x.what(), x.what()}); }
}

// ---- Studiare il gioco ---------------------------------------------------------------------------------------------

std::vector<std::string> Catalogo::nomi(Genere g) const {
  std::vector<std::string> v;
  switch (g) {
    case testi: return gruppi_testi_;
    case immagini: return nomi_immagini_;
    case suoni: for (const auto& s : nomi_suoni_) v.push_back(s.substr(6)); break;
    case musica: for (const auto& b : Musica::brani()) v.emplace_back(b.nome); break;
    case obiettivi: return categorie_;
    case colori: v = {"interfaccia"}; break;
    case regole: v = {"valle"}; break;
    case caratteri: v = {"t14", "t16", "t24"}; break;
    default: break;
  }
  return v;
}

Due Catalogo::copia(const std::string& id, Genere g, const std::string& nome) {
  const int i = trova(id);
  const fs::path radice = i >= 0 ? fs::path(m_[u(i)].cartella) : fs::path(casa_) / "mod" / id;
  if (casa_.empty() || (i >= 0 && m_[u(i)].compresa)) return {"Si copia solo in una mod propria", "You can only copy into a mod of your own"};
  std::string file = generi()[g][0], testo;
  try {
    if (!originali_) originali_.emplace(estratti_ + "/risorse.bin");                             // non quelli già cambiati da una mod
    const Archivio& a = *originali_;
    if (g == testi) {
      const Testi t(estratti_ + "/testi.tsv");
      file += "/" + nome + ".tsv"; testo = "# chiave, italiano, inglese, separati da tabulatori. Le righe che non si cambiano si possono togliere.\n";
      for (const auto& [k, v] : t.tutti()) if (k.substr(0, k.find('.')) == nome) testo += k + "\t" + v[0] + "\t" + v[1] + "\n";
    } else if (g == immagini) { file += "/" + nome + ".bmp"; testo = bmp(a.immagine(nome)); }
    else if (g == suoni) { const Suono& s = a.suoni().at("suono/" + nome); file += "/" + nome + ".wav"; testo = wav(s.hz, 1, 8, {s.pcm.begin(), s.pcm.end()}); }
    else if (g == musica) {
      Musica m(a);
      m.suona(Musica::numero(nome), Musica::amiga, 1);
      std::string d; std::array<float, 1920> q{};
      for (int k = 0; k < 150 * 50 && !m.finito(); ++k) { m.genera(q.data(), 960); for (const float v : q) sc(d, static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(std::clamp(v, -1.f, 1.f) * 32767))), 2); }
      file += "/" + nome + ".wav"; testo = wav(Musica::HZ, 2, 16, d);
    } else if (g == obiettivi) {
      const auto k = static_cast<std::size_t>(std::find(categorie_.begin(), categorie_.end(), nome) - categorie_.begin());
      std::ifstream f(dati_ + "/obiettivi.tsv"); int c = -1;
      for (std::string r; std::getline(f, r);) { if (r.starts_with("@\t")) ++c; if (c < 0 ? r.starts_with("#") : c == static_cast<int>(k)) testo += r + "\n"; }
      file += "/categoria-" + n(static_cast<long>(k) + 1) + ".tsv";
    } else if (g == colori) {
      constexpr std::array<const char*, 13> T{"ffeccb", "b7a08c", "ffb660", "7fe6d3", "ff7050", "191522", "0b0912", "6d4c5c", "9fdc7c", "ffffff", "2c2536", "573a4c", "c8a8f0"};
      file += "/interfaccia.txt"; testo = "# nome #rrggbb\n";
      for (std::size_t k = 0; k < T.size(); ++k) testo += std::string("# ") + nomi_tinte()[k][1] + "\n" + nomi_tinte()[k][0] + " #" + T[k] + "\n";
    } else if (g == regole) {
      const Testi t(estratti_ + "/testi.tsv");
      file += "/valle.txt"; testo = "# strade PERCENTO: quanto durano i viaggi, da 50 a 200\nstrade 100\n# luogo NUMERO APRE CHIUDE: 0 25 è sempre aperto\n";
      for (int k = 1; k < nucleo::LUOGHI; ++k) if (a.orari().posti[u(k)].visibile) testo += "luogo " + n(k) + " " + n(a.luogo(k).apre) + " " + n(a.luogo(k).chiude) + "   # " + t("luogo." + n(k)) + "\n";
    } else { file += "/" + nome + ".psf"; testo = prendi(dati_ + "/caratteri/" + nome + ".psf"); }
  } catch (const Guaio& q) { return q.d; } catch (const std::exception& e) { return {e.what(), e.what()}; }
  std::error_code e;
  if (fs::exists(radice / file, e)) return {"C’è già: " + file + " non è stato toccato", "Already there: " + file + " was left alone"};
  if (!metti(radice / file, testo)) return {"Non riesco a scrivere " + file, "Could not write " + file};
  return {"Copiato in " + id + "/" + file, "Copied to " + id + "/" + file};
}
