// Accessibility mod: names each part of the Light World by what the map's picture shows there. The
// map has no text, so these are the mod's words, agreed with the owner on 2026-12-20; place names
// the game gives elsewhere are left out on purpose (docs/SPEECH_RULES.md, "Flute map").
//
// The square follows where Link really is, and the words say how that place is drawn. "graves" is
// the one exception: they are drawn as tiny pink and white marks that nothing explains, but a
// gravestone is on the normal screen nearly everywhere that says it. How the table was made and
// checked: docs/UI_SCREENS.md, "Maps and flute". Checked by tools/game_tests/flute_map_places.c.
#include "map_place.h"

// One letter for each square of 128 by 128, a quarter of a small area's side, from the northwest
// corner. Link's face on the map is about two squares wide.
enum { kSquares = 32, kSquareSize = 128 };
static const char kGrid[kSquares][kSquares + 1] = {
  "FFFFFFFFFFHHMMMMTTTTMMEEEEEEEEEE",
  "FFFFFFFFHHHHMMMMTTTTMMEEEEEEEEEE",
  "FFFFFFFFHHHHMMMMTTTTMMEEEEEEEEEE",
  "FFFFFFFFHHHMMMMMMMMMMMEEEEEEEEEE",
  "FFFFFFFFHHHMMMMMMMMMMMEEEEEEwwww",
  "FFFFFFFFgggMMMMMMMMMMMEEEEEEwwww",
  "FFFFFFFFFgggMMMMMMMMMMEEEEEEwwww",
  "FFFFFFFFFgggMMMMMMMMMMEEEEEEwwww",
  "FFFFFFFFFgggMSSSGGGGrrrwwwwwwwww",
  "XXXXXNNNNoooSSSSGGGGrrr22222jjjj",
  "XXXXXNNNNoooSSSSGGGGrrr22222jjjj",
  "XXXXXNNNNoooSSSSGGGGrrr22222jjjj",
  "XXVVVVVVttttCCCCCCCCrrrrKKKKKPPP",
  "VVVVVVVVttttCCCCCCCCBBBBKKKKKPPP",
  "VVVVVVVVttttCCCCCCCCBBBBKKKKKKKK",
  "VVVVVVVVttttCCCCCCCCBBBBKKKKKKKK",
  "VVVVVVVVbbbbCCCCCCCCRRRRKKKKKKKK",
  "VVVVVVVVbbbbCCCCCCCCRRRRKKKKKKuK",
  "VVVVVVVVbbbbCCCCCCCCRRRRuuKKuuuK",
  "VVVVVVVVbbbbCCCCCCCCRRRRuuuuuuuu",
  "vvvvvvvvOOOOOyyyyyLLRRRReeeeffff",
  "vvvvvvvvOOOOOyyyLLLLDDDDeeeeffff",
  "vvvvvvvvOOOOOyyyLLLLDDDDkkkeffff",
  "vvvvvvvvOOOOOyyyLLLLDDDDkkkeffff",
  "ppppdddqqqqqqqssssssDDDkkkkkaaaa",
  "ppppddddqqqqqqsssssshhkkkkkkaaaa",
  "ppppddddqqqqqqsssssshhIIiiikaaaa",
  "ppppddddqqqqqqsssssshhIIiiikaaaa",
  "ddddddddzzzzzssssssshhkkiiikaaaa",
  "ddddddddzzzzzssssnnnnnkkkkkkaaaa",
  "ddddddddzzzzzssssnnnnnkkkkkkaaaa",
  "dddddddddzzzsssssnnnnnkkkkkkaaaa",
};

static const struct { char letter; const char *words; } kPlaces[] = {
  {'F', "forest"},
  {'H', "house between the forest and the mountain"},
  {'M', "mountain, west side"},
  {'T', "mountain, by the tower"},
  {'E', "mountain, east side"},
  {'w', "water, northeast"},
  {'g', "grass between the forest and the mountain"},
  {'S', "pink building north of the castle"},
  {'G', "graves"},
  {'r', "river northeast of the castle"},
  {'X', "south end of the forest"},
  {'N', "house north of the village"},
  {'o', "pond southwest of the mountain"},
  {'2', "house south of the mountain"},
  {'j', "grass north of the brown cliffs"},
  {'V', "village"},
  {'t', "trees between the village and the castle"},
  {'C', "castle"},
  {'K', "brown cliffs east of the castle"},
  {'P', "white building, far east"},
  {'B', "wooden bridge east of the castle"},
  {'b', "house west of the castle"},
  {'R', "rough ground southeast of the castle"},
  {'u', "grass south of the brown cliffs"},
  {'v', "south end of the village"},
  {'O', "ring of trees southwest of the castle"},
  {'y', "trees south of the castle"},
  {'L', "house south of the castle"},
  {'e', "grass north of the lake"},
  {'f', "grass, far east"},
  {'D', "stone bridge southeast of the castle"},
  {'k', "lake"},
  {'p', "desert, by the stone buildings"},
  {'d', "desert"},
  {'q', "grass south of the ring of trees"},
  {'s', "swamp"},
  {'a', "lake, east side"},
  {'h', "house west of the lake"},
  {'I', "small island in the lake"},
  {'i', "large island in the lake"},
  {'z', "grass between cliffs, east of the desert"},
  {'n', "grass between the swamp and the lake"},
};

static int Square(int v) {
  v /= kSquareSize;
  return v < 0 ? 0 : v >= kSquares ? kSquares - 1 : v;
}

const char *MapPlace_LightWorld(int x, int y) {
  char c = kGrid[Square(y)][Square(x)];
  for (int i = 0; i < (int)(sizeof(kPlaces) / sizeof(kPlaces[0])); i++)
    if (kPlaces[i].letter == c)
      return kPlaces[i].words;
  return "";  // not reached: every letter in the grid is in the list
}
