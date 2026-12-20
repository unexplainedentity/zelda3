// Checks the dungeon map's cursor and speech (src/access/dungeon_map.c) on every floor of all
// fourteen maps, with the game's own code and no window (written 2026-12-20). Build and run with
// windowless.ps1 -Program dungeon_map_floors -Mode <mode>. It compiles dungeon_map.c in, to look at
// the rooms it finds. Modes:
//   check    Each floor, all explored, then each part of it that the game marks explored at once,
//            alone, then random parts, with and without the map item and the compass. Checks that the
//            mod puts each floor together exactly as the game draws it; that every opening has its
//            other side, and is there on the full map too; that no drawn room is partly explored;
//            that the arrows reach every room from every other, with a second press past "Not
//            shown.", and that the opposite arrow comes back through an opening; that the floor keys
//            bring the floor into the game's view; and that the mod changes no game memory. Then
//            opens the map with Link in every room on it, in the three rooms shown as another, and
//            in one that the map doesn't have.
//   say      What is said in the Eastern Palace and Level 5: opening, every room, the overview and
//            the floor keys, in each MapDetail and MapPosition. Read it against a picture.
//   marks    The overview and every room with a mark, on every floor, in each MapMarks.
//   rooms    Every room of every floor, all explored, in the standard wording, after the floor drawn
//            in letters (# room, y yellow, r red).
//   game     What dungeon_map_check.ps1 should hear: its keys, after loading chapter 1.
//   link     Replays all 13 chapters and checks that the map has every dungeon room Link walks
//            through, and shows it as explored; and, with the rooms explored by then, that the
//            arrows reach every room of his floor, with a second press past "Not shown."
#include "windowless.h"
#include "src/access/dungeon_map.c"
static void ModTick(void) {}

static int s_fail, s_checks;
static uint8 s_ram_copy[sizeof(g_ram)];
static uint16 s_vram_copy[0x8000];
static bool s_was_open;

static void Fail(const char *what, int a, int b) {
  if (s_fail++ < 40)
    printf("FAIL palace %d floor %d: %s (%d, %d)\n", s_map.palace, s_map.floor, what, a, b);
}

// One frame as the game's main loop runs it, with the mod after it.
static void Frame(int input) {
  ZeldaRunFrame(DungeonMap_FilterInput(input));
  memcpy(s_ram_copy, g_ram, sizeof(g_ram));
  memcpy(s_vram_copy, g_zenv.vram, sizeof(s_vram_copy));
  bool open = DungeonMap_IsOpen();
  if (open)
    DungeonMap_Tick(!s_was_open);
  s_was_open = open;
  if (memcmp(s_ram_copy, g_ram, sizeof(g_ram)) || memcmp(s_vram_copy, g_zenv.vram, sizeof(s_vram_copy)))
    Fail("the mod changed game memory", 0, 0);
}
static void Frames(int input, int n) { while (n-- > 0) Frame(input); }
static void Press(int input) { s_said[0] = 0; Frames(input, 2); Frames(0, 2); }

enum { kX = 1 << 9, kBumperL = 1 << 10, kBumperR = 1 << 11 };

// Puts Link in a room of a dungeon and opens the map.
static void OpenMap(int palace, int floor, int room) {
  if (s_was_open || main_module_index == 14) { Frames(kX, 2); Frames(0, 90); }
  if (main_module_index != 7) { Load(256); Run(0, 10); }
  cur_palace_index_x2 = palace * 2;
  dungeon_room_index = room;
  dung_cur_floor = floor;
  s_said[0] = 0;
  Frames(kX, 2);
  for (int i = 0; i < 200 && !DungeonMap_IsOpen(); i++) Frame(0);
  Frames(0, 2);
  if (!DungeonMap_IsOpen()) { printf("the map did not open\n"); exit(1); }
}

static int RoomOn(int palace, int floor) {  // some room of a floor, or -1
  const uint8 *l = kDungMap_FloorLayout(palace).ptr + (floor + (kDungMap_Tab5[palace] & 15)) * 25;
  for (int i = 0; i < 25; i++)
    if (l[i] != 15) return l[i];
  return -1;
}

// The two floors in the game's tilemap against the mod's copy of them.
static void CheckDrawing(void) {
  int keep = s_map.floor, ofs = WORD(g_ram[6]);
  for (int half = 0; half < 2; half++) {
    s_map.floor = (int8)dungmap_cur_floor - half;
    LoadFloor(s_map.floor);
    int pd = (ofs + half * 0x300) & 0xfff, bad = 0;
    for (int y = 0; y < 80; y++)
      for (int x = 0; x < 80; x++) {
        uint16 w = messaging_buf[((292 + 128 * (y >> 4) + pd + (y & 8 ? 64 : 0)) & 0xfff) / 2 + (x >> 3)];
        bad += TilePixel(w, x & 7, y & 7) != s_floor.px[y][x];
      }
    s_checks++;
    if (bad) Fail("pixels differ from the game's map", bad, half);
  }
  s_map.floor = keep;
  LoadFloor(keep);
}

static void CheckRooms(void) {
  for (int i = 0; i < s_floor.num_rooms; i++) {
    const Room *r = &s_floor.rooms[i];
    if (!r->drawn) continue;
    for (int k = 0; k < r->num_openings; k++) {
      const Opening *o = &r->openings[k];
      if (o->to == kNotShown) continue;
      const Room *b = &s_floor.rooms[o->to];
      bool back = false;
      for (int j = 0; j < b->num_openings; j++)
        back |= b->openings[j].to == i && b->openings[j].dir == (o->dir ^ 1) && abs(b->openings[j].at - o->at) <= 1;
      s_checks++;
      if (!back) Fail("an opening with no other side", i, o->to);
    }
    if (r->num_openings == kMaxOpenings) Fail("too many openings to keep", i, 0);
    for (int q = 0; q < 4; q++)
      if (r->quarters >> q & 1) {
        uint16 t[4]; bool e[4];
        const uint8 *l = kDungMap_FloorLayout(s_map.palace).ptr + (s_map.floor + FloorsBelow()) * 25;
        SquareTiles(l[r->row * 5 + r->col], t, e);
        if (e[q] != r->explored) Fail("a partly explored room", i, q);
      }
  }
}

// From every room, which others the arrows can reach. The pixel the cursor keeps to is part of
// where it is. Returns the number of rooms that can't reach all the others, with a second press
// past "Not shown." if twice is set. Also checks that the opposite arrow comes back.
static int s_moves, s_stuck_once;
static int CheckReach(bool twice) {
  static bool seen[kMaxRooms][80][80];
  static struct { uint8 room, y, x; } queue[kMaxRooms * 6400];
  int bad = 0;
  for (int from = 0; from < s_floor.num_rooms; from++) {
    const Room *r = &s_floor.rooms[from];
    bool got[kMaxRooms] = {0};
    int n = 0, head = 0, count = 0;
    queue[n].room = from, queue[n].y = (r->box.y0 + r->box.y1) / 2, queue[n++].x = (r->box.x0 + r->box.x1) / 2;
    seen[from][queue[0].y][queue[0].x] = true;
    while (head < n) {
      int room = queue[head].room, y = queue[head].y, x = queue[head].x;
      head++;
      if (!got[room]) got[room] = true, count++;
      for (int d = 0; d < 4; d++) {
        int to, at, back;
        s_map.room = room, s_map.y = y, s_map.x = x;
        int way = FindTarget(d, false, &to, &at);
        if (way == kWay_NotShown && twice) way = FindTarget(d, true, &to, &at);
        if (to < 0) continue;
        if (way == kWay_Opening) *(d <= kSouth ? &s_map.x : &s_map.y) = at;
        PutCursor(to);
        int ny = s_map.y, nx = s_map.x;
        if (way == kWay_Opening) {
          s_moves++;
          if (FindTarget(d ^ 1, false, &back, &at) != kWay_Opening || back != room) Fail("the opposite arrow doesn't go back", room, to);
        }
        if (!seen[to][ny][nx]) seen[to][ny][nx] = true, queue[n].room = to, queue[n].y = ny, queue[n++].x = nx;
      }
    }
    for (int i = 0; i < n; i++) seen[queue[i].room][queue[i].y][queue[i].x] = false;
    bad += count != s_floor.num_rooms;
  }
  return bad;
}

// An opening said when its neighbour isn't drawn has to be there on the full map as well. Returns
// the number of openings of the full map that aren't said: doorways drawn on the missing side.
static int CheckAgainst(const Room *all, int num_all) {
  int lost = 0;
  for (int i = 0; i < s_floor.num_rooms; i++) {
    const Room *r = &s_floor.rooms[i], *f = NULL;
    for (int j = 0; j < num_all && !f; j++)
      if (!memcmp(&all[j].box, &r->box, sizeof(Box)) && all[j].quarters == r->quarters && all[j].thick == r->thick) f = &all[j];
    s_checks++;
    if (!r->drawn) continue;
    if (!f || ShapeOf(f) != ShapeOf(r)) { Fail("a room that the full map doesn't have", i, 0); continue; }
    for (int side = 0; side < 2; side++) {
      const Room *a = side ? f : r, *b = side ? r : f;
      for (int k = 0; k < a->num_openings; k++) {
        bool found = false;
        for (int j = 0; j < b->num_openings; j++) found |= b->openings[j].dir == a->openings[k].dir && abs(b->openings[j].at - a->openings[k].at) <= 1;
        if (!found && side) lost++;
        if (!found && !side) Fail("an opening that the full map doesn't have", i, a->openings[k].dir);
      }
    }
  }
  return lost;
}

// The quarters of a room in parts that the game marks explored together: a mask for each part.
static int Parts(int room, int parts[4]) {
  int n = 0, done = 0;
  for (int q = 0; q < 4; q++) {
    if (done >> q & 1) continue;
    int m = 1 << q;
    for (int again = 0; again < 4; again++)
      for (int a = 0; a < 4; a++)
        for (int b = 0; b < 4; b++)
          if ((m >> a & 1) && (a ^ b) != 3 && ExploredTogether(room, a, b)) m |= 1 << b;
    done |= m, parts[n++] = m;
  }
  return n;
}
static int InfoBits(int quarters) { return (quarters & 1) << 3 | (quarters & 2) << 1 | (quarters & 4) >> 1 | (quarters & 8) >> 3; }

static uint32 s_seed = 1;
static int Random(int n) { s_seed = s_seed * 1103515245 + 12345; return (s_seed >> 16 & 0x7fff) % n; }

// Opens the map with Link's dot on a pixel of a square.
static void PutLink(int palace, int floor, int room, int y, int x) {
  if (s_was_open || main_module_index == 14) { Frames(kX, 2); Frames(0, 90); }
  link_y_coord = (link_y_coord & ~0x1ff) | y << 5 | 16, link_x_coord = (link_x_coord & ~0x1ff) | x << 5 | 16;
  OpenMap(palace, floor, room);
}

static void CheckLink(void) {
  static const struct { int palace, floor, room, shown, quarters; } kOthers[3] = {  // kDungMap_Tab21, kDungMap_Tab22
    {2, 0, 0x89, 0xA9, 0xf}, {10, 1, 0xA7, 0x77, 0xf}, {9, -6, 0x4F, 0xBE, 0x2}};  // only the northeast of 0x4F can be reached
  int places = 0;
  g_access_config.map_detail = kMapDetail_Standard;
  for (int p = 0; p < 14; p++) {
    int below = kDungMap_Tab5[p] & 15, above = kDungMap_Tab5[p] >> 4 & 15;
    for (int f = above - 1; f >= -below; f--) {
      const uint8 *l = kDungMap_FloorLayout(p).ptr + (f + below) * 25;
      for (int i = 0; i < 25; i++) {
        if (l[i] == 15) continue;
        int room = l[i], quarters = 0xf;
        for (int k = 0; k < 4; k++) {  // as itself, then as each room that is shown as this one
          if (k) {
            if (kOthers[k - 1].palace != p || kOthers[k - 1].shown != l[i]) continue;
            room = kOthers[k - 1].room, quarters = kOthers[k - 1].quarters;
            if (kOthers[k - 1].floor != f) Fail("a room shown as one on another floor", room, f);
          }
          Load(256); Run(0, 10);
          for (int j = 0; j < 256; j++) save_dung_info[j] = 0xf;
          PutLink(p, f, room, 8, 8);
          static Room rooms[kMaxRooms]; int n = s_floor.num_rooms;
          static int8 owner[80][80];
          memcpy(rooms, s_floor.rooms, sizeof(rooms)), memcpy(owner, s_floor.owner, sizeof(owner));
          for (int j = 0; j < n; j++) {
            if (rooms[j].row * 5 + rooms[j].col != i || !(rooms[j].quarters & quarters)) continue;
            // The pixel of the room nearest its middle.
            int best = 99, by = 0, bx = 0;
            for (int y = 0; y < 80; y++)
              for (int x = 0; x < 80; x++)
                if (owner[y][x] == j) {
                  int n2 = abs(2 * y - rooms[j].box.y0 - rooms[j].box.y1) + abs(2 * x - rooms[j].box.x0 - rooms[j].box.x1);
                  if (n2 < best) best = n2, by = y & 15, bx = x & 15;
                }
            PutLink(p, f, room, by, bx);
            s_checks++, places++;
            if (s_floor.link_room != j || s_map.room != j || !strstr(s_said, " You, ")) Fail("Link isn't in his room", room, j), printf("  %s\n", s_said);
          }
        }
      }
    }
  }
  // A room that isn't on the map: the Castle Dungeon's map in Hyrule Castle's 0x51. Normal play can't do it.
  Load(256); Run(0, 10);
  PutLink(0, 1, 0x51, 8, 8);
  s_checks++;
  if (s_map.link_row >= 0 || s_floor.link_room >= 0 || strstr(s_said, "You")) Fail("Link is on a map without his room", 0x51, 0), printf("  %s\n", s_said);
  Press(kUp); Press(kDown); Press(kLeft); Press(kRight); DungeonMap_Overview(); DungeonMap_Describe();
  printf("Link put in %d rooms, and in one that isn't on the map\n", places);
}

static void Check(void) {
  int floors = 0, rooms = 0, passages = 0, l_shaped = 0, numbered = 0, no_wall = 0, partial = 0, lost = 0, rooms_partial = 0;
  for (int p = 0; p < 14; p++) {
    int below = kDungMap_Tab5[p] & 15, above = kDungMap_Tab5[p] >> 4 & 15;
    for (int f = above - 1; f >= -below; f--) {
      // All explored.
      static Room all[kMaxRooms];
      for (int i = 0; i < 256; i++) save_dung_info[i] = 0xf;
      int room = RoomOn(p, f);
      OpenMap(p, f, room < 0 ? 15 : room);
      for (int i = 0; i < 256; i++) save_dung_info[i] = 0xf;   // opening the save state put them back
      link_dungeon_map = link_compass = 0xffff;
      Frames(kX, 2); Frames(0, 90);
      OpenMap(p, f, room < 0 ? 15 : room);
      CheckDrawing(); CheckRooms();
      floors++, rooms += s_floor.num_rooms;
      for (int i = 0; i < s_floor.num_rooms; i++) {
        const Room *r = &s_floor.rooms[i];
        passages += IsPassage(r), l_shaped += GetShape(r).kind == kShape_LShaped, numbered += r->of > 1;
        for (int k = 0; k < r->num_openings; k++) no_wall += r->openings[k].no_wall;
        if (!r->drawn) Fail("a room isn't drawn with all explored", i, 0);
      }
      int num_all = s_floor.num_rooms, bad = CheckReach(false);
      memcpy(all, s_floor.rooms, sizeof(all));
      if (bad) Fail("rooms the arrows can't reach, all explored", bad, s_floor.num_rooms);
      // Each part alone, then random parts.
      const uint8 *l = kDungMap_FloorLayout(p).ptr + (f + below) * 25;
      static struct { int room, quarters; } part[100];
      int num_parts = 0;
      for (int i = 0; i < 25; i++) {
        int m[4];
        for (int k = l[i] == 15 ? 0 : Parts(l[i], m); k-- > 0;) part[num_parts].room = l[i], part[num_parts++].quarters = m[k];
      }
      for (int t = 0; t < num_parts + 60 && room >= 0; t++) {
        int keep = 1 + Random(9), extra = t - num_parts;
        for (int i = 0; i < 256; i++) save_dung_info[i] = 0;
        for (int i = 0; i < num_parts; i++)
          if (extra < 0 ? i == t : Random(10) < keep) save_dung_info[part[i].room] |= InfoBits(part[i].quarters);
        link_dungeon_map = extra >= 0 && extra % 3 == 0 ? 0xffff : 0, link_compass = extra >= 0 && extra % 2 ? 0xffff : 0;
        LoadFloor(f);
        CheckRooms();
        if (!link_dungeon_map) lost += CheckAgainst(all, num_all);
        partial++, rooms_partial += s_floor.num_rooms;
        s_stuck_once += CheckReach(false) != 0;
        if ((bad = CheckReach(true)) != 0) Fail("rooms two presses can't reach", bad, s_floor.num_rooms);
        if (extra >= 0 && extra < 4) {  // and as the game draws it
          Frames(kX, 2); Frames(0, 90);
          OpenMap(p, f, room);
          CheckDrawing();
        }
      }
      for (int i = 0; i < 256; i++) save_dung_info[i] = 0xf;
      link_dungeon_map = link_compass = 0xffff;
      Frames(kX, 2); Frames(0, 90);
      OpenMap(p, f, room < 0 ? 15 : room);
      // The floor keys, a press at a time and all at once, up to the top and down to the bottom.
      for (int quick = 0; quick < 2; quick++)
        for (int d = 1; d >= -1; d -= 2) {
          for (int k = 0; k < above + below; k++) {
            if (k & 1) { s_said[0] = 0; DungeonMap_ChangeFloor(d); } else Press(d > 0 ? kBumperR : kBumperL);
            if (!quick) Frames(0, 40);
            int top = (int8)dungmap_cur_floor;
            s_checks++;
            if (!quick && s_map.floor != top && s_map.floor != top - 1) Fail("the cursor's floor is out of view", s_map.floor, top);
            if (!quick) CheckDrawing();
          }
          Frames(0, 40 * (above + below));
          int top = (int8)dungmap_cur_floor, want = d > 0 ? above - 1 : -below;
          s_checks++;
          if (s_map.floor != want || (top != want && top - 1 != want)) Fail("the floor keys ended elsewhere", s_map.floor, top);
          if (!strstr(s_said, d > 0 ? "No floor above." : "No floor below.")) Fail("no word at the last floor", d, 0);
        }
      // Nothing held on the map reaches the game once it closes, but directions do.
      Frames(kX, 2); Frames(0, 90);
      if (main_module_index != 7) Fail("the map did not close", main_module_index, submodule_index);
    }
  }
  printf("%d floors, %d rooms, %d of them passages, %d L-shaped, %d numbered, %d sides with no wall\n", floors, rooms, passages, l_shaped, numbered, no_wall);
  printf("%d partly explored floors, %d rooms; with rooms out of reach of one press: %d\n", partial, rooms_partial, s_stuck_once);
  printf("%d openings not said because their doorway is drawn on the missing side; %d moves through openings gone back\n", lost, s_moves);
  CheckLink();
}

static void Visit(void) {  // every room of the cursor's floor, as a move to it would say it
  for (int i = 0; i < s_floor.num_rooms; i++) {
    StrBuf sb;
    Sb_Init(&sb, s_text, sizeof(s_text));
    AddRoomText(&sb, &s_floor.rooms[i], NULL, g_access_config.map_detail);
    printf("  %s\n", s_text);
  }
}

static void SayAll(void) {
  static const struct { int palace, floor, room; const char *name; } kMaps[2] = {{2, 0, 0xA9, "Eastern Palace"}, {9, -3, 0x3E, "Level 5"}};
  static const char *const kD[3] = {"full", "standard", "brief"}, *const kP[3] = {"words", "grid", "distance"};
  for (int m = 0; m < 2; m++) for (int state = 0; state < 2; state++) for (int d = 0; d < 3; d++) for (int p = 0; p < 3; p++) {
    if (d != 1 && p != 0) continue;
    Load(256); Run(0, 10);
    g_access_config.map_detail = d, g_access_config.map_position = p;
    // All explored, then only the room Link is in and the ones south of it, with the map and compass.
    const uint8 *l = kDungMap_FloorLayout(kMaps[m].palace).ptr;
    for (int i = 0; i < 256; i++) save_dung_info[i] = state ? 0 : 0xf;
    save_dung_info[kMaps[m].room] = 0xf;
    if (state && m == 0) save_dung_info[0xB9] = save_dung_info[0xC9] = 0xf;
    link_dungeon_map = link_compass = 0xffff;
    link_x_coord = (link_x_coord & ~0x1ff) | 0x60; link_y_coord = (link_y_coord & ~0x1ff) | 0x60;
    OpenMap(kMaps[m].palace, kMaps[m].floor, kMaps[m].room);
    printf("== %s, %s, detail %s, position %s\nopening:  %s\n", kMaps[m].name, state ? "little explored" : "all explored", kD[d], kP[p], s_said);
    s_said[0] = 0; DungeonMap_Overview(); printf("overview: %s\n", s_said);
    s_said[0] = 0; DungeonMap_Describe(); printf("describe: %s\n", s_said);
    static const struct { int key; const char *name; } kKeys[] = {
      {kUp, "up"}, {kUp, "up"}, {kUp, "up"}, {kLeft, "left"}, {kDown, "down"}, {kDown, "down"}, {kRight, "right"}, {kRight, "right"},
      {kBumperR, "floor up"}, {kLeft, "left"}, {kLeft, "left"}, {kUp, "up"}, {kUp, "up"}, {kBumperR, "floor up"}, {kBumperL, "floor down"}, {kBumperL, "floor down"}};
    for (int k = 0; k < countof(kKeys); k++) { Press(kKeys[k].key); printf("%-10s %s\n", kKeys[k].name, s_said); }
    Frames(kX, 2); Frames(0, 90);
  }
}

static void Marks(void) {
  for (int p = 0; p < 14; p++) {
    int below = kDungMap_Tab5[p] & 15, above = kDungMap_Tab5[p] >> 4 & 15;
    for (int f = above - 1; f >= -below; f--) {
      Load(256); Run(0, 10);
      int room = RoomOn(p, f);
      OpenMap(p, f, room < 0 ? 15 : room);
      for (int i = 0; i < 256; i++) save_dung_info[i] = 0xf;
      link_dungeon_map = link_compass = 0xffff;
      LoadFloor(f);
      s_map.link_row = -1;
      printf("PALACE %d FLOOR %d\n", p, f);
      for (int m = 0; m < 2; m++) {
        g_access_config.map_marks = m;
        s_said[0] = 0; DungeonMap_Overview(); printf("  %s\n", s_said);
        for (int i = 0; i < s_floor.num_rooms; i++) {
          const Room *r = &s_floor.rooms[i];
          if (!r->boss && !r->big_chest && !r->stairs && !r->entrances) continue;
          StrBuf sb; Sb_Init(&sb, s_text, sizeof(s_text));
          AddRoomText(&sb, r, NULL, kMapDetail_Brief);
          printf("  %s\n", s_text);
        }
      }
      g_access_config.map_marks = kMapMarks_Meaning;
    }
  }
}

static void Rooms(void) {
  for (int p = 0; p < 14; p++) {
    int below = kDungMap_Tab5[p] & 15, above = kDungMap_Tab5[p] >> 4 & 15;
    for (int f = above - 1; f >= -below; f--) {
      Load(256); Run(0, 10);
      for (int i = 0; i < 256; i++) save_dung_info[i] = 0xf;
      link_dungeon_map = 0xffff;
      int room = RoomOn(p, f);
      OpenMap(p, f, room < 0 ? 15 : room);
      s_map.link_row = -1;  // say nothing of Link
      printf("PALACE %d FLOOR %d\n", p, f);
      for (int y = 0; y < 80; y++) {
        bool any = false;
        for (int x = 0; x < 80; x++) any |= s_floor.px[y][x] != 0;
        if (!any) continue;
        for (int x = 0; x < 80; x++) { if (x && !(x & 15)) putchar(' '); putchar(".#yr"[s_floor.px[y][x]]); }
        printf("  row %d%s\n", y / 16 + 1, y & 15 ? "" : " starts");
      }
      Visit();
      Frames(kX, 2); Frames(0, 90);
    }
  }
}

static uint16 s_map_tiles[0x2000];

static void LinkRooms(void) {
  OpenMap(2, 0, 0xA9);
  memcpy(s_map_tiles, g_zenv.vram + 0x5000, sizeof(s_map_tiles));
  Frames(kX, 2); Frames(0, 90);
  for (int c = 0; c < 13; c++) {
    SaveLoadSlot(kSaveLoad_Replay, 256 + c);
    static bool seen[14 * 16][512];
    int frames = 0, rooms = 0, stuck = 0, last = -1;
    while (ZeldaRunFrame(0) && frames++ < 900000) {
      if (main_module_index != 7 || submodule_index || (uint8)cur_palace_index_x2 == 0xff || !(uint8)dungeon_room_index) continue;
      int p = cur_palace_index_x2 >> 1, f = (int8)dung_cur_floor, room = dungeon_room_index;
      int below = kDungMap_Tab5[p] & 15, above = kDungMap_Tab5[p] >> 4 & 15;
      if (f >= -below && f < above && room + p * 512 != last) {
        // The map as it would look now. Its tiles are only in video memory while it is open, so
        // they were copied from there at the start.
        static uint16 play[0x2000];
        last = room + p * 512;
        memcpy(play, g_zenv.vram + 0x5000, sizeof(play));
        memcpy(g_zenv.vram + 0x5000, s_map_tiles, sizeof(play));
        s_map.palace = p, s_map.floor = s_map.link_floor = f;
        LoadFloor(f);
        memcpy(g_zenv.vram + 0x5000, play, sizeof(play));
        int bad = CheckReach(true);
        s_checks++;
        if (bad) { stuck++; printf("chapter %d: palace %d floor %d room 0x%03X, %d rooms shown, map %d: %d can't reach all the others\n", c + 1, p, f, room, s_floor.num_rooms, HaveMapItem(), bad); }
      }
      if (seen[p * 16 + f + 8][room]) continue;
      seen[p * 16 + f + 8][room] = true;
      rooms++, s_checks++;
      int shown = room == 137 ? 169 : room == 167 ? 119 : room == 79 ? 190 : room;  // kDungMap_Tab21, kDungMap_Tab22
      bool found = false;
      if (f >= -below && f < above)
        for (int i = 0; i < 25; i++) found |= kDungMap_FloorLayout(p).ptr[(f + below) * 25 + i] == (uint8)shown;
      int q = 8 >> (((link_y_coord >> 8 & 1) * 2) + (link_x_coord >> 8 & 1));
      if (!found) printf("chapter %d: palace %d floor %d room 0x%03X is not on the map\n", c + 1, p, f, room);
      else if (!(save_dung_info[shown] & q)) printf("chapter %d: palace %d floor %d room 0x%03X: Link's quarter is not marked explored (%X)\n", c + 1, p, f, room, save_dung_info[shown] & 15);
    }
    printf("chapter %d: %d rooms; rooms out of reach %d times\n", c + 1, rooms, stuck);
  }
}

static void Game(void) {
  static const struct { int key; const char *name; } kKeys[] = {
    {kUp, "Up"}, {kDown, "Down"}, {kDown, "Down"}, {kLeft, "Left"}, {kDown, "Down"}, {kDown, "Down"}, {kRight, "Right"}, {kLeft, "Left"}, {kRight, "Right"}, {kBumperR, "Page Up"}, {kBumperR, "Page Up"},
    {kBumperL, "Page Down"}, {kBumperL, "Page Down"}, {kBumperL, "Page Down"}, {kBumperL, "Page Down"}, {kBumperR, "V"}, {kBumperL, "C"}};
  Load(256); Run(0, 60);
  s_said[0] = 0;
  Frames(kX, 2);
  for (int i = 0; i < 200 && !DungeonMap_IsOpen(); i++) Frame(0);
  printf("%-10s %s\n", "S", s_said);
  s_said[0] = 0; DungeonMap_Overview(); printf("%-10s %s\n", "M", s_said);
  s_said[0] = 0; DungeonMap_Describe(); printf("%-10s %s\n", "D", s_said);
  for (int k = 0; k < countof(kKeys); k++) { Press(kKeys[k].key); Frames(0, 60); printf("%-10s %s\n", kKeys[k].name, s_said); }
  s_said[0] = 0; DungeonMap_Overview(); printf("%-10s %s\n", "M", s_said);
}

int main(int argc, char **argv) {
  StartGame();
  g_access_config.map_detail = kMapDetail_Standard;
  const char *mode = argc > 1 ? argv[1] : "check";
  if (!strcmp(mode, "say")) SayAll();
  else if (!strcmp(mode, "rooms")) Rooms();
  else if (!strcmp(mode, "marks")) Marks();
  else if (!strcmp(mode, "game")) Game();
  else if (!strcmp(mode, "link")) LinkRooms();
  else Check();
  printf("%d checks, %d failed\n", s_checks, s_fail);
  return s_fail != 0;
}
