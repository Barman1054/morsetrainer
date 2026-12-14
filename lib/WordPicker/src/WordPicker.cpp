#include "WordPicker.h"

#include <Arduino.h>

const char* WordPicker::getWord(int wordLength) const {
  static const char* const words3[] = {
      "zat", "hek", "her", "run", "den", "god", "ode", "lel", "gen", "juk",
      "sas", "dat", "win", "bed", "erg", "men", "oen", "aas", "zee", "rek",
      "duo", "leg", "kit", "doe", "der", "pin", "dan", "gun", "wat", "rat",
      "hen", "fee", "won", "ree", "vee", "zet", "vos", "wie", "ons", "wit",
      "aar", "een", "ren", "hem", "des", "epi", "min", "are", "don", "nut",
      "mat", "era", "ijl", "bon", "qat", "ris", "roe", "met", "gin", "oor",
      "iel", "van", "fop", "nul", "led", "vis", "bid", "dit", "oer", "sec",
      "via", "rot", "zin", "ene", "zen", "ene", "enz", "per", "dek", "lid",
      "pen", "eng", "eer", "ris", "man", "lek", "oei", "gil", "gat", "jet",
      "hut", "dat", "ben", "jog", "aan", "yes", "abc", "red", "let", "kip",
      "QRM", "QRN", "QTH", "QSO", "QRZ"};
  static const char* const words5[] = {
      "water", "later", "vader", "mamma", "zomer", "vries", "regen", "lucht", "aarde", "grond",
      "bloem", "plant", "bomen", "stoel", "tafel", "villa", "kamer", "vloer", "muren", "ramen",
      "dakje", "wegen", "buurt", "leven", "genot", "vriend", "vrouw", "dames", "kerel", "visje",
      "paard", "vogel", "sport", "boter", "brood", "appel", "peren", "fruit", "groen", "blauw",
      "zwart", "roest", "fiets", "trein", "busje", "schip", "varen", "lopen", "lezen", "leren",
      "spelen", "maken", "dozen", "kaart", "brief", "tekst", "woord", "horen", "klein", "grote",
      "goede", "mooie", "nieuw", "eerst", "nooit", "sinds", "onder", "jagen", "boven", "naast",
      "tegen", "avond", "nacht", "licht", "koude", "boven", "naast", "tegen", "avond", "nacht",
      "licht", "koude", "storm", "dagen", "weken", "maand", "samen", "ieder", "begin", "einde",
      "groep", "wezen", "quota", "quasi", "xenon", "extra", "yacht", "party", "hobby", "cacao"};
  static const char* const words7[] = {
      "bloemen", "planten", "wateren", "luchten", "straten", "venster", "tuinier", "zomerse", "paarden", "fietsen",
      "treinen", "schepen", "reizend", "gelopen", "leraren", "lezende", "woorden", "letters", "kranten", "verhaal",
      "sporten", "ochtend", "helpend", "waarmee", "excuses", "weekend", "maanden", "vandaag", "familie", "moeders",
      "vrouwen", "meisjes", "jongens", "kindjes", "persoon", "lichaam", "plezier", "lachend", "dansend", "melodie",
      "gedicht", "potlood", "kleuren", "beelden", "gelukje", "spellen", "cultuur", "daarvan", "quizzen", "yoghurt",
      "bericht", "mailtje", "vraagje", "gedacht", "winters", "regende", "regenen", "groenig", "zonnige", "wolkjes",
      "donkere", "heldere", "warmste", "klanken", "theater", "boekjes", "tekenen", "kleurig", "toetsen", "contact",
      "kaarten", "cijfers", "daaruit", "quiches", "typisch", "machine", "toestel", "gevaren", "rekenen", "gebruik",
      "daarbij", "hierbij", "daarmee", "vinding", "brengen", "blijven", "melding", "koudere", "windjes", "stormen",
      "hagelen", "ijskoud", "aardige", "liefdes", "centrum", "nachten", "nodigen", "hieruit", "extreem", "symbool"};

  const char* const* words = nullptr;
  size_t wordCount = 0;
  switch (wordLength) {
    case 3:
      words = words3;
      wordCount = sizeof(words3) / sizeof(words3[0]);
      break;
    case 4:
      words = words5;
      wordCount = sizeof(words5) / sizeof(words5[0]);
      break;
    case 5:
      words = words7;
      wordCount = sizeof(words7) / sizeof(words7[0]);
      break;
    default:
      Serial.println("WordPicker: woordlengte moet 3, 4 of 5 zijn");
      return nullptr;
  }

  const size_t index = static_cast<size_t>(random(static_cast<long>(wordCount)));
  return words[index];
}
