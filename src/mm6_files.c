/* mm6_files.c - where the games come from.
 *
 * Mega Man NES Remix needs the six NES games, of which Mega Man 6 is the cartridge that runs. Mega Man 7 (its SNES cartridge) and the
 * unpacked Mega Man 9 and 10 with their downloads are optional: without one, its stages are not there. In a window each game is looked
 * up in this order:
 *   1. the file the command line names: the image itself, --mm1-rom ... --mm5-rom, --mm7-rom. It has to be that game;
 *   2. the file or folder picked in the launcher's Games card (user, 2026-12-26), kept in config.ini [Game] as MegaMan1 ...
 *      MegaMan10. A pick that is gone or has changed is kept there, and the next step looks for the game;
 *   3. a folder: --mm-rom-dir, --mm9-dir, --mm10-dir; not named: roms, mm9 and mm10 beside the program.
 *      Mega Man 7 is looked for among the .nes files, as .sfc or .smc;
 *   4. what is still missing: without --mm-rom-dir the program's own folder and the one around it, then the folders of the games
 *      that were found (KODOS, 2026-12-30: the six were picked by hand, and Mega Man 7 beside them was not seen).
 * Every file is known by its contents, never by its name, so two files that are taken for the same game hold the same data.
 * While an NES game is missing the launcher opens and does not start the game; without the launcher a message says what is missing.
 * A headless run takes what the command line names and nothing else, except that Mega Man 6 itself is looked up in the folders. The
 * QA routes of Mega Man 1-6 run without Mega Man 9 and 10. */
#include "mm6_files.h"
#include "mm6_crossover.h"
#include "mm6_crossover7.h"
#include "mm6_crossover9.h"
#include "mm6_select.h"
#include "cyc_host.h"
#include "cyc_mod.h"
#include "cyc_session.h"
#ifdef CYC_WITH_RECOMP_UI
#include "recomp_launcher.h"
#endif
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
extern char *SDL_GetBasePath(void);                  /* (mm6_macos.c: the Mac app's own folder) */
extern void SDL_free(void *);
#endif

enum { NES = 6, MM6 = 5, SNES7 = 6, WII9, WII10, ROWS };   /* row 0-5: Mega Man 1-6, needed; the others are optional */
enum { DIR_ROMS, DIR_MM9, DIR_MM10, DIRS };
enum { PATH_CAP = 1000 };                               /* (config.ini is read in lines of 1023 bytes) */
static const struct { const char *label, *full, *key, *option; } k_row[ROWS] = {
    {"Mega Man", "Mega Man (USA)", "MegaMan1", "--mm1-rom"},
    {"Mega Man 2", "Mega Man 2 (USA)", "MegaMan2", "--mm2-rom"},
    {"Mega Man 3", "Mega Man 3 (USA)", "MegaMan3", "--mm3-rom"},
    {"Mega Man 4", "Mega Man 4 (USA) (Rev 1 or Rev 0)", "MegaMan4", "--mm4-rom"},
    {"Mega Man 5", "Mega Man 5 (USA)", "MegaMan5", "--mm5-rom"},
    {"Mega Man 6", "Mega Man 6 (USA)", "MegaMan6", NULL},   /* (the command line's own image) */
    {"Mega Man 7", "Mega Man 7 (USA, SNES)", "MegaMan7", "--mm7-rom"},
    {"Mega Man 9", "Mega Man 9 (USA, WiiWare)", "MegaMan9", NULL},
    {"Mega Man 10", "Mega Man 10 (USA, WiiWare)", "MegaMan10", NULL}};
static const struct { const char *option, *name; } k_dir[DIRS] = {{"--mm-rom-dir", "roms"}, {"--mm9-dir", "mm9"}, {"--mm10-dir", "mm10"}};
static struct { char pick[PATH_CAP], path[1100]; signed char ok, refused; } s_row[ROWS];   /* refused: the command line's file is another one */
static char s_dir[DIRS][1100];
static signed char s_dir_ok[DIRS];                      /* (headless) the folder's answer + 1; 0: not read yet */
static int s_window, s_running, s_no_mm6;

static int wii_game(int row) { return row == WII9 ? 9 : 10; }
static void set_path(int row, const char *path) { snprintf(s_row[row].path, sizeof s_row[row].path, "%s", path); }

/* ---- one game ------------------------------------------------------------- */
static int use_rom(int row, const char *path)
{
    if (row == SNES7) {
        if (!mm6_crossover_set_mm7_rom(path)) return 0;
        set_path(row, path);
        return s_row[row].ok = 1;
    }
    static int (*const set[NES - 1])(const char *) = {mm6_crossover_set_mm1_rom, mm6_crossover_set_mm2_rom, mm6_crossover_set_mm3_rom,
                                                      mm6_crossover_set_mm4_rom, mm6_crossover_set_mm5_rom};
    if (row == MM6 ? mm6_select_identify(path) != 6 : !mm6_select_add_rom(path, row + 1) || !set[row](path)) return 0;
    set_path(row, path);
    return s_row[row].ok = 1;
}
/* 1: the whole game with its downloads is there. Nothing of a folder read before stays: the answer is this folder's. */
static int use_folder(int row, const char *dir)
{
    const int game = wii_game(row);
    mm6_crossover_forget_wii(game);
    set_path(row, dir);
    if (game == 9) mm6_crossover_set_mm9_dir(dir); else mm6_crossover_set_mm10_dir(dir);
    return s_row[row].ok = mm6_crossover_has_wii(game) > 0;
}

/* ---- the folders ---------------------------------------------------------- */
static void beside_program(char *out, size_t cap, const char *name)
{
#ifdef _WIN32
    /* relative to the program's folder when that is the current one, as from Play.bat or the Explorer: a path with letters
     * outside the computer's code page cannot be opened by its full name on an older Windows */
    char exe[900]; DWORD n = GetModuleFileNameA(NULL, exe, sizeof exe); char *cut = n && n < sizeof exe ? strrchr(exe, '\\') : NULL;
    if (cut) *cut = 0;
    const DWORD here = GetFileAttributesA(name);
    if (!cut || (here != INVALID_FILE_ATTRIBUTES && (here & FILE_ATTRIBUTE_DIRECTORY))) snprintf(out, cap, "%s", name);
    else snprintf(out, cap, "%s\\%s", exe, name);
#else
    char *base = SDL_GetBasePath();
    snprintf(out, cap, "%s%s", base ? base : "", name);
    SDL_free(base);
#endif
}
static void name_dirs(void)
{
    for (int i = 0; i < DIRS; ++i) {
        const char *given = cyc_session_option_value(k_dir[i].option);
        if (given) snprintf(s_dir[i], sizeof s_dir[i], "%s", given);
        else beside_program(s_dir[i], sizeof s_dir[i], k_dir[i].name);
    }
}
static int headless_dir(int which, const char *dir)
{
    if (s_dir_ok[which] && !strcmp(s_dir[which], dir)) return s_dir_ok[which] - 1;
    snprintf(s_dir[which], sizeof s_dir[which], "%s", dir);
    const int ok = which == DIR_ROMS ? mm6_select_add_dir(dir) : which == DIR_MM9 ? mm6_crossover_set_mm9_dir(dir) : mm6_crossover_set_mm10_dir(dir);
    s_dir_ok[which] = (signed char)(!!ok + 1);
    return ok;
}

/* Mega Man 7 in the folder of the .nes files: only a file of its size is read */
static int is_snes(const char *name)                    /* .sfc or .smc */
{
    const size_t len = strlen(name);
    if (len < 5 || name[len - 4] != '.' || (name[len - 3] | 32) != 's') return 0;
    const char b = (char)(name[len - 2] | 32), c = (char)(name[len - 1] | 32);
    return (b == 'f' && c == 'c') || (b == 'm' && c == 'c');
}
static int find_mm7(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    int ok = 0;
    while (!ok && (e = readdir(d))) {
        char path[sizeof s_row[0].path];
        if (is_snes(e->d_name) && snprintf(path, sizeof path, "%s/%s", dir, e->d_name) < (int)sizeof path) ok = use_rom(SNES7, path);
    }
    closedir(d);
    return ok;
}

/* 4.: every game that is still missing, from one more folder. A file the command line names is not replaced. */
static void look_in(const char *dir)
{
    int want = 0;
    for (int row = 0; row < NES; ++row) want |= !s_row[row].ok && !s_row[row].refused;
    if (want) {
        static Mm6RomPaths found;
        mm6_select_scan_dir(dir, found);
        for (int row = 0; row < NES; ++row) if (!s_row[row].ok && !s_row[row].refused && found[row + 1][0]) use_rom(row, found[row + 1]);
    }
    if (!s_row[SNES7].ok && !s_row[SNES7].refused) (void)find_mm7(dir);
}
static void look_beside(const char *file)               /* in the folder of a game that is there */
{
    char dir[sizeof s_row[0].path];
    snprintf(dir, sizeof dir, "%s", file);
    char *cut = strrchr(dir, '/');
#ifdef _WIN32
    char *back = strrchr(dir, '\\');
    if (back && (!cut || back > cut)) cut = back;
#endif
    if (!cut) snprintf(dir, sizeof dir, ".");
    else cut[1] = 0;                                    /* (with its slash: "C:\" is not "C:") */
    look_in(dir);
}
static void look_around(void)
{
    if (!cyc_session_option_value(k_dir[DIR_ROMS].option)) {
        char dir[1100];
#ifdef _WIN32
        char exe[900], here[900];
        const DWORD n = GetModuleFileNameA(NULL, exe, sizeof exe), h = GetCurrentDirectoryA(sizeof here, here);
        char *cut = n && n < sizeof exe ? strrchr(exe, '\\') : NULL;
        if (cut) *cut = 0;
        const int inside = !cut || (h && h < sizeof here && !lstrcmpiA(exe, here));   /* relative, as in beside_program */
        snprintf(dir, sizeof dir, "%s", inside ? "." : exe);
        look_in(dir);
        snprintf(dir, sizeof dir, "%s%s", inside ? "" : exe, inside ? ".." : "\\..");
        look_in(dir);
#else
        beside_program(dir, sizeof dir, ".");
        look_in(dir);
        beside_program(dir, sizeof dir, "..");
        look_in(dir);
#endif
    }
    for (int row = 0; row < NES && !s_row[SNES7].ok; ++row) if (s_row[row].ok) look_beside(s_row[row].path);
}

/* ---- the search ----------------------------------------------------------- */
const char *mm6_files_find(void *ctx, const char *given)
{
    static Mm6RomPaths found;
    (void)ctx;
    if (cyc_mod_headless()) {                           /* (no image named) */
        name_dirs();
        for (int i = 0; i < DIRS; ++i) { char dir[sizeof s_dir[0]]; memcpy(dir, s_dir[i], sizeof dir); headless_dir(i, dir); }
        mm6_select_scan_dir(s_dir[DIR_ROMS], found);
        s_no_mm6 = !found[6][0];
        if (s_no_mm6 && !mm6_files_ready(NULL, true)) exit(1);
        return found[6];
    }
    s_window = 1;
    name_dirs();
    int want = 0;
    for (int row = 0; row < NES; ++row) {
        const char *named = row == MM6 ? given : cyc_session_option_value(k_row[row].option);
        if (named) { s_row[row].refused = !use_rom(row, named); continue; }
        if (s_row[row].pick[0] && use_rom(row, s_row[row].pick)) continue;
        want = 1;
    }
    if (want) {
        mm6_select_scan_dir(s_dir[DIR_ROMS], found);
        for (int row = 0; row < NES; ++row) if (!s_row[row].ok && !s_row[row].refused && found[row + 1][0]) use_rom(row, found[row + 1]);
    }
    const char *mm7 = cyc_session_option_value(k_row[SNES7].option);
    if (mm7) s_row[SNES7].refused = !use_rom(SNES7, mm7);
    else if (!s_row[SNES7].pick[0] || !use_rom(SNES7, s_row[SNES7].pick)) (void)find_mm7(s_dir[DIR_ROMS]);
    look_around();
    for (int row = WII9; row <= WII10; ++row)
        if (!s_row[row].pick[0] || !use_folder(row, s_row[row].pick)) {
            const char *dir = s_dir[row == WII9 ? DIR_MM9 : DIR_MM10];
            if (!use_folder(row, dir) && mm6_crossover_has_wii(wii_game(row)) == -1 && s_row[row].pick[0]) use_folder(row, s_row[row].pick);   /* neither: speak of the pick */
        }
    return s_row[MM6].ok ? s_row[MM6].path : given;
}
int mm6_files_option(const char *name, const char *value)
{
    for (int row = 0; row < MM6; ++row)
        if (!strcmp(name, k_row[row].option)) return s_window || use_rom(row, value);   /* (in a window mm6_files_find took it) */
    if (!strcmp(name, k_row[SNES7].option)) return s_window || use_rom(SNES7, value);
    for (int i = 0; i < DIRS; ++i)
        if (!strcmp(name, k_dir[i].option)) return s_window || headless_dir(i, value);
    return -1;
}

/* ---- what is missing ------------------------------------------------------ */
static int have(int row)
{
    if (s_window) return s_row[row].ok;
    switch (row) {
    case 0: return mm6_crossover_has_mm1();
    case 1: return mm6_crossover_has_mm2();
    case 2: return mm6_crossover_has_mm3();
    case 3: return mm6_crossover_has_mm4();
    case 4: return mm6_crossover_has_mm5();
    case MM6: return !s_no_mm6;                         /* (an image that is named was checked by the engine) */
    default: return 1;                                  /* (the others are not asked for) */
    }
}
/* the downloads that are not in the folder, by name: "Hero Mode, Endless Attack" */
static const char *missing_dlc(int row)
{
    static char text[160];
    int n = 0;
    text[0] = 0;
    for (int i = 0; i < MM6X_WII_DLC; ++i) {
        const char *name;
        if (!mm6_crossover_wii_dlc(wii_game(row), i, &name)) n += snprintf(text + n, sizeof text - (size_t)n, "%s%s", n ? ", " : "", name);
    }
    return text;
}
/* why a game of the list is not there, for the player */
static const char *why_not(int row)
{
    static char text[200];
    if (s_row[row].refused) return "The file on the command line is not this game";
    if (row < WII9) return s_row[row].pick[0] ? "The picked file is gone or has changed" : "Not found";
    switch (mm6_crossover_has_wii(wii_game(row))) {
    case -2: snprintf(text, sizeof text, "DLC missing: %s", missing_dlc(row)); return text;
    case -1: return mm6_crossover_part_wii(wii_game(row)) ? "Files are missing, or are another version's" : s_row[row].pick[0] ? "The picked folder is gone or has changed" : "Not found";
    default: return "Not found";
    }
}
bool mm6_files_ready(void *ctx, bool tell)
{
    (void)ctx;
    char text[8192];
    int n = snprintf(text, sizeof text, "Mega Man NES Remix needs Mega Man 1 to 6 (all USA versions).\n\nMissing:\n");
    int missing = 0;
    for (int row = 0; row < NES; ++row) {
        if (have(row)) continue;
        missing = 1;
        const char *why = s_window ? why_not(row) : "Not found";
        n += snprintf(text + n, sizeof text - (size_t)n, "  %s%s%s\n", k_row[row].full, strcmp(why, "Not found") ? ": " : "", strcmp(why, "Not found") ? why : "");
    }
    if (!missing || !tell) return !missing;
    if (!s_dir[DIR_ROMS][0]) beside_program(s_dir[DIR_ROMS], sizeof s_dir[0], k_dir[DIR_ROMS].name);
    n += snprintf(text + n, sizeof text - (size_t)n, "\nPut the .nes files, under any name, in this folder:\n%s\n", s_dir[DIR_ROMS]);
    if (s_window) snprintf(text + n, sizeof text - (size_t)n, "\nOr pick them in the launcher.\n");
    fprintf(stderr, "[remix] %s\n", text);
    if (!cyc_mod_headless()) cyc_sdl_error_box("Mega Man NES Remix: games missing", text);
    return false;
}
void mm6_files_power(void)
{
    if (s_running++) return;
    if (!mm6_files_ready(NULL, true)) exit(1);
    if (s_window) for (int row = WII9; row <= WII10; ++row) if (!s_row[row].ok) mm6_crossover_forget_wii(wii_game(row));   /* not half of it */
}

/* ---- config.ini [Game] ---------------------------------------------------- */
void mm6_files_load_setting(void *ctx, const char *key, const char *value)
{
    (void)ctx;
    for (int row = 0; row < ROWS; ++row)
        if (!strcmp(key, k_row[row].key)) snprintf(s_row[row].pick, sizeof s_row[row].pick, "%s", value);
}
void mm6_files_save_settings(void *ctx, FILE *f)
{
    (void)ctx;
    int any = 0;
    for (int row = 0; row < ROWS; ++row) any |= s_row[row].pick[0];
    if (any) fprintf(f, "# the games picked in the launcher; one that is not here is looked for in the folders\n");
    for (int row = 0; row < ROWS; ++row) if (s_row[row].pick[0]) fprintf(f, "%s = %s\n", k_row[row].key, s_row[row].pick);
}

/* ---- the launcher --------------------------------------------------------- */
#ifdef CYC_WITH_RECOMP_UI
static int row_get(void *ctx, int row, RecompLauncherCGameFile *out)
{
    (void)ctx;
    snprintf(out->label, sizeof out->label, "%s", k_row[row].label);
    out->folder = row >= WII9;
    out->boot = row == MM6;
    if (row >= NES && !s_row[row].ok) {                 /* optional: PLAY does not wait for it */
        const char *why = why_not(row);
        out->ok = 1;
        if (!strcmp(why, "Not found")) snprintf(out->status, sizeof out->status, "optional, not added");
        else snprintf(out->status, sizeof out->status, "optional, not used: %s", why);
        return 0;
    }
    out->ok = s_row[row].ok;
    snprintf(out->status, sizeof out->status, "%s", !out->ok ? why_not(row) : row >= WII9 ? "+ DLC" : "");   /* (a folder is ok with all its downloads) */
    const char *path = out->ok || row >= WII9 ? s_row[row].path : s_row[row].pick;
#ifdef _WIN32
    const DWORD n = row >= WII9 && path[0] ? GetFullPathNameA(path, sizeof out->path, out->path, NULL) : 0;   /* ("mm9" beside the program) its dialog opens there only by the full name */
    if (n && n < sizeof out->path) return 0;
#endif
    snprintf(out->path, sizeof out->path, "%s", path);
    return 0;
}
static int row_choose(void *ctx, int row, const char *path, char *error, size_t cap)
{
    (void)ctx;
    if (strlen(path) >= PATH_CAP || strpbrk(path, "\r\n")) { snprintf(error, cap, "The path of this file is too long to be remembered."); return 1; }
    if (row == SNES7) {
        if (!use_rom(row, path)) {
            snprintf(error, cap, "That file is not %s, or it was changed. The remix needs the unchanged USA game (.sfc or .smc).", k_row[row].full);
            return 1;
        }
    } else if (row < NES) {
        const int is = mm6_select_identify(path);
        if (is != row + 1 || !use_rom(row, path)) {
            if (is && is != row + 1) snprintf(error, cap, "That file is %s. This row needs %s.", k_row[is - 1].label, k_row[row].full);
            else snprintf(error, cap, "That file is not %s, or it was changed. The remix needs the unchanged USA game.", k_row[row].full);
            return 1;
        }
    } else {
        char before[sizeof s_row[row].path];
        memcpy(before, s_row[row].path, sizeof before);
        if (!use_folder(row, path)) {
            const int has = mm6_crossover_has_wii(wii_game(row)), part = mm6_crossover_part_wii(wii_game(row));
            const char *name = k_row[row].label;
            if (has == -2) snprintf(error, cap, "%s is there, but not all of its DLC. Missing: %s. It belongs in the folder dlc, beside game.", name, missing_dlc(row));
            else if (part) snprintf(error, cap, "Some files of %s are missing in that folder, or are another version's. The remix needs the USA version.", name);
            else snprintf(error, cap, "%s is not in that folder. Pick the folder with its two folders, game and dlc.", name);
            use_folder(row, before);                    /* what was there stays */
            return 1;
        }
    }
    snprintf(s_row[row].pick, sizeof s_row[row].pick, "%s", path);
    s_row[row].refused = 0;
    if (row < NES) look_beside(path);                   /* one pick brings the others of its folder */
    return 0;
}
static const char *rows_locked(void *ctx) { (void)ctx; return s_running ? "To change the games, quit and start again." : NULL; }
static const char *const k_nes[] = {"*.nes", "*.NES", "*.sfc", "*.SFC", "*.smc", "*.SMC"};
const RecompLauncherCGameFiles mm6_files_list = {.heading = "GAMES", .count = ROWS, .patterns = k_nes, .pattern_count = 6, .filter_description = "NES or SNES game",
    .get = row_get, .choose = row_choose, .locked = rows_locked, .hint = "Pick one game, and the others in its folder are found too. Mega Man 7, 9 and 10 are optional."};
#endif
