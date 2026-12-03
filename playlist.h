#ifndef PLAYLIST_H
#define PLAYLIST_H

#define MAX_TITLE_LEN   100
#define MAX_ARTIST_LEN  80
#define MAX_GENRE_LEN   40
#define MAX_CATALOG     50
#define MAX_STACK_SIZE  100
#define MAX_QUEUE_SIZE  50

/* -------------------------------------------------------------------------
 * 1. STRUCTURE: Core Song record
 * ------------------------------------------------------------------------- */
typedef struct {
    int  id;
    char title[MAX_TITLE_LEN];
    char artist[MAX_ARTIST_LEN];
    char genre[MAX_GENRE_LEN];
    int  durationSec;
} Song;

/* -------------------------------------------------------------------------
 * 2. ARRAY: Master Song Catalog (Fixed-size indexed library)
 * ------------------------------------------------------------------------- */
typedef struct {
    Song songs[MAX_CATALOG];
    int  count;
} SongCatalog;

/* -------------------------------------------------------------------------
 * 3. DOUBLY LINKED LIST: Active Playlist (Next / Previous / Switch)
 * ------------------------------------------------------------------------- */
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

/* -------------------------------------------------------------------------
 * 4. STACK: Recently Played / Playback History (LIFO)
 * ------------------------------------------------------------------------- */
typedef struct {
    Song items[MAX_STACK_SIZE];
    int  top;
} HistoryStack;

/* -------------------------------------------------------------------------
 * 5. QUEUE: "Up Next" Song Request Queue (Circular FIFO Queue)
 * ------------------------------------------------------------------------- */
typedef struct {
    Song items[MAX_QUEUE_SIZE];
    int  front;
    int  rear;
    int  count;
} UpNextQueue;

/* -------------------------------------------------------------------------
 * 6. TREE (BST): Genre Index Tree for Genre-Based Filtering & Sorted Display
 *    Each BST node represents a unique genre (keyed alphabetically) and
 *    maintains a singly-linked list of songs belonging to that genre.
 * ------------------------------------------------------------------------- */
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

/* Combined Music System Context */
typedef struct {
    SongCatalog    catalog;
    Playlist       playlist;
    HistoryStack   history;
    UpNextQueue    upNext;
    GenreTreeNode *genreTree;
    int            nextSongId;
} MusicSystem;

/* System Lifecycle */
void initMusicSystem(MusicSystem *sys);
void loadSampleCatalog(MusicSystem *sys);
void freeMusicSystem(MusicSystem *sys);

/* Catalog (Array) Operations */
int  addSongToCatalog(MusicSystem *sys, const char *title, const char *artist,
                      const char *genre, int durationSec);
const Song *findSongInCatalogById(const SongCatalog *catalog, int id);
void displayCatalog(const SongCatalog *catalog);

/* Playlist (Doubly Linked List) Operations */
int  addSongToPlaylist(MusicSystem *sys, Song song);
int  addCatalogSongToPlaylist(MusicSystem *sys, int songId);
int  removeSongFromPlaylist(MusicSystem *sys, int songId);
const Song *getCurrentSong(const MusicSystem *sys);
int  playNextSong(MusicSystem *sys);
int  playPreviousSong(MusicSystem *sys);
int  switchToSongById(MusicSystem *sys, int songId);
int  switchToSongByTitle(MusicSystem *sys, const char *title);
void displayPlaylist(const Playlist *playlist);

/* History (Stack) Operations */
void initHistoryStack(HistoryStack *stack);
int  pushHistory(HistoryStack *stack, Song song);
int  popHistory(HistoryStack *stack, Song *outSong);
void displayHistory(const HistoryStack *stack);

/* Up-Next (Circular Queue) Operations */
void initUpNextQueue(UpNextQueue *queue);
int  enqueueUpNext(UpNextQueue *queue, Song song);
int  dequeueUpNext(UpNextQueue *queue, Song *outSong);
void displayUpNextQueue(const UpNextQueue *queue);

/* Genre Index (Binary Search Tree) Operations */
GenreTreeNode *insertIntoGenreTree(GenreTreeNode *root, Song song);
GenreTreeNode *removeFromGenreTree(GenreTreeNode *root, const char *genre, int songId);
int  displaySongsByGenre(const GenreTreeNode *root, const char *genre);
void displayAllGenresInOrder(const GenreTreeNode *root);
void freeGenreTree(GenreTreeNode *root);

#endif /* PLAYLIST_H */
