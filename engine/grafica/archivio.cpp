#include "grafica/archivio.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace grafica {
namespace {
struct Lettore {
  const std::vector<std::uint8_t>& b;
  std::size_t p = 0, fine;
  const std::uint8_t* prendi(std::size_t n) {
    if (n > fine - p) throw std::runtime_error("risorse.bin rovinato: rilanciare engine/strumenti/estrai.mjs");
    p += n;
    return b.data() + p - n;
  }
  int u8() { return *prendi(1); }
  int u16() { const auto* q = prendi(2); return q[0] | q[1] << 8; }
  int s16() { return static_cast<std::int16_t>(u16()); }
  std::uint32_t u32() { const auto a = static_cast<std::uint32_t>(u16()); return a | static_cast<std::uint32_t>(u16()) << 16; }
  std::string stringa() { const auto n = static_cast<std::size_t>(u16()); const auto* q = prendi(n); return {q, q + n}; }
  std::vector<std::uint8_t> byte(std::size_t n) { const auto* q = prendi(n); return {q, q + n}; }
};
}  // namespace

Archivio::Archivio(const std::string& file) {
  std::ifstream f(file, std::ios::binary);
  if (!f) throw std::runtime_error("manca " + file + ": lanciare node engine/strumenti/estrai.mjs");
  const std::vector<std::uint8_t> b{std::istreambuf_iterator<char>(f), {}};
  Lettore t{b, 0, b.size()};
  if (t.byte(4) != std::vector<std::uint8_t>{'S', 'G', '5', '7'}) throw std::runtime_error(file + ": formato sconosciuto");
  for (auto quante = t.u32(); quante--;) {
    const int tipo = t.u8();
    const std::string nome = t.stringa();
    const std::size_t n = t.u32(), da = t.p;
    t.prendi(n);
    Lettore l{b, da, da + n};
    if (tipo == 1) {
      Immagine i;
      i.w = l.u16(); i.h = l.u16(); i.ox = l.s16(); i.oy = l.s16(); i.chiave = l.s16(); i.maschera = l.u32();
      i.colori = l.byte(static_cast<std::size_t>(l.u8()) * 3);
      i.px = l.byte(static_cast<std::size_t>(i.w) * static_cast<std::size_t>(i.h));
      immagini_.emplace(nome, std::move(i));
    } else if (tipo == 2) {
      Pellicola q;
      for (int k = l.u16(); k--;) q.risorse.push_back(l.stringa());
      q.entrata = l.u16();
      q.tracce.resize(static_cast<std::size_t>(l.u16()));
      for (auto& tr : q.tracce) { tr.resize(static_cast<std::size_t>(l.u16())); for (auto& op : tr) for (int& v : op) v = l.u16(); }
      pellicole_.emplace(nome, std::move(q));
    } else if (tipo == 3) {
      Suono s;
      s.hz = static_cast<int>(l.u32());
      s.pcm = l.byte(n - 4);
      suoni_.emplace(nome, std::move(s));
    } else if (tipo == 4) {
      for (auto& g : orari_.giorni) for (auto& u : g) for (int& v : u) v = l.s16();
    } else if (tipo == 5) {
      for (auto& u : luoghi_) for (int* v : {&u.fondo, &u.x0, &u.y0, &u.x1, &u.y1, &u.apre, &u.chiude}) *v = l.u16();
      for (std::size_t i = 0; i < luoghi_.size(); ++i) { const Luogo& u = luoghi_[i]; orari_.posti[i] = {(u.x0 + u.x1 + 1) / 2, (u.y0 + u.y1 + 1) / 2, u.apre, u.chiude, u.x1 > 0}; }
    } else if (tipo == 6) {
      auto& g = nidi_.grotte.at(static_cast<std::size_t>(nome.back() - '0'));
      for (int& v : g.punti) v = static_cast<int>(l.u32());
      g.caselle = l.byte(1850);
      const auto bit = l.byte(16650);
      g.aperto.resize(nucleo::GN);
      for (std::size_t i = 0; i < g.aperto.size(); ++i) g.aperto[i] = bit[i >> 3] >> (7 - i % 8) & 1;
      g.buchi.resize(static_cast<std::size_t>(l.u16()));
      for (int& v : g.buchi) v = l.u16();
    } else if (tipo == 7) {
      nidi_.svolte = l.byte(256);
      nidi_.nascita = l.byte(288);
    } else if (tipo == 8) {
      terra_.mondo = l.byte(nucleo::VN);
      terra_.disegni = l.byte(static_cast<std::size_t>(l.u16()));
      terra_.tessere.resize(terra_.disegni.size() * 400);
      for (auto& v : terra_.tessere) v = static_cast<std::uint16_t>(l.u16());
    } else if (tipo == 9) {
      for (auto& r : orari_.minuti) for (int& v : r) v = l.u16();
    } else if (tipo == 10) {
      auto& v = segni_[nome];
      while (l.p < l.fine) v.push_back(l.u16());
    } else if (tipo == 11) {
      grezzi_.emplace(nome, l.byte(n));
    }
  }
  if (nidi_.svolte.empty() || terra_.mondo.empty() || !orari_.minuti[1][2] || segni_.empty() || grezzi_.empty()) throw std::runtime_error(file + ": mancano i formicai, la valle, le strade, i ritratti o la musica, rilanciare engine/strumenti/estrai.mjs");
  nidi_.prepara();
}

void Archivio::orario(int luogo, int apre, int chiude) {
  const auto i = static_cast<std::size_t>(luogo);
  luoghi_.at(i).apre = orari_.posti.at(i).apre = apre;
  luoghi_.at(i).chiude = orari_.posti.at(i).chiude = chiude;
}

void Archivio::strade(int percento) {
  for (auto& r : orari_.minuti) for (int& v : r) if (v) v = std::max(5, (v * percento + 250) / 500 * 5);      // a cinque minuti per volta, come gli originali
}

Testi::Testi(const std::string& file) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error("manca " + file + ": lanciare node engine/strumenti/estrai.mjs");
  for (std::string r; std::getline(f, r);) {
    const auto a = r.find('\t'), b = r.find('\t', a + 1);
    if (b == std::string::npos) throw std::runtime_error(file + ": riga senza traduzione: " + r);
    t_[r.substr(0, a)] = {r.substr(a + 1, b - a - 1), r.substr(b + 1)};
  }
}

const std::string& Testi::operator()(const std::string& chiave) const {
  const auto i = t_.find(chiave);
  if (i == t_.end()) throw std::runtime_error("testo mancante: " + chiave);
  return i->second[italiano ? 0 : 1];
}

}  // namespace grafica
