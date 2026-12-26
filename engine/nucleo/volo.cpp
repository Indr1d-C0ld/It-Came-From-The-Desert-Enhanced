#include "nucleo/volo.hpp"

#include <algorithm>
#include <cstdlib>

#include "nucleo/incendio.hpp"

namespace nucleo {

namespace {
std::size_t u(int i) { return static_cast<std::size_t>(i); }
constexpr int LONTANO = 65535;
}  // namespace

Volo::Volo(const Terra& terra, std::uint32_t seme, int capitolo, bool libero) : seme_(seme), libero_(libero), carta_(terra.mondo) {
  // il seme dice quanti passi ha già fatto la sequenza casuale originale quando si apre la carta
  auto a = parole();
  int i = 0;
  const auto tira = [&] {
    i = (i + 56) % 57;
    auto& p = a[u((i + 7) % 57)];
    p = static_cast<std::uint16_t>(p + a[u(i)]);
    return p % 4;
  };
  for (std::uint32_t n = 0; n < seme; ++n) tira();
  for (auto& c : carta_) c = static_cast<std::uint8_t>(c ? c - 1 : 127 + tira());
  std::vector<int> possibili;
  for (int p = 0; p < VN; ++p) if (!terra.mondo[u(p)] && distanza(BASE, p) == 6 + capitolo) possibili.push_back(p);
  s_.posto = BASE;
  s_.scia = {BASE};
  s_.bersaglio = possibili[(static_cast<std::size_t>(seme) * 31 + u(capitolo) * 17) % possibili.size()];
  s_.serbatoio = s_.capacita = rotte(BASE)[u(s_.bersaglio)] * 2 + costo(BASE) - costo(s_.bersaglio) + 2;
}

int Volo::vicino(int p, int verso) {
  if (verso < 0 || verso > 3 || (verso == est && p % VL == VL - 1) || (verso == ovest && p % VL == 0)) return -1;
  const int q = p + PASSO[u(verso)];
  return q < 0 || q >= VN ? -1 : q;
}

int Volo::distanza(int a, int b) { return std::abs(a % VL - b % VL) + std::abs(a / VL - b / VL); }

std::vector<int> Volo::rotte(int da) const {
  std::vector<int> d(u(VN), LONTANO);
  std::vector<std::vector<int>> coda{{da}};
  d[u(da)] = 0;
  for (std::size_t k = 0; k < coda.size(); ++k) for (std::size_t j = 0; j < coda[k].size(); ++j) {
    const int p = coda[k][j];
    if (d[u(p)] != static_cast<int>(k)) continue;
    for (int v = 0; v < 4; ++v) {
      const int q = vicino(p, v);
      if (q < 0) continue;
      const int c = static_cast<int>(k) + costo(q);
      if (c >= d[u(q)]) continue;
      d[u(q)] = c;
      if (coda.size() <= u(c)) coda.resize(u(c) + 1);
      coda[u(c)].push_back(q);
    }
  }
  return d;
}

int Volo::consiglio(int meta) const {
  if (meta == s_.posto) return -1;
  const auto d = rotte(meta);
  int k = -1, meglio = LONTANO;
  for (int v = 0; v < 4; ++v) if (const int q = vicino(s_.posto, v); q >= 0 && d[u(q)] < meglio) { meglio = d[u(q)]; k = v; }
  return k;
}

std::vector<int> Volo::rotta(int meta) const {
  const auto d = rotte(meta);
  std::vector<int> r;
  for (int p = s_.posto; p != meta;) {
    int k = -1;
    for (int v = 0; v < 4; ++v) if (const int q = vicino(p, v); q >= 0 && (k < 0 || d[u(q)] < d[u(k)])) k = q;
    r.push_back(p = k);
  }
  return r;
}

bool Volo::posso(int verso) const {
  const int q = vicino(s_.posto, verso);
  return !s_.esito && q >= 0 && (libero_ || costo(q) <= s_.serbatoio);
}

bool Volo::vola(int verso) {
  if (!posso(verso)) return false;
  if (!registro_.empty() && registro_.back() == (verso + 2) % 4) ++c_.tornanti;
  registro_.push_back(verso);
  s_.posto = vicino(s_.posto, verso);
  s_.scia.push_back(s_.posto);
  if (costo(s_.posto) == 3) ++c_.raffiche;
  if (s_.posto == s_.bersaglio) s_.foto = true;
  if (libero_) return true;
  s_.serbatoio -= costo(s_.posto);
  if (s_.posto == BASE && s_.foto) s_.esito = 1;
  else if (!posso(nord) && !posso(est) && !posso(sud) && !posso(ovest)) s_.esito = -1;
  return true;
}

void Volo::salta(int p) {
  if (!libero_ || p < 0 || p >= VN) return;
  s_.posto = p;
  s_.scia = {p};
}

bool Volo::ripeti(const std::vector<int>& r) { return std::all_of(r.begin(), r.end(), [&](int v) { return vola(v); }); }

std::string impronta(const Volo& v) {
  const Stato_volo& s = v.stato();
  std::string o;
  for (const int k : {s.posto, s.bersaglio, s.serbatoio, s.capacita, s.esito, static_cast<int>(s.foto), static_cast<int>(s.scia.size())}) o += std::to_string(k) + ",";
  for (int k = 0; k < 4; ++k) o += v.posso(k) ? '1' : '0';
  return o;
}

}  // namespace nucleo
