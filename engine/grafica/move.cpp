#include "grafica/move.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace grafica {

Attore::Attore(const Archivio& a, const std::string& nome) : f_(&a.pellicola(nome)) {
  for (const auto& r : f_->risorse) immagini_.push_back(r.empty() ? nullptr : &a.immagine(r));
  ricomincia();
}

Posa Attore::nuova(int id, int z) const {
  Posa p;
  p.id = id;
  p.z = z;
  if (id < static_cast<int>(immagini_.size()) && immagini_[static_cast<std::size_t>(id)]) p.maschera = immagini_[static_cast<std::size_t>(id)]->maschera;
  return p;
}

void Attore::ricomincia() { radice_ = nuova(f_->entrata, 0); }

void Attore::parti(int traccia) { radice_ = nuova(static_cast<int>(immagini_.size()) + traccia, 0); }

void Attore::batti(Posa& o, double x, double y, const Disegna& d, int fondo) {
  if (fondo > 15) throw std::runtime_error("MovE: ciclo");
  const int n = static_cast<int>(immagini_.size());
  const auto& ops = f_->tracce.at(static_cast<std::size_t>(o.id - n));
  if (o.attesa > 0) --o.attesa;
  for (int limite = 512; !o.attesa && o.pc < ops.size();) {
    if (!limite--) throw std::runtime_error("MovE: giro infinito");
    const auto [id, parola, a, b, c, e, z, g] = ops[o.pc++];
    (void)g;
    const int op = parola & 255, chiave = id << 8 | parola >> 8;
    const auto fisso = [](int alto, int basso) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(alto) << 16 | static_cast<std::uint32_t>(basso)) / 65536.0; };
    const double X = fisso(a, b), Y = fisso(c, e);
    const auto qui = std::find_if(o.figli.begin(), o.figli.end(), [&](const auto& k) { return k.first == chiave; });
    Posa* k = qui == o.figli.end() ? nullptr : qui->second.get();
    switch (op) {
      case 1: {
        if (!k) { o.figli.emplace_back(chiave, std::make_unique<Posa>()); k = o.figli.back().second.get(); }
        *k = nuova(id, static_cast<std::int16_t>(z));
        k->x = X; k->y = Y;
        break;
      }
      case 2: if (k) o.figli.erase(qui); break;
      case 3: o.figli.clear(); break;
      case 4: if (k) { k->vx = X; k->vy = Y; } break;
      case 5: if (k && z) { k->vx = (X - k->x) / z; k->vy = (Y - k->y) / z; k->ax = k->ay = 0; } break;
      case 6: if (k) { k->ax = X; k->ay = Y; } break;
      case 8: o.attesa = std::max(1, a); break;
      case 14: o.pc = 0; break;
      case 16: if (k) k->maschera = static_cast<std::uint32_t>(a) << 16 | static_cast<std::uint32_t>(b); break;
      case 18: if (k) { k->sx = a; k->sy = c; } break;
      case 19: if (k) { k->w = a; k->h = c; } break;
      case 22: o.pc = static_cast<std::size_t>(a); break;
      default: break;
    }
  }
  std::vector<Posa*> ordine;
  for (auto& k : o.figli) ordine.push_back(k.second.get());
  std::stable_sort(ordine.begin(), ordine.end(), [](const Posa* p, const Posa* q) { return p->z < q->z; });
  for (Posa* k : ordine) {
    if (k->id >= n) batti(*k, x + k->x, y + k->y, d, fondo + 1);
    else if (const Immagine* i = immagini_[static_cast<std::size_t>(k->id)])
      d(*k, *i, static_cast<int>(std::floor(x + k->x + 0.5)) - i->ox, static_cast<int>(std::floor(y + k->y + 0.5)) - i->oy);
    k->vx += k->ax; k->vy += k->ay; k->x += k->vx; k->y += k->vy;
  }
}

void dipingi(std::vector<std::uint8_t>& quadro, const Posa& k, const Immagine& s, int x, int y) {
  const int w = std::min({k.w.value_or(s.w), s.w - k.sx, 320 - x}), h = std::min({k.h.value_or(s.h), s.h - k.sy, 200 - y});
  for (int j = std::max(0, -y); j < h; ++j) for (int i = std::max(0, -x); i < w; ++i) {
    const int v = s.px[static_cast<std::size_t>((j + k.sy) * s.w + i + k.sx)];
    if (v == s.chiave) continue;
    unsigned c = 0;
    for (unsigned p = 0; p < 5; ++p) { const unsigned ix = k.maschera >> (p * 4) & 15; c |= (ix == 13 ? 1u : ix < 8 ? static_cast<unsigned>(v) >> ix & 1u : 0u) << p; }
    quadro[static_cast<std::size_t>((y + j) * 320 + x + i)] = static_cast<std::uint8_t>(c);
  }
}

void componi(Attore& a, std::vector<std::uint8_t>& quadro, int x0, int y0) {
  a.passo([&](const Posa& k, const Immagine& s, int x, int y) { dipingi(quadro, k, s, x, y); }, x0, y0);
}

std::vector<std::uint8_t> triplica(const std::vector<std::uint8_t>& px, int w, int h) {
  std::vector<std::uint8_t> o(px.size() * 9);
  const auto p = [&](int x, int y) { return px[static_cast<std::size_t>(std::clamp(y, 0, h - 1) * w + std::clamp(x, 0, w - 1))]; };
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const auto A = p(x - 1, y - 1), B = p(x, y - 1), C = p(x + 1, y - 1), D = p(x - 1, y), E = p(x, y), F = p(x + 1, y), G = p(x - 1, y + 1), H = p(x, y + 1), I = p(x + 1, y + 1);
    std::array<std::uint8_t, 9> q;
    q.fill(E);
    if (B != H && D != F) {
      if (D == B) q[0] = D;
      if ((D == B && E != C) || (B == F && E != A)) q[1] = B;
      if (B == F) q[2] = F;
      if ((D == B && E != G) || (D == H && E != A)) q[3] = D;
      if ((B == F && E != I) || (H == F && E != C)) q[5] = F;
      if (D == H) q[6] = D;
      if ((D == H && E != I) || (H == F && E != G)) q[7] = H;
      if (H == F) q[8] = F;
    }
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) o[static_cast<std::size_t>((y * 3 + j) * w * 3 + x * 3 + i)] = q[static_cast<std::size_t>(j * 3 + i)];
  }
  return o;
}

}  // namespace grafica
