/*
 * Music Playlist System - Single-File Interactive GUI (Win32 + DSA in C)
 *
 * DSA Concepts Applied:
 *   1. Structures        : Song, PlaylistNode, GenreTreeNode, MusicSystem
 *   2. Array             : SongCatalog (fixed-size master song library)
 *   3. Doubly LinkedList : Playlist (prev/next navigation, switch, remove)
 *   4. Stack (LIFO)      : HistoryStack (recently played songs)
 *   5. Queue (Circular)  : UpNextQueue (prioritized song requests)
 *   6. Tree (BST)        : GenreTreeNode (sorted genre index & lookup)
 *
 * Compile (single file, no .h needed):
 *   gcc music_playlist_gui.c -o music_playlist_gui.exe
 */

#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define _STRSAFE_H_INCLUDED_
#include <windows.h>
#include <dshow.h>
#include <commdlg.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * DSA DATA STRUCTURES
 * ========================================================================= */
#define MAX_TITLE_LEN   100
#define MAX_ARTIST_LEN  80
#define MAX_GENRE_LEN   40
#define MAX_CATALOG     50
#define MAX_STACK_SIZE  100
#define MAX_QUEUE_SIZE  50

typedef struct {
    int  id;
    char title[MAX_TITLE_LEN];
    char artist[MAX_ARTIST_LEN];
    char genre[MAX_GENRE_LEN];
    int  durationSec;
    char filePath[MAX_PATH];
} Song;

/* Array */
typedef struct {
    Song songs[MAX_CATALOG];
    int  count;
} SongCatalog;

/* Doubly Linked List */
typedef struct PlaylistNode {
    Song song;
    struct PlaylistNode *prev;
    struct PlaylistNode *next;
} PlaylistNode;

typedef struct {
    PlaylistNode *head;
    PlaylistNode *tail;
    PlaylistNode *current;
    int count;
} Playlist;

/* Stack */
typedef struct {
    Song items[MAX_STACK_SIZE];
    int  top;
} HistoryStack;

/* Circular Queue */
typedef struct {
    Song items[MAX_QUEUE_SIZE];
    int  front;
    int  rear;
    int  count;
} UpNextQueue;

/* Binary Search Tree */
typedef struct GenreSongNode {
    Song song;
    struct GenreSongNode *next;
} GenreSongNode;

typedef struct GenreTreeNode {
    char genre[MAX_GENRE_LEN];
    GenreSongNode *songsHead;
    struct GenreTreeNode *left;
    struct GenreTreeNode *right;
} GenreTreeNode;

typedef struct {
    SongCatalog    catalog;
    Playlist       playlist;
    HistoryStack   history;
    UpNextQueue    upNext;
    GenreTreeNode *genreTree;
    int            nextSongId;
} MusicSystem;

/* =========================================================================
 * HELPERS & DSA IMPLEMENTATION
 * ========================================================================= */
static int ciStrCmp(const char *a, const char *b) {
    while (*a && *b) {
        int diff = tolower((unsigned char)*a) - tolower((unsigned char)*b);
        if (diff != 0) return diff;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static void safeCopy(char *dest, const char *src, size_t maxLen) {
    if (maxLen == 0) return;
    strncpy(dest, src, maxLen - 1);
    dest[maxLen - 1] = '\0';
}

/* Stack operations */
static void pushHistory(HistoryStack *stack, Song song) {
    if (stack->top >= MAX_STACK_SIZE - 1) {
        for (int i = 1; i <= stack->top; i++) {
            stack->items[i - 1] = stack->items[i];
        }
        stack->items[stack->top] = song;
        return;
    }
    stack->items[++stack->top] = song;
}

static int popHistory(HistoryStack *stack, Song *outSong) {
    if (stack->top < 0) return 0;
    *outSong = stack->items[stack->top--];
    return 1;
}

/* Queue operations */
static int enqueueUpNext(UpNextQueue *q, Song song) {
    if (q->count >= MAX_QUEUE_SIZE) return 0;
    q->rear = (q->rear + 1) % MAX_QUEUE_SIZE;
    q->items[q->rear] = song;
    q->count++;
    return 1;
}

static int dequeueUpNext(UpNextQueue *q, Song *outSong) {
    if (q->count == 0) return 0;
    *outSong = q->items[q->front];
    q->front = (q->front + 1) % MAX_QUEUE_SIZE;
    q->count--;
    return 1;
}

/* Genre BST operations */
static GenreTreeNode *createGenreNode(Song song) {
    GenreTreeNode *node = (GenreTreeNode *)malloc(sizeof(GenreTreeNode));
    if (!node) return NULL;
    safeCopy(node->genre, song.genre, MAX_GENRE_LEN);
    node->left = NULL;
    node->right = NULL;
    GenreSongNode *sNode = (GenreSongNode *)malloc(sizeof(GenreSongNode));
    if (!sNode) {
        free(node);
        return NULL;
    }
    sNode->song = song;
    sNode->next = NULL;
    node->songsHead = sNode;
    return node;
}

static GenreTreeNode *insertIntoGenreTree(GenreTreeNode *root, Song song) {
    if (!root) return createGenreNode(song);
    int cmp = ciStrCmp(song.genre, root->genre);
    if (cmp < 0) {
        root->left = insertIntoGenreTree(root->left, song);
    } else if (cmp > 0) {
        root->right = insertIntoGenreTree(root->right, song);
    } else {
        GenreSongNode *curr = root->songsHead;
        while (curr) {
            if (curr->song.id == song.id) return root;
            if (!curr->next) break;
            curr = curr->next;
        }
        GenreSongNode *sNode = (GenreSongNode *)malloc(sizeof(GenreSongNode));
        if (sNode) {
            sNode->song = song;
            sNode->next = NULL;
            if (curr) curr->next = sNode;
            else root->songsHead = sNode;
        }
    }
    return root;
}

static GenreTreeNode *detachMinGenreNode(GenreTreeNode *node, GenreTreeNode **outMin) {
    if (!node->left) {
        *outMin = node;
        return node->right;
    }
    node->left = detachMinGenreNode(node->left, outMin);
    return node;
}

static GenreTreeNode *removeFromGenreTree(GenreTreeNode *root, const char *genre, int songId) {
    if (!root) return NULL;
    int cmp = ciStrCmp(genre, root->genre);
    if (cmp < 0) {
        root->left = removeFromGenreTree(root->left, genre, songId);
    } else if (cmp > 0) {
        root->right = removeFromGenreTree(root->right, genre, songId);
    } else {
        GenreSongNode *curr = root->songsHead;
        GenreSongNode *prev = NULL;
        while (curr) {
            if (curr->song.id == songId) {
                if (!prev) root->songsHead = curr->next;
                else prev->next = curr->next;
                free(curr);
                break;
            }
            prev = curr;
            curr = curr->next;
        }
        if (!root->songsHead) {
            if (!root->left) {
                GenreTreeNode *r = root->right;
                free(root);
                return r;
            } else if (!root->right) {
                GenreTreeNode *l = root->left;
                free(root);
                return l;
            } else {
                GenreTreeNode *succ = NULL;
                root->right = detachMinGenreNode(root->right, &succ);
                safeCopy(root->genre, succ->genre, MAX_GENRE_LEN);
                root->songsHead = succ->songsHead;
                free(succ);
            }
        }
    }
    return root;
}

static const GenreTreeNode *searchGenreNode(const GenreTreeNode *root, const char *genre) {
    while (root) {
        int cmp = ciStrCmp(genre, root->genre);
        if (cmp == 0) return root;
        root = (cmp < 0) ? root->left : root->right;
    }
    return NULL;
}

static void freeGenreTree(GenreTreeNode *root) {
    if (!root) return;
    freeGenreTree(root->left);
    freeGenreTree(root->right);
    GenreSongNode *s = root->songsHead;
    while (s) {
        GenreSongNode *next = s->next;
        free(s);
        s = next;
    }
    free(root);
}

/* Catalog & Playlist operations */
static int addSongToCatalog(MusicSystem *sys, const char *title, const char *artist,
                            const char *genre, int durationSec, const char *filePath) {
    if (sys->catalog.count >= MAX_CATALOG) return -1;
    Song *s = &sys->catalog.songs[sys->catalog.count++];
    s->id = sys->nextSongId++;
    safeCopy(s->title, title, MAX_TITLE_LEN);
    safeCopy(s->artist, artist, MAX_ARTIST_LEN);
    safeCopy(s->genre, genre, MAX_GENRE_LEN);
    s->durationSec = (durationSec > 0) ? durationSec : 180;
    if (filePath && filePath[0] != '\0') {
        const char *p = filePath;
        while (*p == ' ' || *p == '"') p++;
        safeCopy(s->filePath, p, MAX_PATH);
        size_t len = strlen(s->filePath);
        while (len > 0 && (s->filePath[len - 1] == ' ' || s->filePath[len - 1] == '"')) {
            s->filePath[--len] = '\0';
        }
    } else {
        s->filePath[0] = '\0';
    }
    return s->id;
}

static PlaylistNode *findPlaylistNodeById(const Playlist *pl, int id) {
    PlaylistNode *curr = pl->head;
    while (curr) {
        if (curr->song.id == id) return curr;
        curr = curr->next;
    }
    return NULL;
}

static int addSongToPlaylist(MusicSystem *sys, Song song) {
    if (findPlaylistNodeById(&sys->playlist, song.id)) return 0;
    PlaylistNode *node = (PlaylistNode *)malloc(sizeof(PlaylistNode));
    if (!node) return -1;
    node->song = song;
    node->next = NULL;
    node->prev = sys->playlist.tail;
    if (sys->playlist.tail) sys->playlist.tail->next = node;
    else {
        sys->playlist.head = node;
        sys->playlist.current = node;
    }
    sys->playlist.tail = node;
    sys->playlist.count++;
    sys->genreTree = insertIntoGenreTree(sys->genreTree, song);
    return 1;
}

static int removeSongFromPlaylist(MusicSystem *sys, int songId) {
    PlaylistNode *target = findPlaylistNodeById(&sys->playlist, songId);
    if (!target) return 0;
    char genreCopy[MAX_GENRE_LEN];
    safeCopy(genreCopy, target->song.genre, MAX_GENRE_LEN);

    if (target->prev) target->prev->next = target->next;
    else sys->playlist.head = target->next;
    if (target->next) target->next->prev = target->prev;
    else sys->playlist.tail = target->prev;
    if (sys->playlist.current == target) {
        sys->playlist.current = target->next ? target->next : target->prev;
    }
    free(target);
    sys->playlist.count--;
    sys->genreTree = removeFromGenreTree(sys->genreTree, genreCopy, songId);
    return 1;
}

static int playNextSong(MusicSystem *sys) {
    Song queued;
    if (dequeueUpNext(&sys->upNext, &queued)) {
        if (sys->playlist.current) pushHistory(&sys->history, sys->playlist.current->song);
        PlaylistNode *node = findPlaylistNodeById(&sys->playlist, queued.id);
        if (!node) {
            addSongToPlaylist(sys, queued);
            node = findPlaylistNodeById(&sys->playlist, queued.id);
        }
        if (node) sys->playlist.current = node;
        return 2;
    }
    if (!sys->playlist.current || !sys->playlist.current->next) return 0;
    pushHistory(&sys->history, sys->playlist.current->song);
    sys->playlist.current = sys->playlist.current->next;
    return 1;
}

static int playPreviousSong(MusicSystem *sys) {
    if (sys->playlist.current && sys->playlist.current->prev) {
        pushHistory(&sys->history, sys->playlist.current->song);
        sys->playlist.current = sys->playlist.current->prev;
        return 1;
    }
    Song prevSong;
    if (popHistory(&sys->history, &prevSong)) {
        PlaylistNode *node = findPlaylistNodeById(&sys->playlist, prevSong.id);
        if (node) {
            sys->playlist.current = node;
            return 2;
        }
    }
    return 0;
}

static void initMusicSystem(MusicSystem *sys) {
    sys->catalog.count = 0;
    sys->playlist.head = NULL;
    sys->playlist.tail = NULL;
    sys->playlist.current = NULL;
    sys->playlist.count = 0;
    sys->history.top = -1;
    sys->upNext.front = 0;
    sys->upNext.rear = -1;
    sys->upNext.count = 0;
    sys->genreTree = NULL;
    sys->nextSongId = 1;
}

static int removeSongFromCatalog(MusicSystem *sys, int songId) {
    int idx = -1;
    for (int i = 0; i < sys->catalog.count; i++) {
        if (sys->catalog.songs[i].id == songId) {
            idx = i;
            break;
        }
    }
    if (idx < 0) return 0;
    for (int i = idx; i < sys->catalog.count - 1; i++) {
        sys->catalog.songs[i] = sys->catalog.songs[i + 1];
    }
    sys->catalog.count--;
    removeSongFromPlaylist(sys, songId);
    return 1;
}

static void freeMusicSystem(MusicSystem *sys) {
    PlaylistNode *curr = sys->playlist.head;
    while (curr) {
        PlaylistNode *next = curr->next;
        free(curr);
        curr = next;
    }
    freeGenreTree(sys->genreTree);
}

/* =========================================================================
 * WIN32 GUI CONTROLS & STATE
 * ========================================================================= */
enum {
    ID_LBL_NOWPLAYING = 101,
    ID_LIST_CATALOG,
    ID_EDIT_TITLE,
    ID_EDIT_ARTIST,
    ID_EDIT_GENRE,
    ID_EDIT_DURATION,
    ID_EDIT_FILEPATH,
    ID_BTN_BROWSE_AUDIO,
    ID_BTN_ADD_CATALOG,
    ID_BTN_ADD_TO_PL,
    ID_BTN_DEL_CATALOG,
    ID_LIST_PLAYLIST,
    ID_BTN_PREV,
    ID_BTN_NEXT,
    ID_BTN_PLAY_PAUSE,
    ID_BTN_STOP,
    ID_BTN_SWITCH,
    ID_BTN_QUEUE,
    ID_BTN_REMOVE,
    ID_LIST_UPNEXT,
    ID_LIST_HISTORY,
    ID_EDIT_FILTER_GENRE,
    ID_BTN_FILTER_GENRE,
    ID_BTN_ALL_GENRES,
    ID_LIST_GENRE_OUT,
    ID_LBL_WINTITLE,
    ID_BTN_START_MENU,
    ID_LBL_CLOCK,
    ID_CD_PANEL,
    ID_LBL_CD_INFO,
    ID_LBL_VOLUME,
    ID_BTN_VOL_DOWN,
    ID_BTN_VOL_MUTE,
    ID_BTN_VOL_UP,
    ID_MENU_ABOUT = 901,
    ID_MENU_EXIT  = 902
};

#define TIMER_CLOCK 1
#define TIMER_CD    2

static MusicSystem g_sys;
static HWND hLblNowPlaying, hLblWinTitle, hLblClock, hCdPanel, hLblCdInfo, hLblVolume;
static HWND hListCatalog, hListPlaylist, hListUpNext, hListHistory, hListGenreOut;
static HWND hEditTitle, hEditArtist, hEditGenre, hEditDur, hEditFilePath, hEditFilterGenre;
static HBRUSH g_brWinBg = NULL;
static HBRUSH g_brLcdBg = NULL;
static HBRUSH g_brListBg = NULL;
static HBRUSH g_brNavy  = NULL;
static HFONT  g_fontUi  = NULL;
static HFONT  g_fontBold = NULL;
static HFONT  g_fontMono = NULL;
static int  g_isAudioOpen = 0;
static int  g_isPaused = 0;
static int  g_volumePct = 80;
static int  g_isMuted = 0;
static double g_cdAngle = 0.0;
static int  g_cdSpinning = 0;
static IGraphBuilder *g_pGraph = NULL;
static IMediaControl *g_pControl = NULL;
static IBasicAudio   *g_pAudio = NULL;

/* =========================================================================
 * DIRECTSHOW REAL AUDIO PLAYBACK (.mp3 / .wav / .m4a / .wma)
 * ========================================================================= */
static void audioStop(void) {
    if (g_pControl) {
        IMediaControl_Stop(g_pControl);
        IMediaControl_Release(g_pControl);
        g_pControl = NULL;
    }
    if (g_pAudio) {
        IBasicAudio_Release(g_pAudio);
        g_pAudio = NULL;
    }
    if (g_pGraph) {
        IGraphBuilder_Release(g_pGraph);
        g_pGraph = NULL;
    }
    g_isAudioOpen = 0;
    g_isPaused = 0;
}

static void audioApplyVolume(void) {
    int effectivePct = g_isMuted ? 0 : g_volumePct;
    if (effectivePct < 0) effectivePct = 0;
    if (effectivePct > 100) effectivePct = 100;

    if (g_pAudio) {
        /* DirectShow volume: -10000 (silence) to 0 (100% full volume) */
        long db = (effectivePct == 0) ? -10000L : (long)(2000.0 * log10((double)effectivePct / 100.0));
        IBasicAudio_put_Volume(g_pAudio, db);
    }

    if (hLblVolume) {
        char bar[11];
        int filled = effectivePct / 10;
        for (int i = 0; i < 10; i++) {
            bar[i] = (i < filled) ? '|' : '-';
        }
        bar[10] = '\0';
        char vbuf[48];
        if (g_isMuted) snprintf(vbuf, sizeof(vbuf), "VOL [MUTED] 0%%");
        else snprintf(vbuf, sizeof(vbuf), "VOL [%s] %d%%", bar, g_volumePct);
        SetWindowTextA(hLblVolume, vbuf);
    }
}

static void audioPlayCurrentSong(void) {
    audioStop();
    if (!g_sys.playlist.current) return;
    const char *path = g_sys.playlist.current->song.filePath;
    if (path[0] == '\0') return;

    wchar_t wPath[MAX_PATH];
    if (MultiByteToWideChar(CP_UTF8, 0, path, -1, wPath, MAX_PATH) == 0) {
        MultiByteToWideChar(CP_ACP, 0, path, -1, wPath, MAX_PATH);
    }

    HRESULT hr = CoCreateInstance(&CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER,
                                  &IID_IGraphBuilder, (void **)&g_pGraph);
    if (FAILED(hr) || !g_pGraph) {
        MessageBoxA(NULL, "Failed to initialize Windows DirectShow audio.", "Audio Error", MB_ICONWARNING);
        audioStop();
        return;
    }

    hr = IGraphBuilder_RenderFile(g_pGraph, wPath, NULL);
    if (FAILED(hr)) {
        char err[256];
        snprintf(err, sizeof(err), "Could not open audio file (HRESULT 0x%08lx).\nTry a standard .mp3, .wav, .wma, or .m4a file.", (unsigned long)hr);
        MessageBoxA(NULL, err, "Audio Error", MB_ICONWARNING);
        audioStop();
        return;
    }

    IGraphBuilder_QueryInterface(g_pGraph, &IID_IMediaControl, (void **)&g_pControl);
    IGraphBuilder_QueryInterface(g_pGraph, &IID_IBasicAudio, (void **)&g_pAudio);
    if (!g_pControl) {
        audioStop();
        return;
    }

    g_isAudioOpen = 1;
    g_isPaused = 0;
    audioApplyVolume();
    hr = IMediaControl_Run(g_pControl);
    if (FAILED(hr)) {
        audioStop();
    }
}

static void audioTogglePause(void) {
    if (!g_isAudioOpen || !g_pControl) {
        audioPlayCurrentSong();
        return;
    }
    if (g_isPaused) {
        IMediaControl_Run(g_pControl);
        g_isPaused = 0;
    } else {
        IMediaControl_Pause(g_pControl);
        g_isPaused = 1;
    }
}

static int browseAudioFile(HWND hwnd, char *outPath, int maxLen) {
    wchar_t wFile[MAX_PATH];
    wFile[0] = L'\0';
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"Audio Files (*.mp3;*.wav;*.m4a;*.wma)\0*.mp3;*.wav;*.m4a;*.wma\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = wFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&ofn)) return 0;
    WideCharToMultiByte(CP_UTF8, 0, wFile, -1, outPath, maxLen, NULL, NULL);
    return 1;
}

static void addGenreInOrderToList(const GenreTreeNode *root, HWND hList) {
    if (!root) return;
    addGenreInOrderToList(root->left, hList);
    char line[256];
    snprintf(line, sizeof(line), "[Genre: %s]", root->genre);
    SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)line);
    const GenreSongNode *s = root->songsHead;
    while (s) {
        snprintf(line, sizeof(line), "  [%d] %s - %s", s->song.id, s->song.title, s->song.artist);
        SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)line);
        s = s->next;
    }
    addGenreInOrderToList(root->right, hList);
}

static void refreshUI(const char *genreFilter) {
    char buf[256];

    /* Banner */
    if (g_sys.playlist.current) {
        Song *s = &g_sys.playlist.current->song;
        const char *audioTag = (s->filePath[0] == '\0') ? "NO AUDIO FILE"
                             : (g_isAudioOpen ? (g_isPaused ? "PAUSED" : "PLAYING AUDIO") : "AUDIO READY");
        snprintf(buf, sizeof(buf), "NOW PLAYING: [%d] %s - %s (%s, %d:%02d) [%s]",
                 s->id, s->title, s->artist, s->genre,
                 s->durationSec / 60, s->durationSec % 60, audioTag);
    } else {
        snprintf(buf, sizeof(buf), "NOW PLAYING: (Playlist is empty)");
    }
    SetWindowTextA(hLblNowPlaying, buf);

    /* Master Catalog (Array) */
    SendMessageA(hListCatalog, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_sys.catalog.count; i++) {
        Song *s = &g_sys.catalog.songs[i];
        snprintf(buf, sizeof(buf), "[%d] %s - %s (%s)", s->id, s->title, s->artist, s->genre);
        int idx = (int)SendMessageA(hListCatalog, LB_ADDSTRING, 0, (LPARAM)buf);
        SendMessageA(hListCatalog, LB_SETITEMDATA, idx, (LPARAM)s->id);
    }

    /* Active Playlist (Doubly Linked List) */
    SendMessageA(hListPlaylist, LB_RESETCONTENT, 0, 0);
    PlaylistNode *curr = g_sys.playlist.head;
    while (curr) {
        const char *tag = (curr == g_sys.playlist.current) ? ">>> " : "    ";
        snprintf(buf, sizeof(buf), "%s[%d] %s - %s (%s)",
                 tag, curr->song.id, curr->song.title, curr->song.artist, curr->song.genre);
        int idx = (int)SendMessageA(hListPlaylist, LB_ADDSTRING, 0, (LPARAM)buf);
        SendMessageA(hListPlaylist, LB_SETITEMDATA, idx, (LPARAM)curr->song.id);
        curr = curr->next;
    }

    /* Up-Next Queue (Circular Queue) */
    SendMessageA(hListUpNext, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_sys.upNext.count; i++) {
        int qIdx = (g_sys.upNext.front + i) % MAX_QUEUE_SIZE;
        Song *s = &g_sys.upNext.items[qIdx];
        snprintf(buf, sizeof(buf), "%d. [%d] %s (%s)", i + 1, s->id, s->title, s->genre);
        SendMessageA(hListUpNext, LB_ADDSTRING, 0, (LPARAM)buf);
    }

    /* History Stack (LIFO) */
    SendMessageA(hListHistory, LB_RESETCONTENT, 0, 0);
    for (int i = g_sys.history.top; i >= 0; i--) {
        Song *s = &g_sys.history.items[i];
        snprintf(buf, sizeof(buf), "[%d] %s - %s", s->id, s->title, s->artist);
        SendMessageA(hListHistory, LB_ADDSTRING, 0, (LPARAM)buf);
    }

    /* Genre BST Output */
    SendMessageA(hListGenreOut, LB_RESETCONTENT, 0, 0);
    if (genreFilter && genreFilter[0] != '\0') {
        const GenreTreeNode *gNode = searchGenreNode(g_sys.genreTree, genreFilter);
        if (!gNode || !gNode->songsHead) {
            SendMessageA(hListGenreOut, LB_ADDSTRING, 0, (LPARAM)"No playlist songs in this genre.");
        } else {
            const GenreSongNode *s = gNode->songsHead;
            while (s) {
                snprintf(buf, sizeof(buf), "[%d] %s - %s", s->song.id, s->song.title, s->song.artist);
                SendMessageA(hListGenreOut, LB_ADDSTRING, 0, (LPARAM)buf);
                s = s->next;
            }
        }
    } else {
        addGenreInOrderToList(g_sys.genreTree, hListGenreOut);
    }
}

static int getSelectedSongId(HWND hList) {
    int sel = (int)SendMessageA(hList, LB_GETCURSEL, 0, 0);
    if (sel == LB_ERR) return -1;
    return (int)SendMessageA(hList, LB_GETITEMDATA, sel, 0);
}

static const Song *findCatalogSong(int id) {
    for (int i = 0; i < g_sys.catalog.count; i++) {
        if (g_sys.catalog.songs[i].id == id) return &g_sys.catalog.songs[i];
    }
    return NULL;
}

static void createLabel(HWND parent, const char *text, int x, int y, int w, int h, int id) {
    HWND hCtl = CreateWindowExA(0, "STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, h, parent, (HMENU)(INT_PTR)id, NULL, NULL);
    if (g_fontUi) SendMessageA(hCtl, WM_SETFONT, (WPARAM)g_fontUi, TRUE);
}

static LRESULT CALLBACK CdPanelProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1; /* Double-buffered in WM_PAINT */

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            int w = rc.right - rc.left;
            int h = rc.bottom - rc.top;

            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

            /* Dark retro CD tray background */
            HBRUSH brTray = CreateSolidBrush(RGB(18, 24, 32));
            FillRect(memDC, &rc, brTray);
            DeleteObject(brTray);
            DrawEdge(memDC, &rc, EDGE_SUNKEN, BF_RECT);

            int cx = w / 2;
            int cy = h / 2;
            int rOuter = 64;

            /* Outer CD metallic silver disc */
            HPEN penRim = CreatePen(PS_SOLID, 2, RGB(140, 155, 170));
            HBRUSH brDisc = CreateSolidBrush(RGB(205, 215, 225));
            HPEN oldPen = (HPEN)SelectObject(memDC, penRim);
            HBRUSH oldBr = (HBRUSH)SelectObject(memDC, brDisc);
            Ellipse(memDC, cx - rOuter, cy - rOuter, cx + rOuter, cy + rOuter);
            SelectObject(memDC, oldBr);
            SelectObject(memDC, oldPen);
            DeleteObject(brDisc);
            DeleteObject(penRim);

            /* Rotating iridescent shine wedges */
            double a1 = g_cdAngle;
            double a2 = g_cdAngle + 0.55;
            POINT poly1[3] = {
                {cx, cy},
                {cx + (int)(cos(a1) * (rOuter - 3)), cy + (int)(sin(a1) * (rOuter - 3))},
                {cx + (int)(cos(a2) * (rOuter - 3)), cy + (int)(sin(a2) * (rOuter - 3))}
            };
            POINT poly2[3] = {
                {cx, cy},
                {cx + (int)(cos(a1 + 3.14159) * (rOuter - 3)), cy + (int)(sin(a1 + 3.14159) * (rOuter - 3))},
                {cx + (int)(cos(a2 + 3.14159) * (rOuter - 3)), cy + (int)(sin(a2 + 3.14159) * (rOuter - 3))}
            };

            HPEN penNull = (HPEN)GetStockObject(NULL_PEN);
            HBRUSH brCyan = CreateSolidBrush(RGB(0, 210, 195));
            HBRUSH brPink = CreateSolidBrush(RGB(215, 110, 210));
            SelectObject(memDC, penNull);
            SelectObject(memDC, brCyan);
            Polygon(memDC, poly1, 3);
            SelectObject(memDC, brPink);
            Polygon(memDC, poly2, 3);
            DeleteObject(brCyan);
            DeleteObject(brPink);

            /* Rotating vinyl/CD marker lines */
            HPEN penMark = CreatePen(PS_SOLID, 2, RGB(0, 0, 128));
            SelectObject(memDC, penMark);
            MoveToEx(memDC, cx + (int)(cos(a1 + 1.57) * 20), cy + (int)(sin(a1 + 1.57) * 20), NULL);
            LineTo(memDC, cx + (int)(cos(a1 + 1.57) * (rOuter - 5)), cy + (int)(sin(a1 + 1.57) * (rOuter - 5)));
            MoveToEx(memDC, cx + (int)(cos(a1 - 1.57) * 20), cy + (int)(sin(a1 - 1.57) * 20), NULL);
            LineTo(memDC, cx + (int)(cos(a1 - 1.57) * (rOuter - 5)), cy + (int)(sin(a1 - 1.57) * (rOuter - 5)));
            DeleteObject(penMark);

            /* Center label ring + spindle hole */
            HPEN penHub = CreatePen(PS_SOLID, 1, RGB(90, 100, 110));
            HBRUSH brHub = CreateSolidBrush(RGB(192, 192, 192));
            SelectObject(memDC, penHub);
            SelectObject(memDC, brHub);
            Ellipse(memDC, cx - 20, cy - 20, cx + 20, cy + 20);
            DeleteObject(brHub);
            DeleteObject(penHub);

            HBRUSH brHole = CreateSolidBrush(RGB(18, 24, 32));
            SelectObject(memDC, brHole);
            Ellipse(memDC, cx - 7, cy - 7, cx + 7, cy + 7);
            DeleteObject(brHole);

            /* Status LED in top-left corner */
            HBRUSH brLed = CreateSolidBrush(g_cdSpinning ? RGB(0, 255, 102) : RGB(255, 180, 0));
            SelectObject(memDC, brLed);
            Ellipse(memDC, 8, 8, 18, 18);
            DeleteObject(brLed);

            BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);
            EndPaint(hwnd, &ps);
            return 0;
        }
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

static void updateWin95Clock(void) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    int hr = st.wHour % 12;
    if (hr == 0) hr = 12;
    const char *ampm = (st.wHour >= 12) ? "PM" : "AM";
    char buf[32];
    snprintf(buf, sizeof(buf), "%d:%02d %s", hr, st.wMinute, ampm);
    if (hLblClock) SetWindowTextA(hLblClock, buf);
}

static void applyRetroFont(HWND parent) {
    HWND child = GetWindow(parent, GW_CHILD);
    while (child) {
        if (child == hLblWinTitle && g_fontBold) {
            SendMessageA(child, WM_SETFONT, (WPARAM)g_fontBold, TRUE);
        } else if ((child == hLblNowPlaying || child == hLblCdInfo || child == hLblVolume ||
                    child == hListCatalog || child == hListPlaylist || child == hListUpNext ||
                    child == hListHistory || child == hListGenreOut || child == hEditTitle ||
                    child == hEditArtist || child == hEditGenre || child == hEditDur ||
                    child == hEditFilePath || child == hEditFilterGenre) && g_fontMono) {
            SendMessageA(child, WM_SETFONT, (WPARAM)g_fontMono, TRUE);
        } else if (g_fontUi) {
            SendMessageA(child, WM_SETFONT, (WPARAM)g_fontUi, TRUE);
        }
        child = GetWindow(child, GW_HWNDNEXT);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_brWinBg  = CreateSolidBrush(RGB(192, 192, 192)); /* Classic Win95 Silver */
            g_brLcdBg  = CreateSolidBrush(RGB(12, 20, 16));    /* Retro Dark LCD */
            g_brListBg = CreateSolidBrush(RGB(18, 24, 32));    /* Dark Retro Slate */
            g_brNavy   = CreateSolidBrush(RGB(0, 0, 128));     /* Classic Win95 Navy Title */
            g_fontUi = CreateFontA(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, "MS Sans Serif");
            g_fontBold = CreateFontA(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, "MS Sans Serif");
            g_fontMono = CreateFontA(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     NONANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, "Courier New");

            /* Win95 Inner Window Title Bar + Menu Strip */
            hLblWinTitle = CreateWindowExA(0, "STATIC", "  Music Playlist Manager (DSA - Windows 95)",
                WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                18, 14, 1072, 22, hwnd, (HMENU)ID_LBL_WINTITLE, NULL, NULL);
            createLabel(hwnd, " File    Edit    View    Help", 18, 38, 1072, 18, 0);

            hLblNowPlaying = CreateWindowExA(WS_EX_CLIENTEDGE, "STATIC", "",
                WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
                24, 58, 1060, 24, hwnd, (HMENU)ID_LBL_NOWPLAYING, NULL, NULL);

            /* Left Column: Master Catalog (Array) + Add New Song */
            createLabel(hwnd, "1. Master Catalog (Array)", 24, 90, 270, 18, 0);
            hListCatalog = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", NULL,
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
                24, 110, 270, 200, hwnd, (HMENU)ID_LIST_CATALOG, NULL, NULL);

            CreateWindowExA(0, "BUTTON", "Add -> Playlist", WS_CHILD | WS_VISIBLE,
                24, 316, 130, 24, hwnd, (HMENU)ID_BTN_ADD_TO_PL, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Delete Catalog", WS_CHILD | WS_VISIBLE,
                160, 316, 134, 24, hwnd, (HMENU)ID_BTN_DEL_CATALOG, NULL, NULL);

            createLabel(hwnd, "Add New Song (Struct):", 24, 350, 270, 18, 0);
            createLabel(hwnd, "Title:", 24, 372, 52, 18, 0);
            hEditTitle = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                80, 370, 214, 21, hwnd, (HMENU)ID_EDIT_TITLE, NULL, NULL);

            createLabel(hwnd, "Artist:", 24, 398, 52, 18, 0);
            hEditArtist = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                80, 396, 214, 21, hwnd, (HMENU)ID_EDIT_ARTIST, NULL, NULL);

            createLabel(hwnd, "Genre:", 24, 424, 52, 18, 0);
            hEditGenre = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                80, 422, 214, 21, hwnd, (HMENU)ID_EDIT_GENRE, NULL, NULL);

            createLabel(hwnd, "Sec:", 24, 450, 52, 18, 0);
            hEditDur = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "210", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                80, 448, 70, 21, hwnd, (HMENU)ID_EDIT_DURATION, NULL, NULL);

            CreateWindowExA(0, "BUTTON", "Add Song", WS_CHILD | WS_VISIBLE,
                160, 447, 134, 23, hwnd, (HMENU)ID_BTN_ADD_CATALOG, NULL, NULL);

            createLabel(hwnd, "File:", 24, 476, 52, 18, 0);
            hEditFilePath = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                80, 474, 174, 21, hwnd, (HMENU)ID_EDIT_FILEPATH, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "...", WS_CHILD | WS_VISIBLE,
                258, 473, 36, 23, hwnd, (HMENU)ID_BTN_BROWSE_AUDIO, NULL, NULL);

            /* Center Column: Playlist (Doubly Linked List) + Playback Controls */
            createLabel(hwnd, "2. Active Playlist (Doubly Linked List)", 314, 90, 290, 18, 0);
            hListPlaylist = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", NULL,
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
                314, 110, 290, 275, hwnd, (HMENU)ID_LIST_PLAYLIST, NULL, NULL);

            CreateWindowExA(0, "BUTTON", "<< Prev", WS_CHILD | WS_VISIBLE,
                314, 394, 68, 26, hwnd, (HMENU)ID_BTN_PREV, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Play/Pause", WS_CHILD | WS_VISIBLE,
                386, 394, 86, 26, hwnd, (HMENU)ID_BTN_PLAY_PAUSE, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Stop", WS_CHILD | WS_VISIBLE,
                476, 394, 56, 26, hwnd, (HMENU)ID_BTN_STOP, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Next >>", WS_CHILD | WS_VISIBLE,
                536, 394, 68, 26, hwnd, (HMENU)ID_BTN_NEXT, NULL, NULL);

            CreateWindowExA(0, "BUTTON", "Switch to Selected", WS_CHILD | WS_VISIBLE,
                314, 428, 140, 25, hwnd, (HMENU)ID_BTN_SWITCH, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Queue Up Next", WS_CHILD | WS_VISIBLE,
                464, 428, 140, 25, hwnd, (HMENU)ID_BTN_QUEUE, NULL, NULL);

            CreateWindowExA(0, "BUTTON", "Delete Selected from Playlist", WS_CHILD | WS_VISIBLE,
                314, 462, 290, 25, hwnd, (HMENU)ID_BTN_REMOVE, NULL, NULL);

            /* Right Column: Queue, Stack, Genre BST */
            createLabel(hwnd, "3. Up-Next Requests (Queue FIFO)", 624, 90, 280, 18, 0);
            hListUpNext = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", NULL,
                WS_CHILD | WS_VISIBLE | WS_VSCROLL,
                624, 110, 280, 95, hwnd, (HMENU)ID_LIST_UPNEXT, NULL, NULL);

            createLabel(hwnd, "4. Playback History (Stack LIFO)", 624, 212, 280, 18, 0);
            hListHistory = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", NULL,
                WS_CHILD | WS_VISIBLE | WS_VSCROLL,
                624, 232, 280, 100, hwnd, (HMENU)ID_LIST_HISTORY, NULL, NULL);

            createLabel(hwnd, "5. Genre Index (Binary Search Tree)", 624, 340, 280, 18, 0);
            hEditFilterGenre = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                624, 360, 125, 21, hwnd, (HMENU)ID_EDIT_FILTER_GENRE, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Filter", WS_CHILD | WS_VISIBLE,
                754, 359, 68, 23, hwnd, (HMENU)ID_BTN_FILTER_GENRE, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Show All", WS_CHILD | WS_VISIBLE,
                826, 359, 78, 23, hwnd, (HMENU)ID_BTN_ALL_GENRES, NULL, NULL);

            hListGenreOut = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", NULL,
                WS_CHILD | WS_VISIBLE | WS_VSCROLL,
                624, 388, 280, 110, hwnd, (HMENU)ID_LIST_GENRE_OUT, NULL, NULL);

            /* 4th Column: Rotating CD Drive */
            createLabel(hwnd, "6. CD Drive (Active)", 922, 90, 162, 18, 0);
            hCdPanel = CreateWindowExA(0, "Win95CdPlayerClass", NULL,
                WS_CHILD | WS_VISIBLE,
                922, 110, 162, 162, hwnd, (HMENU)ID_CD_PANEL, NULL, NULL);
            hLblCdInfo = CreateWindowExA(WS_EX_CLIENTEDGE, "STATIC", "NO DISC",
                WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
                922, 282, 162, 26, hwnd, (HMENU)ID_LBL_CD_INFO, NULL, NULL);

            hLblVolume = CreateWindowExA(WS_EX_CLIENTEDGE, "STATIC", "VOL [||||||||--] 80%",
                WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
                922, 322, 162, 24, hwnd, (HMENU)ID_LBL_VOLUME, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Vol -", WS_CHILD | WS_VISIBLE,
                922, 352, 50, 26, hwnd, (HMENU)ID_BTN_VOL_DOWN, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Mute", WS_CHILD | WS_VISIBLE,
                976, 352, 54, 26, hwnd, (HMENU)ID_BTN_VOL_MUTE, NULL, NULL);
            CreateWindowExA(0, "BUTTON", "Vol +", WS_CHILD | WS_VISIBLE,
                1034, 352, 50, 26, hwnd, (HMENU)ID_BTN_VOL_UP, NULL, NULL);

            /* Win95 Bottom Taskbar */
            CreateWindowExA(0, "BUTTON", "Start", WS_CHILD | WS_VISIBLE,
                6, 524, 68, 24, hwnd, (HMENU)ID_BTN_START_MENU, NULL, NULL);
            createLabel(hwnd, " [Music Playlist Manager]", 82, 527, 220, 18, 0);
            hLblClock = CreateWindowExA(WS_EX_STATICEDGE, "STATIC", "",
                WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
                1022, 525, 78, 22, hwnd, (HMENU)ID_LBL_CLOCK, NULL, NULL);

            applyRetroFont(hwnd);
            updateWin95Clock();
            SetTimer(hwnd, TIMER_CLOCK, 30000, NULL);
            SetTimer(hwnd, TIMER_CD, 40, NULL);
            refreshUI(NULL);
            return 0;
        }

        case WM_TIMER:
            if (wParam == TIMER_CLOCK) {
                updateWin95Clock();
            } else if (wParam == TIMER_CD && g_cdSpinning && g_sys.playlist.current) {
                g_cdAngle += 0.12;
                if (g_cdAngle > 6.283185) g_cdAngle -= 6.283185;
                if (hCdPanel) InvalidateRect(hCdPanel, NULL, FALSE);
            }
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rcWin = {14, 10, 1094, 512};
            FillRect(hdc, &rcWin, g_brWinBg);
            DrawEdge(hdc, &rcWin, EDGE_RAISED, BF_RECT);

            RECT rcBar = {0, 520, 1110, 554};
            FillRect(hdc, &rcBar, g_brWinBg);
            DrawEdge(hdc, &rcBar, EDGE_RAISED, BF_TOP);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            HWND hCtl = (HWND)lParam;
            if (hCtl == hLblWinTitle) {
                SetTextColor(hdc, RGB(255, 255, 255));
                SetBkColor(hdc, RGB(0, 0, 128));
                return (LRESULT)g_brNavy;
            }
            if (hCtl == hLblNowPlaying || hCtl == hLblCdInfo || hCtl == hLblVolume) {
                SetTextColor(hdc, RGB(0, 255, 102)); /* Phosphor green LCD */
                SetBkColor(hdc, RGB(12, 20, 16));
                return (LRESULT)g_brLcdBg;
            }
            SetTextColor(hdc, RGB(0, 0, 0));
            SetBkColor(hdc, RGB(192, 192, 192));
            return (LRESULT)g_brWinBg;
        }

        case WM_CTLCOLORLISTBOX: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(0, 255, 128)); /* Retro terminal green */
            SetBkColor(hdc, RGB(18, 24, 32));
            return (LRESULT)g_brListBg;
        }

        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(255, 220, 90)); /* Retro amber input */
            SetBkColor(hdc, RGB(18, 24, 32));
            return (LRESULT)g_brListBg;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            switch (id) {
                case ID_BTN_BROWSE_AUDIO: {
                    char pathBuf[MAX_PATH];
                    if (browseAudioFile(hwnd, pathBuf, sizeof(pathBuf))) {
                        SetWindowTextA(hEditFilePath, pathBuf);
                    }
                    break;
                }
                case ID_BTN_ADD_CATALOG: {
                    char title[MAX_TITLE_LEN], artist[MAX_ARTIST_LEN], genre[MAX_GENRE_LEN];
                    char durStr[32], filePath[MAX_PATH];
                    GetWindowTextA(hEditTitle, title, sizeof(title));
                    GetWindowTextA(hEditArtist, artist, sizeof(artist));
                    GetWindowTextA(hEditGenre, genre, sizeof(genre));
                    GetWindowTextA(hEditDur, durStr, sizeof(durStr));
                    GetWindowTextA(hEditFilePath, filePath, sizeof(filePath));
                    if (title[0] == '\0' || artist[0] == '\0' || genre[0] == '\0') {
                        MessageBoxA(hwnd, "Please enter Title, Artist, and Genre.", "Input Needed", MB_ICONINFORMATION);
                        break;
                    }
                    int newId = addSongToCatalog(&g_sys, title, artist, genre, atoi(durStr), filePath);
                    if (newId > 0) {
                        const Song *s = findCatalogSong(newId);
                        int wasEmpty = (g_sys.playlist.count == 0);
                        if (s) addSongToPlaylist(&g_sys, *s);
                        if (wasEmpty && g_sys.playlist.current) {
                            audioPlayCurrentSong();
                            g_cdSpinning = 1;
                            SetWindowTextA(hLblCdInfo, "DISC SPINNING");
                            InvalidateRect(hCdPanel, NULL, FALSE);
                        }
                        SetWindowTextA(hEditTitle, "");
                        SetWindowTextA(hEditArtist, "");
                        SetWindowTextA(hEditGenre, "");
                        SetWindowTextA(hEditFilePath, "");
                        refreshUI(NULL);
                    } else {
                        MessageBoxA(hwnd, "Catalog is full!", "Error", MB_ICONWARNING);
                    }
                    break;
                }
                case ID_BTN_ADD_TO_PL: {
                    int songId = getSelectedSongId(hListCatalog);
                    const Song *s = (songId > 0) ? findCatalogSong(songId) : NULL;
                    if (!s) {
                        MessageBoxA(hwnd, "Select a song in the Master Catalog first.", "Info", MB_ICONINFORMATION);
                    } else {
                        int wasEmpty = (g_sys.playlist.count == 0);
                        if (addSongToPlaylist(&g_sys, *s) == 0) {
                            MessageBoxA(hwnd, "That song is already in the playlist.", "Info", MB_ICONINFORMATION);
                        } else {
                            if (wasEmpty && g_sys.playlist.current) {
                                audioPlayCurrentSong();
                                g_cdSpinning = 1;
                                SetWindowTextA(hLblCdInfo, "DISC SPINNING");
                                InvalidateRect(hCdPanel, NULL, FALSE);
                            }
                            refreshUI(NULL);
                        }
                    }
                    break;
                }
                case ID_BTN_DEL_CATALOG: {
                    int songId = getSelectedSongId(hListCatalog);
                    if (songId < 0) {
                        MessageBoxA(hwnd, "Select a song in the Master Catalog to delete.", "Delete", MB_ICONINFORMATION);
                    } else {
                        int wasCurrent = (g_sys.playlist.current && g_sys.playlist.current->song.id == songId);
                        removeSongFromCatalog(&g_sys, songId);
                        if (wasCurrent) {
                            audioStop();
                            if (g_sys.playlist.current) {
                                audioPlayCurrentSong();
                                g_cdSpinning = 1;
                                SetWindowTextA(hLblCdInfo, "DISC SPINNING");
                            } else {
                                g_cdSpinning = 0;
                                SetWindowTextA(hLblCdInfo, "NO DISC");
                            }
                            InvalidateRect(hCdPanel, NULL, FALSE);
                        }
                        refreshUI(NULL);
                    }
                    break;
                }
                case ID_BTN_PLAY_PAUSE: {
                    if (!g_sys.playlist.current) {
                        MessageBoxA(hwnd, "Playlist is empty.", "Playback", MB_ICONINFORMATION);
                    } else if (g_sys.playlist.current->song.filePath[0] == '\0') {
                        g_cdSpinning = !g_cdSpinning;
                        SetWindowTextA(hLblCdInfo, g_cdSpinning ? "DISC SPINNING" : "DISC PAUSED");
                        InvalidateRect(hCdPanel, NULL, FALSE);
                        refreshUI(NULL);
                    } else {
                        audioTogglePause();
                        g_cdSpinning = g_isAudioOpen && !g_isPaused;
                        SetWindowTextA(hLblCdInfo, g_cdSpinning ? "DISC SPINNING" : "DISC PAUSED");
                        InvalidateRect(hCdPanel, NULL, FALSE);
                        refreshUI(NULL);
                    }
                    break;
                }
                case ID_BTN_STOP: {
                    audioStop();
                    g_cdSpinning = 0;
                    SetWindowTextA(hLblCdInfo, "DISC STOPPED");
                    InvalidateRect(hCdPanel, NULL, FALSE);
                    refreshUI(NULL);
                    break;
                }
                case ID_BTN_NEXT: {
                    int r = playNextSong(&g_sys);
                    if (r == 0) {
                        MessageBoxA(hwnd, "End of playlist and Up-Next queue is empty.", "Playback", MB_ICONINFORMATION);
                    } else {
                        audioPlayCurrentSong();
                        g_cdSpinning = 1;
                        SetWindowTextA(hLblCdInfo, "DISC SPINNING");
                        InvalidateRect(hCdPanel, NULL, FALSE);
                    }
                    refreshUI(NULL);
                    break;
                }
                case ID_BTN_PREV: {
                    int r = playPreviousSong(&g_sys);
                    if (r == 0) {
                        MessageBoxA(hwnd, "Already at the start of the playlist.", "Playback", MB_ICONINFORMATION);
                    } else {
                        audioPlayCurrentSong();
                        g_cdSpinning = 1;
                        SetWindowTextA(hLblCdInfo, "DISC SPINNING");
                        InvalidateRect(hCdPanel, NULL, FALSE);
                    }
                    refreshUI(NULL);
                    break;
                }
                case ID_BTN_SWITCH: {
                    int songId = getSelectedSongId(hListPlaylist);
                    PlaylistNode *target = (songId > 0) ? findPlaylistNodeById(&g_sys.playlist, songId) : NULL;
                    if (!target) {
                        MessageBoxA(hwnd, "Select a song in the Active Playlist first.", "Switch Song", MB_ICONINFORMATION);
                    } else {
                        if (g_sys.playlist.current && g_sys.playlist.current != target) {
                            pushHistory(&g_sys.history, g_sys.playlist.current->song);
                        }
                        g_sys.playlist.current = target;
                        audioPlayCurrentSong();
                        g_cdSpinning = 1;
                        SetWindowTextA(hLblCdInfo, "DISC SPINNING");
                        InvalidateRect(hCdPanel, NULL, FALSE);
                        refreshUI(NULL);
                    }
                    break;
                }
                case ID_BTN_QUEUE: {
                    int songId = getSelectedSongId(hListPlaylist);
                    if (songId < 0) songId = getSelectedSongId(hListCatalog);
                    const Song *s = (songId > 0) ? findCatalogSong(songId) : NULL;
                    if (!s) {
                        MessageBoxA(hwnd, "Select a song in Playlist or Catalog to enqueue.", "Queue", MB_ICONINFORMATION);
                    } else if (!enqueueUpNext(&g_sys.upNext, *s)) {
                        MessageBoxA(hwnd, "Up-Next Queue is full!", "Queue", MB_ICONWARNING);
                    } else {
                        refreshUI(NULL);
                    }
                    break;
                }
                case ID_BTN_REMOVE: {
                    int songId = getSelectedSongId(hListPlaylist);
                    if (songId < 0) {
                        MessageBoxA(hwnd, "Select a song in the Active Playlist to delete.", "Delete", MB_ICONINFORMATION);
                    } else {
                        int wasCurrent = (g_sys.playlist.current && g_sys.playlist.current->song.id == songId);
                        removeSongFromPlaylist(&g_sys, songId);
                        if (wasCurrent) {
                            audioStop();
                            if (g_sys.playlist.current) {
                                audioPlayCurrentSong();
                                g_cdSpinning = 1;
                                SetWindowTextA(hLblCdInfo, "DISC SPINNING");
                            } else {
                                g_cdSpinning = 0;
                                SetWindowTextA(hLblCdInfo, "NO DISC");
                            }
                            InvalidateRect(hCdPanel, NULL, FALSE);
                        }
                        refreshUI(NULL);
                    }
                    break;
                }
                case ID_BTN_FILTER_GENRE: {
                    char genre[MAX_GENRE_LEN];
                    GetWindowTextA(hEditFilterGenre, genre, sizeof(genre));
                    refreshUI(genre);
                    break;
                }
                case ID_BTN_ALL_GENRES: {
                    SetWindowTextA(hEditFilterGenre, "");
                    refreshUI(NULL);
                    break;
                }
                case ID_BTN_VOL_DOWN: {
                    g_isMuted = 0;
                    g_volumePct -= 10;
                    if (g_volumePct < 0) g_volumePct = 0;
                    audioApplyVolume();
                    break;
                }
                case ID_BTN_VOL_UP: {
                    g_isMuted = 0;
                    g_volumePct += 10;
                    if (g_volumePct > 100) g_volumePct = 100;
                    audioApplyVolume();
                    break;
                }
                case ID_BTN_VOL_MUTE: {
                    g_isMuted = !g_isMuted;
                    audioApplyVolume();
                    break;
                }
                case ID_BTN_START_MENU: {
                    HMENU hMenu = CreatePopupMenu();
                    AppendMenuA(hMenu, MF_STRING, ID_MENU_ABOUT, "About Music Playlist (DSA)");
                    AppendMenuA(hMenu, MF_SEPARATOR, 0, NULL);
                    AppendMenuA(hMenu, MF_STRING, ID_MENU_EXIT, "Shut Down / Exit");
                    POINT pt = {6, 524};
                    ClientToScreen(hwnd, &pt);
                    TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, NULL);
                    DestroyMenu(hMenu);
                    break;
                }
                case ID_MENU_ABOUT:
                    MessageBoxA(hwnd,
                        "Music Playlist Manager (Windows 95 Edition)\n\n"
                        "DSA Concepts:\n"
                        "- Structures & Array (Catalog)\n"
                        "- Doubly Linked List (Playlist)\n"
                        "- Circular Queue (Up-Next)\n"
                        "- Stack (Playback History)\n"
                        "- Binary Search Tree (Genre Index)",
                        "About", MB_ICONINFORMATION);
                    break;
                case ID_MENU_EXIT:
                    PostMessageA(hwnd, WM_CLOSE, 0, 0);
                    break;
            }
            return 0;
        }

        case WM_DESTROY:
            KillTimer(hwnd, TIMER_CLOCK);
            KillTimer(hwnd, TIMER_CD);
            audioStop();
            if (g_brWinBg)  DeleteObject(g_brWinBg);
            if (g_brLcdBg)  DeleteObject(g_brLcdBg);
            if (g_brListBg) DeleteObject(g_brListBg);
            if (g_brNavy)   DeleteObject(g_brNavy);
            if (g_fontUi)   DeleteObject(g_fontUi);
            if (g_fontBold) DeleteObject(g_fontBold);
            if (g_fontMono) DeleteObject(g_fontMono);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    (void)hPrev;
    (void)lpCmd;

    CoInitialize(NULL);
    initMusicSystem(&g_sys);

    WNDCLASSA wcCd;
    memset(&wcCd, 0, sizeof(wcCd));
    wcCd.lpfnWndProc = CdPanelProc;
    wcCd.hInstance = hInst;
    wcCd.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wcCd.lpszClassName = "Win95CdPlayerClass";
    RegisterClassA(&wcCd);

    WNDCLASSA wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = CreateSolidBrush(RGB(0, 128, 128)); /* Classic Win95 Teal Desktop */
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.lpszClassName = "MusicPlaylistGuiClass";

    if (!RegisterClassA(&wc)) return 1;

    HWND hwnd = CreateWindowExA(
        0, "MusicPlaylistGuiClass",
        "Windows 95 - Music Playlist Manager",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1124, 592,
        NULL, NULL, hInst, NULL);

    if (!hwnd) return 1;

    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    freeMusicSystem(&g_sys);
    CoUninitialize();
    return (int)msg.wParam;
}
