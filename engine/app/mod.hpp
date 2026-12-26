#pragma once
// Le mod: cartelle di soli dati che cambiano parole, immagini, suoni, musica, obiettivi, colori, caratteri e orari del gioco.
//   <gioco>/mod/<sigla>/          quelle comprese col gioco, che si leggono soltanto
//   <casa>/mod/<sigla>/           quelle di chi gioca, installate o fatte da sé
//   <casa>/mod/ordine.txt         quali sono accese e in che ordine: la più in basso vince
//   <casa>/mod/cestino/           ciò che si è tolto o sostituito
//   <casa>/esportate/*.segnale57  da dare agli altri: è un normale ZIP
// Una mod non contiene mai codice. Una mod rovinata resta spenta e dice in che file, a che riga e perché. Il gioco parte comunque.
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "grafica/archivio.hpp"

struct Mod {
  using Due = std::array<std::string, 2>;                        // italiano, inglese
  std::string id, cartella, autore, versione;
  Due nome, descrizione;
  std::vector<std::string> richiede;
  bool compresa = false, accesa = false, attiva = false;         // attiva: accesa, sana e con quello che le serve
  std::vector<Due> errori, avvisi;
  Due perche;                                                    // accesa ma non attiva: il motivo
  // quello che contiene, già letto e controllato
  std::map<std::string, grafica::Immagine> immagini;
  std::map<std::string, grafica::Suono> suoni;
  std::map<std::string, std::vector<std::uint8_t>> brani;        // hz (4 byte), canali (1), campioni a 16 bit
  std::map<std::string, Due> testi;
  std::vector<std::pair<std::string, std::string>> obiettivi;    // file, contenuto
  int quanti_obiettivi = 0;
  std::map<int, std::uint32_t> tinte;
  std::map<int, std::array<int, 2>> orari;
  int strade = 0;                                                // percento, 0 se non le tocca
  std::map<std::string, std::string> caratteri;                  // t14, t16, t24 -> file
  std::size_t file = 0;
  bool regole() const { return strade || !orari.empty(); }
  std::vector<std::string> cose() const;                         // «immagini/fondo/3», per dire chi copre chi
};

class Catalogo {
 public:
  enum Genere { testi, immagini, suoni, musica, obiettivi, colori, regole, caratteri, GENERI };
  static const std::array<std::array<const char*, 3>, GENERI>& generi();                              // cartella, italiano, inglese
  static const std::array<std::array<const char*, 3>, 13>& nomi_tinte();                              // nel file, italiano, inglese

  // casa vuota: niente su disco, restano solo quelle comprese
  Catalogo(std::string dati, std::string comprese, std::string casa);
  // Archivio e testi del gioco con sopra le mod attive: si prendono una volta sola
  grafica::Archivio prendi_archivio() { return std::move(*archivio_); }
  grafica::Testi prendi_testi() { return std::move(*testi_); }
  std::string carattere(const std::string& nome) const;          // t14, t16, t24: quale file aprire
  std::vector<std::pair<std::string, std::string>> obiettivi_in_piu() const;
  const std::map<int, std::uint32_t>& tinte() const { return tinte_; }
  std::string regole_attive() const;                             // vuota se le regole sono quelle del gioco; altrimenti un'impronta, per tenere le partite separate
  int attive() const;

  const std::vector<Mod>& mod() const { return m_; }
  int trova(const std::string& id) const;
  const std::string& prudenza() const { return colpevoli_; }     // il gioco si era interrotto caricandole: adesso sono tutte ferme
  void scampato();                                               // il gioco è partito: la prossima volta ci si fida
  std::vector<std::string> coperte(std::size_t i) const;         // che cosa di questa mod è coperto da una più in basso

  // Cambiano i file; per vederne l'effetto si ricostruisce il gioco. Ritornano la frase da mostrare
  Mod::Due accendi(std::size_t i);
  bool sposta(std::size_t i, int verso);
  std::string crea();                                            // una mod vuota di chi gioca: ritorna la sigla, vuota se non riesce
  Mod::Due copia(const std::string& id, Genere g, const std::string& nome);                           // mette nella mod l'originale del gioco
  Mod::Due esporta(std::size_t i) const;
  Mod::Due installa(const std::string& percorso);                // un pacco o una cartella
  Mod::Due cestina(std::size_t i);
  std::vector<std::string> nomi(Genere g) const;                 // che cosa si può copiare
  bool scrivibile() const { return !casa_.empty(); }
  const std::string& casa() const { return casa_; }

  static std::string bmp(const grafica::Immagine& i);
  static grafica::Immagine da_bmp(const std::string& b, const grafica::Immagine& come);              // std::runtime_error col motivo, in due lingue separate da «|»

 private:
  void leggi_ordine();
  void scrivi_ordine() const;
  void cerca(const std::string& radice, bool compresa);
  void leggi(Mod& m) const;
  void applica();
  std::string in_cestino(const std::string& cartella) const;
  std::string dati_, comprese_, casa_, estratti_, colpevoli_;
  std::optional<grafica::Archivio> archivio_, originali_;
  std::optional<grafica::Testi> testi_;
  std::vector<Mod> m_;
  std::vector<std::string> nomi_immagini_, nomi_suoni_, gruppi_testi_, categorie_;
  std::map<int, std::uint32_t> tinte_;
  std::map<std::string, std::string> caratteri_;
  bool segnato_ = false;
};
