// Draws every room with the game's own code, in its own artwork, and notes which of the room's things drew each tile (written
// 2027-01-01). No window. Build and run it with run.ps1; README.md tells how it is used. Modes:
//   layout      Which rooms belong to which dungeon, for themes.py.
//   rooms       For each "room entrance" line of a list: a picture (r104_03.ppm: room, main set) and the notes (.bin) of the
//               whole room. Leaves out people, enemies and Link, and lights dark rooms.
//   flip        The same with the blue and orange blocks switched over (f104_03.ppm).
//   opened      The same with every chest opened (o104_03.ppm).
//   withpeople  Also the screen as played, a quarter of the room at a time (p104_0.ppm to _3), and where each sprite is.
//   tiles       Also the whole store of background tiles, with its colours (t104.bin).
#include "windowless.h"
#include "src/dungeon.h"
#include "src/messaging.h"
#include "src/assets.h"
static void ModTick(void) {}
// Filled by the wrapped drawing routine in dungeon_hooked.c: what drew each tile of the two layers, and which one of its kind.
extern uint16 g_art_id[8192], g_art_nr[8192];
extern int g_art_count;
static const uint8 kCount[14] = {3,5,2,3,7,3,2,3,2,8,6,3,4,8};
static uint8 px[256 * 4 * 480], room_px[512 * 512 * 3];

static void Draw(bool both) {
  Ppu *p = g_zenv.ppu;
  HDMAEN_copy = 0; irq_flag = 0;
  p->extraLeftRight = 0, p->extraLeftCur = p->extraRightCur = p->extraBottomCur = 0;
  for (int i = 0; i < 2; i++) p->screenEnabled[i] &= both ? 3 : 2, p->screenWindowed[i] = 0;
  if (!both) p->screenEnabled[0] = 2, p->screenEnabled[1] = 0;
  int row = (dungeon_room_index >> 4) * 512, col = (dungeon_room_index & 15) * 512;
  static const int ys[3] = {0, 224, 288};
  for (int j = 0; j < 3; j++) for (int i = 0; i < 2; i++) {
    for (int b = 0; b < 2; b++) p->bgLayer[b].hScroll = i * 256, p->bgLayer[b].vScroll = ys[j] - 0;
    memset(px, 0, sizeof(px));
    ZeldaDrawPpuFrame(px, 256 * 4, 1);
    for (int y = 0; y < 224; y++) for (int x = 0; x < 256; x++) {
      uint8 *s = px + y * 1024 + x * 4, *d = room_px + ((y + ys[j]) * 512 + x + i * 256) * 3;
      d[0] = s[2], d[1] = s[1], d[2] = s[0];
    }
  }
}

int main(int argc, char **argv) {
  StartGame();
  if (!strcmp(argv[1], "layout")) {
    for (int p = 0; p < 14; p++) {
      const uint8 *l = kDungMap_FloorLayout(p).ptr;
      printf("palace %2d x:", p);
      for (int i = 0; i < kCount[p] * 25; i++) if (l[i] != 15) printf(" %02X", l[i]);
      printf("\n");
    }
    return 0;
  }
  FILE *f = fopen(argv[2], "r"); int r, e, dark;
  while (fscanf(f, "%d %d", &r, &e) == 2) {
    Load(256 + 1); Run(0, 10);
    uint16 room = kEntranceData_rooms[e], sx = kEntranceData_scrollX[e], sy = kEntranceData_scrollY[e], plx = kEntranceData_playerX[e], ply = kEntranceData_playerY[e], cx = kEntranceData_cameraX[e], cy = kEntranceData_cameraY[e];
    uint8 rel[8], q1 = kEntranceData_quadrant1[e], q2 = kEntranceData_quadrant2[e]; memcpy(rel, kEntranceData_relativeCoords + e * 8, 8);
    int top = (r >> 4) * 512, left = (r & 15) * 512;
    if (room != r) {
      kEntranceData_rooms[e] = r; kEntranceData_scrollX[e] = left; kEntranceData_scrollY[e] = top + 16;
      kEntranceData_playerX[e] = left + 120, kEntranceData_playerY[e] = top + 120, kEntranceData_cameraX[e] = 127, kEntranceData_cameraY[e] = 135;
      uint8 n[8] = {top >> 8, top >> 8, top >> 8, (top >> 8) + 1, left >> 8, left >> 8, left >> 8, (left >> 8) + 1}; memcpy(kEntranceData_relativeCoords + e * 8, n, 8);
      kEntranceData_quadrant1[e] = 0, kEntranceData_quadrant2[e] = 0;
    }
    uint8 *head = (uint8 *)GetRoomHeaderPtr(r), head0 = head[0]; dark = head0 & 1; head[0] &= ~1;
    memset(save_dung_info, 0, 296 * 2);
    if (!strcmp(argv[1], "opened")) save_dung_info[r] = 0x3f0;  // the six bits for chests
    which_entrance = e; main_module_index = 6; submodule_index = 0; subsubmodule_index = 0; player_is_indoors = 1; nmi_load_bg_from_vram = 0;
    int n = 0; for (; n < 600; n++) { Run(0, 1); if (main_module_index == 7 && submodule_index == 0) break; }
    bool flip = strstr(argv[1], "flip") != NULL;  // the coloured blocks the other way round, by the game's own steps
    if (flip) { orange_blue_barrier_state ^= 1; submodule_index = 22; subsubmodule_index = 0; int k = 0; do Run(0, 1); while (submodule_index && ++k < 60); Run(0, 1); printf("flipped in %d frames, state %d\n", k, orange_blue_barrier_state); }
    bool masked = false; for (int i = 0; i < 8192; i++) masked |= g_art_id[i] == 0xfaa;
    bool ok = n < 600 && dungeon_room_index == r;
    if (strstr(argv[1], "people")) {  // the screen as played, with the sprites, scrolled to each quarter in turn
      for (int q = 0; q < 4; q++) {
        int qx = left + (q & 1) * 256, qy = top + (q >> 1) * 256 + 16; BG2HOFS_copy2 = BG1HOFS_copy2 = qx, BG2VOFS_copy2 = BG1VOFS_copy2 = qy;
        link_x_coord = qx + 120, link_y_coord = qy + 200; Run(0, 3); BG2HOFS_copy2 = BG1HOFS_copy2 = qx, BG2VOFS_copy2 = BG1VOFS_copy2 = qy; Run(0, 1);
        for (int k = 0; k < 16; k++) if (sprite_state[k]) printf("  quarter %d sprite %02X at %d,%d\n", q, sprite_type[k], Sprite_GetX(k) - left, Sprite_GetY(k) - top);
        HDMAEN_copy = 0; memset(px, 0, sizeof(px)); g_zenv.ppu->extraLeftRight = 0; g_zenv.ppu->extraLeftCur = g_zenv.ppu->extraRightCur = g_zenv.ppu->extraBottomCur = 0; ZeldaDrawPpuFrame(px, 1024, 1);
        char nq[64]; snprintf(nq, 64, "p%03X_%d.ppm", r, q); FILE *oq = fopen(nq, "wb"); fprintf(oq, "P6 256 224 255\n");
        for (int i = 0; i < 256 * 224; i++) { uint8 c[3] = {px[i * 4 + 2], px[i * 4 + 1], px[i * 4]}; fwrite(c, 1, 3, oq); } fclose(oq);
      }
    }
    if (!strcmp(argv[1], "tiles")) {  // the whole store of background tiles as this room has it, with its colours
      char nt[64]; snprintf(nt, 64, "t%03X.bin", r); FILE *ot = fopen(nt, "wb"); int adr = g_zenv.ppu->bgLayer[1].tileAdr;
      for (int i = 0; i < 1024 * 16; i++) fwrite(&g_zenv.ppu->vram[(adr + i) & 0x7fff], 2, 1, ot); fwrite(g_zenv.ppu->cgram, 2, 256, ot); fclose(ot);
    }
    Draw(!masked);
    char nm[64]; snprintf(nm, 64, "%s%03X_%02d.ppm", flip ? "f" : !strcmp(argv[1], "opened") ? "o" : "r", r, main_tile_theme_index);
    FILE *o = fopen(nm, "wb"); fprintf(o, "P6 512 512 255\n"); fwrite(room_px, 1, sizeof(room_px), o); fclose(o);
    snprintf(nm, 64, "%s%03X_%02d.bin", flip ? "f" : !strcmp(argv[1], "opened") ? "o" : "r", r, main_tile_theme_index);
    o = fopen(nm, "wb"); fwrite(g_art_id, 2, 8192, o); fwrite(g_art_nr, 2, 8192, o); fwrite(dung_bg2, 2, 4096, o); fwrite(dung_bg1, 2, 4096, o); fwrite(dung_bg2_attr_table, 1, 4096, o); fwrite(dung_bg1_attr_table, 1, 4096, o); fclose(o);
    printf("ROOM %03X entrance %02X theme %d %d palette %d frames %d dark %d mask %d bg2 %d things %d %s\n", r, e, main_tile_theme_index, aux_tile_theme_index, head[1], n, dark, masked, dung_hdr_bg2_properties, g_art_count, ok ? "ok" : "BAD");
    head[0] = head0;
    kEntranceData_rooms[e] = room, kEntranceData_scrollX[e] = sx, kEntranceData_scrollY[e] = sy, kEntranceData_playerX[e] = plx, kEntranceData_playerY[e] = ply, kEntranceData_cameraX[e] = cx, kEntranceData_cameraY[e] = cy;
    memcpy(kEntranceData_relativeCoords + e * 8, rel, 8); kEntranceData_quadrant1[e] = q1, kEntranceData_quadrant2[e] = q2;
  }
  return 0;
}
