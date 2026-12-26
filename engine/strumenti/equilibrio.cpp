// Misura l'equilibrio della campagna: giocatori di abilità diversa, stesse pellicole. equilibrio QUANTE [EPISODI]
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <map>
#include <numeric>
#include "grafica/archivio.hpp"
#include "nucleo/campagna.hpp"
using namespace nucleo;
struct Tipo { const char* nome; double mano, testa, valle; };   // riesce nei minigiochi; sceglie bene; giri nella valle per turno
static bool ha(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
int main(int n, char** v) {
  const int quante = n > 1 ? std::atoi(v[1]) : 2000;
  const unsigned ep = n > 2 ? static_cast<unsigned>(std::strtoul(v[2], nullptr, 0)) : TUTTI;
  const grafica::Archivio a(SEGNALE_DATI "/estratti/risorse.bin");
  const Tipo tipi[] = {{"distratto", .3, .15, 0}, {"distratto+valle", .3, .15, .5}, {"normale", .55, .6, 0}, {"normale+valle", .55, .6, 1}, {"attento", .75, .85, 0}, {"attento+valle", .75, .85, 1.5}, {"esperto", .95, 1, 0}, {"esperto+valle", .95, 1, 2.5}};
  std::printf("%-16s | %-47s | prove  nido  vivi amici dist | cariche(g5 g10 g15) max%% | notti salve | ricov | mosse\n", "chi", "finali % 0 1 2 3 4 5 6");
  for (const Tipo& t : tipi) {
    std::array<int, 7> fine{}; long prove = 0, vivi = 0, amici = 0, dist = 0, salve = 0, ricov = 0, mosse = 0, colmo = 0, turni = 0, car[3]{}, segr = 0, scesi = 0, bre = 0, teso = 0; std::array<long, 4> pv{};
    for (int i = 0; i < quante; ++i) {
      const auto seme = static_cast<std::uint32_t>((static_cast<std::uint64_t>(i) * 7919 + 13) % 1000000);
      Campagna c(a.orari(), seme, ep); const Stato& s = c.stato();
      std::uint64_t x = seme * 2654435761u + 99;
      const auto caso = [&] { x = x * 6364136223846793005ull + 1442695040888963407ull; return static_cast<double>(x >> 40) / 16777216.0; };
      const auto quale = [&](std::size_t k) { return static_cast<std::size_t>(caso() * static_cast<double>(k)) % k; };
      int minimo = 4, turno = -1, giri = 0, visto = -1;
      for (int g = 0; g < 4000 && s.fase != Fase::conclusa; ++g) {
        if (s.giorno != visto) { visto = s.giorno; if (s.giorno % 5 == 4) car[s.giorno / 5] += s.cariche; }
        const auto o = c.scelte();
        minimo = std::min(minimo, *std::min_element(s.distretti.begin(), s.distretti.end()));
        if (s.notte) { c.scegli(RIENTRA); if (s.notte) { if (o.empty()) break; c.scegli(o[quale(o.size())]); } continue; }
        if (s.visita) { const auto z = c.gesti(); (void)z; c.scegli(SALUTA); continue; }
        const bool sa = caso() < t.testa;
        // minigiochi
        const auto gioca = [&](std::initializer_list<int> buoni, std::initializer_list<int> brutti) { const auto& w = caso() < t.mano ? buoni : brutti; return *(w.begin() + static_cast<long>(quale(w.size()))); };
        int id = -1;
        if (c.ricoverato()) id = sa || caso() < .5 ? (caso() < t.mano ? (caso() < .5 ? EVASO_KIT : EVASO) : RESTA) : RESTA;
        else if (c.interruzione()) id = REGISTRA + static_cast<int>(quale(2));
        else if (c.filo_aperto()) id = o[quale(o.size())];
        else if (s.fase == Fase::finale) {
          const auto risolte = std::count(s.prove.begin(), s.prove.end(), true); const auto al = std::count_if(s.fiducia.begin(), s.fiducia.end(), [](int k) { return k > 0; }); const auto in = std::count_if(s.distretti.begin(), s.distretti.end(), [](int k) { return k > 0; });
          pv[static_cast<std::size_t>(risolte)]++;
          if (!sa || risolte >= 2) { ++scesi; id = caso() < std::min(.98, t.mano * .7 + static_cast<double>(risolte) * .1) ? NIDO_VINTO : NIDO_PERSO; if (id == NIDO_VINTO && caso() < t.mano) id = 27; }
          else id = in >= 2 && s.cariche >= 2 ? BARRICATE : al >= 2 ? PONTE_AEREO : BARRICATE;
        } else if (s.fase == Fase::prova) id = o[quale(o.size())];      // fra le risposte non escluse
        else {
          ++turni; colmo += s.cariche >= 4;
          if (const auto nett = c.mosse_nettuno(); !nett.empty() && caso() < .6) id = nett.size() == 3 ? gioca({BOB_VINTO}, {BOB_FERISCE, BOB_LASCIATO}) : nett[quale(nett.size())];
          else if (c.incendio() && caso() < .5) id = gioca({FUOCO_SPENTO, QUADERNO_SALVO}, {FUOCO_PERSO});
          else if (c.soccorso()) id = gioca({SOCCORSO_RIUSCITO}, {SOCCORSO_PERSO});
          else if (c.duello() && caso() < .5) id = gioca({LAMA_VINTA}, {LAMA_PERSA, LAMA_PARI});
          else if (c.viaggio() && caso() < .7) id = gioca({ICE_STERZA}, {HAI_CEDUTO, HAI_CEDUTO, IMPATTO});
          else if (c.volo() && caso() < .5) id = gioca({VOLO_RIUSCITO}, {VOLO_PERSO});
          else if (c.convoglio() && caso() < .4) id = gioca({CONVOGLIO_SALVO, CONVOGLIO_FERITO}, {CONVOGLIO_PERSO});
          else {
            const int q = s.giorno * 10 + s.ora; if (q != turno) { turno = q; giri = 0; }
            if (giri < t.valle * 3 && caso() < t.valle && c.in_valle()) {   // un giro: lavori utili, chiamate, ronda
              ++giri; const auto z = c.azioni(); int m = -1;
              for (const int k : {LIBERA, LAVORA, INTERVIENI, RONDA_CARICA, SPEGNI, FRUGA}) if (m < 0 && ha(z, k)) m = k;
              if (m < 0) { int meglio = 1 << 30; for (const int k : z) if (k > VAI && k < VAI + LUOGHI) { const int l = c.lavoro(k - VAI); int costo = c.percorso(k - VAI).minuti; if (sa) { if (l < 3 && s.distretti[static_cast<std::size_t>(l)] >= 4) costo += 200; if (l == 3 && s.cariche >= 4) costo += 200; } if (ha(s.contea.usati, s.atto() * 100 + k - VAI)) costo += 500; if (costo < meglio) { meglio = costo; m = k; } } }
              if (m >= 0 && c.scegli(m)) { ++mosse; continue; }
            }
            if (sa) {
              const int d = c.danno_previsto(); const auto& t0 = s.turno(); const auto sal = s.distretti[static_cast<std::size_t>(t0.zona)];
              if (ha(o, INDAGA)) id = INDAGA;
              else if (ha(o, TELEFONA) && s.fiducia[static_cast<std::size_t>(t0.contatto)] >= 2) id = TELEFONA;
              else if (d > 0 && ha(o, MINA) && (d == 2 || s.cariche > 2)) id = MINA;
              else if (d > 0 && ha(o, PRESIDIA) && (sal <= 2 || !ha(o, AIUTA))) id = PRESIDIA;
              else if (ha(o, AIUTA)) id = AIUTA;
              else if (ha(o, RIPARA) && *std::min_element(s.distretti.begin(), s.distretti.end()) < 3) id = RIPARA;
              else if (ha(o, RIFORNISCI)) id = RIFORNISCI; else if (ha(o, RIPARA)) id = RIPARA; else id = o.front();
            } else { std::vector<int> w; for (const int k : o) if (k < 9) w.push_back(k); id = w[quale(w.size())]; }
          }
        }
        if (!c.scegli(id)) { std::fprintf(stderr, "rifiutata %d seme %u\n", id, seme); return 1; }
        ++mosse;
      }
      fine[static_cast<std::size_t>(c.finale())]++; prove += std::count(s.prove.begin(), s.prove.end(), true); segr += c.segreto();
      for (const int k : s.distretti) { vivi += k > 0; dist += k; } for (const int k : s.fiducia) amici += k > 0;
      bre += static_cast<long>(s.brecce.size()); teso += minimo <= 1; salve += s.notti_salve; ricov += s.ricovero >= 0;
    }
    const double q = quante; std::printf("%-16s soccorsi %.2f  in pericolo %3.0f%% |", t.nome, static_cast<double>(bre) / q, 100 * static_cast<double>(teso) / q); for (const int k : fine) std::printf(" %5.1f", 100 * k / q);
    std::printf("      | %.2f  %3.0f%% %.2f  %.2f %5.1f | %.1f %.1f %.1f  %3.0f%% | %4.1f | %3.0f%% | %.0f  prove0-3: %.0f/%.0f/%.0f/%.0f segreto %.1f%%\n", static_cast<double>(prove) / q, 100 * static_cast<double>(scesi) / q, static_cast<double>(vivi) / q, static_cast<double>(amici) / q, static_cast<double>(dist) / q, static_cast<double>(car[0]) / q, static_cast<double>(car[1]) / q, static_cast<double>(car[2]) / q, 100. * static_cast<double>(colmo) / static_cast<double>(turni), static_cast<double>(salve) / q, 100 * static_cast<double>(ricov) / q, static_cast<double>(mosse) / q, 100 * static_cast<double>(pv[0]) / q, 100 * static_cast<double>(pv[1]) / q, 100 * static_cast<double>(pv[2]) / q, 100 * static_cast<double>(pv[3]) / q, 100 * static_cast<double>(segr) / q);
  }
}
