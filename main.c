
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


#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Portable case-insensitive string comparison (works across MinGW/Dev-C++/GCC/Clang) */
static int ciStrCmp(const char *a, const char *b) {
    while (*a && *b) {
        int diff = tolower((unsigned char)*a) - tolower((unsigned char)*b);
        if (diff != 0) {
            return diff;
        }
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

static void printDuration(int seconds) {
    printf("%d:%02d", seconds / 60, seconds % 60);
}

static void printSongLine(const Song *s) {
    printf("[%d] \"%s\" by %s | Genre: %s | ",
           s->id, s->title, s->artist, s->genre);
    printDuration(s->durationSec);
}

/* =========================================================================
 * System Lifecycle
 * ========================================================================= */
void initMusicSystem(MusicSystem *sys) {
    sys->catalog.count = 0;
    sys->playlist.head = NULL;
    sys->playlist.tail = NULL;
    sys->playlist.current = NULL;
    sys->playlist.count = 0;
    initHistoryStack(&sys->history);
    initUpNextQueue(&sys->upNext);
    sys->genreTree = NULL;
    sys->nextSongId = 1;
}

void loadSampleCatalog(MusicSystem *sys) {
    addSongToCatalog(sys, "Blinding Lights", "The Weeknd", "Pop", 200);
    addSongToCatalog(sys, "Bohemian Rhapsody", "Queen", "Rock", 354);
    addSongToCatalog(sys, "Shape of You", "Ed Sheeran", "Pop", 233);
    addSongToCatalog(sys, "Hotel California", "Eagles", "Rock", 391);
    addSongToCatalog(sys, "Take Five", "Dave Brubeck", "Jazz", 324);
    addSongToCatalog(sys, "So What", "Miles Davis", "Jazz", 562);
    addSongToCatalog(sys, "Lose Yourself", "Eminem", "Hip-Hop", 326);
    addSongToCatalog(sys, "Moonlight Sonata", "Beethoven", "Classical", 360);
}

void freeMusicSystem(MusicSystem *sys) {
    PlaylistNode *curr = sys->playlist.head;
    while (curr != NULL) {
        PlaylistNode *next = curr->next;
        free(curr);
        curr = next;
    }
    sys->playlist.head = NULL;
    sys->playlist.tail = NULL;
    sys->playlist.current = NULL;
    sys->playlist.count = 0;

    freeGenreTree(sys->genreTree);
    sys->genreTree = NULL;
}

/* =========================================================================
 * 2. ARRAY: Song Catalog Operations
 * ========================================================================= */
int addSongToCatalog(MusicSystem *sys, const char *title, const char *artist,
                     const char *genre, int durationSec) {
    if (sys->catalog.count >= MAX_CATALOG) {
        return -1;
    }
    Song *s = &sys->catalog.songs[sys->catalog.count];
    s->id = sys->nextSongId++;
    safeCopy(s->title, title, MAX_TITLE_LEN);
    safeCopy(s->artist, artist, MAX_ARTIST_LEN);
    safeCopy(s->genre, genre, MAX_GENRE_LEN);
    s->durationSec = durationSec > 0 ? durationSec : 180;
    sys->catalog.count++;
    return s->id;
}

const Song *findSongInCatalogById(const SongCatalog *catalog, int id) {
    for (int i = 0; i < catalog->count; i++) {
        if (catalog->songs[i].id == id) {
            return &catalog->songs[i];
        }
    }
    return NULL;
}

void displayCatalog(const SongCatalog *catalog) {
    printf("\n--- Master Song Catalog (Array: %d/%d songs) ---\n",
           catalog->count, MAX_CATALOG);
    if (catalog->count == 0) {
        printf("Catalog is empty.\n");
        return;
    }
    for (int i = 0; i < catalog->count; i++) {
        printf("  ");
        printSongLine(&catalog->songs[i]);
        printf("\n");
    }
}

/* =========================================================================
 * 3. DOUBLY LINKED LIST: Playlist Operations
 * ========================================================================= */
static PlaylistNode *findPlaylistNodeById(const Playlist *pl, int songId) {
    PlaylistNode *curr = pl->head;
    while (curr != NULL) {
        if (curr->song.id == songId) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

static PlaylistNode *findPlaylistNodeByTitle(const Playlist *pl, const char *title) {
    PlaylistNode *curr = pl->head;
    while (curr != NULL) {
        if (ciStrCmp(curr->song.title, title) == 0) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

int addSongToPlaylist(MusicSystem *sys, Song song) {
    if (findPlaylistNodeById(&sys->playlist, song.id) != NULL) {
        return 0; /* Already in playlist */
    }

    PlaylistNode *node = (PlaylistNode *)malloc(sizeof(PlaylistNode));
    if (node == NULL) {
        return -1;
    }
    node->song = song;
    node->next = NULL;
    node->prev = sys->playlist.tail;

    if (sys->playlist.tail != NULL) {
        sys->playlist.tail->next = node;
    } else {
        sys->playlist.head = node;
        sys->playlist.current = node; /* Auto-select first added song */
    }
    sys->playlist.tail = node;
    sys->playlist.count++;

    /* Keep Genre BST synchronized with playlist contents */
    sys->genreTree = insertIntoGenreTree(sys->genreTree, song);
    return 1;
}

int addCatalogSongToPlaylist(MusicSystem *sys, int songId) {
    const Song *found = findSongInCatalogById(&sys->catalog, songId);
    if (found == NULL) {
        return -2; /* Not found in catalog */
    }
    return addSongToPlaylist(sys, *found);
}

int removeSongFromPlaylist(MusicSystem *sys, int songId) {
    PlaylistNode *target = findPlaylistNodeById(&sys->playlist, songId);
    if (target == NULL) {
        return 0;
    }

    char genreCopy[MAX_GENRE_LEN];
    safeCopy(genreCopy, target->song.genre, MAX_GENRE_LEN);

    if (target->prev != NULL) {
        target->prev->next = target->next;
    } else {
        sys->playlist.head = target->next;
    }

    if (target->next != NULL) {
        target->next->prev = target->prev;
    } else {
        sys->playlist.tail = target->prev;
    }

    if (sys->playlist.current == target) {
        sys->playlist.current = (target->next != NULL) ? target->next : target->prev;
    }

    free(target);
    sys->playlist.count--;
    sys->genreTree = removeFromGenreTree(sys->genreTree, genreCopy, songId);
    return 1;
}

const Song *getCurrentSong(const MusicSystem *sys) {
    if (sys->playlist.current == NULL) {
        return NULL;
    }
    return &sys->playlist.current->song;
}

int playNextSong(MusicSystem *sys) {
    Song queuedSong;

    /* Priority 1: Check Up-Next Request Queue (FIFO) */
    if (dequeueUpNext(&sys->upNext, &queuedSong)) {
        if (sys->playlist.current != NULL) {
            pushHistory(&sys->history, sys->playlist.current->song);
        }
        PlaylistNode *nodeInPl = findPlaylistNodeById(&sys->playlist, queuedSong.id);
        if (nodeInPl == NULL) {
            addSongToPlaylist(sys, queuedSong);
            nodeInPl = findPlaylistNodeById(&sys->playlist, queuedSong.id);
        }
        if (nodeInPl != NULL) {
            sys->playlist.current = nodeInPl;
        }
        return 2; /* Played from Up-Next queue */
    }

    /* Priority 2: Advance Doubly Linked List pointer */
    if (sys->playlist.current == NULL || sys->playlist.current->next == NULL) {
        return 0;
    }
    pushHistory(&sys->history, sys->playlist.current->song);
    sys->playlist.current = sys->playlist.current->next;
    return 1;
}

int playPreviousSong(MusicSystem *sys) {
    if (sys->playlist.current != NULL && sys->playlist.current->prev != NULL) {
        pushHistory(&sys->history, sys->playlist.current->song);
        sys->playlist.current = sys->playlist.current->prev;
        return 1;
    }

    /* Fallback to Playback History Stack if at head of playlist */
    Song prevSong;
    if (popHistory(&sys->history, &prevSong)) {
        PlaylistNode *node = findPlaylistNodeById(&sys->playlist, prevSong.id);
        if (node != NULL) {
            sys->playlist.current = node;
            return 2;
        }
    }
    return 0;
}

int switchToSongById(MusicSystem *sys, int songId) {
    PlaylistNode *target = findPlaylistNodeById(&sys->playlist, songId);
    if (target == NULL) {
        return 0;
    }
    if (sys->playlist.current != NULL && sys->playlist.current != target) {
        pushHistory(&sys->history, sys->playlist.current->song);
    }
    sys->playlist.current = target;
    return 1;
}

int switchToSongByTitle(MusicSystem *sys, const char *title) {
    PlaylistNode *target = findPlaylistNodeByTitle(&sys->playlist, title);
    if (target == NULL) {
        return 0;
    }
    if (sys->playlist.current != NULL && sys->playlist.current != target) {
        pushHistory(&sys->history, sys->playlist.current->song);
    }
    sys->playlist.current = target;
    return 1;
}

void displayPlaylist(const Playlist *playlist) {
    printf("\n--- Active Playlist (Doubly Linked List: %d songs) ---\n",
           playlist->count);
    if (playlist->head == NULL) {
        printf("Playlist is empty.\n");
        return;
    }
    const PlaylistNode *curr = playlist->head;
    int pos = 1;
    while (curr != NULL) {
        if (curr == playlist->current) {
            printf("  %2d. [NOW PLAYING] ", pos);
        } else {
            printf("  %2d.               ", pos);
        }
        printSongLine(&curr->song);
        printf("\n");
        curr = curr->next;
        pos++;
    }
}

/* =========================================================================
 * 4. STACK: Playback History (LIFO)
 * ========================================================================= */
void initHistoryStack(HistoryStack *stack) {
    stack->top = -1;
}

int pushHistory(HistoryStack *stack, Song song) {
    if (stack->top >= MAX_STACK_SIZE - 1) {
        /* Shift down to retain most recent entries when full */
        for (int i = 1; i <= stack->top; i++) {
            stack->items[i - 1] = stack->items[i];
        }
        stack->items[stack->top] = song;
        return 1;
    }
    stack->items[++stack->top] = song;
    return 1;
}

int popHistory(HistoryStack *stack, Song *outSong) {
    if (stack->top < 0) {
        return 0;
    }
    *outSong = stack->items[stack->top--];
    return 1;
}

void displayHistory(const HistoryStack *stack) {
    printf("\n--- Recently Played History (Stack LIFO: %d entries) ---\n",
           stack->top + 1);
    if (stack->top < 0) {
        printf("No playback history yet.\n");
        return;
    }
    for (int i = stack->top; i >= 0; i--) {
        printf("  ");
        printSongLine(&stack->items[i]);
        printf("\n");
    }
}

/* =========================================================================
 * 5. QUEUE: Up-Next Request Queue (Circular FIFO)
 * ========================================================================= */
void initUpNextQueue(UpNextQueue *queue) {
    queue->front = 0;
    queue->rear = -1;
    queue->count = 0;
}

int enqueueUpNext(UpNextQueue *queue, Song song) {
    if (queue->count >= MAX_QUEUE_SIZE) {
        return 0;
    }
    queue->rear = (queue->rear + 1) % MAX_QUEUE_SIZE;
    queue->items[queue->rear] = song;
    queue->count++;
    return 1;
}

int dequeueUpNext(UpNextQueue *queue, Song *outSong) {
    if (queue->count == 0) {
        return 0;
    }
    *outSong = queue->items[queue->front];
    queue->front = (queue->front + 1) % MAX_QUEUE_SIZE;
    queue->count--;
    return 1;
}

void displayUpNextQueue(const UpNextQueue *queue) {
    printf("\n--- Up-Next Request Queue (Circular Queue FIFO: %d queued) ---\n",
           queue->count);
    if (queue->count == 0) {
        printf("Up-Next queue is empty.\n");
        return;
    }
    for (int i = 0; i < queue->count; i++) {
        int idx = (queue->front + i) % MAX_QUEUE_SIZE;
        printf("  %2d. ", i + 1);
        printSongLine(&queue->items[idx]);
        printf("\n");
    }
}

/* =========================================================================
 * 6. TREE (BST): Genre Index Tree
 * ========================================================================= */
static GenreTreeNode *createGenreNode(Song song) {
    GenreTreeNode *node = (GenreTreeNode *)malloc(sizeof(GenreTreeNode));
    if (node == NULL) return NULL;
    safeCopy(node->genre, song.genre, MAX_GENRE_LEN);
    node->left = NULL;
    node->right = NULL;

    GenreSongNode *sNode = (GenreSongNode *)malloc(sizeof(GenreSongNode));
    if (sNode == NULL) {
        free(node);
        return NULL;
    }
    sNode->song = song;
    sNode->next = NULL;
    node->songsHead = sNode;
    return node;
}

GenreTreeNode *insertIntoGenreTree(GenreTreeNode *root, Song song) {
    if (root == NULL) {
        return createGenreNode(song);
    }
    int cmp = ciStrCmp(song.genre, root->genre);
    if (cmp < 0) {
        root->left = insertIntoGenreTree(root->left, song);
    } else if (cmp > 0) {
        root->right = insertIntoGenreTree(root->right, song);
    } else {
        /* Genre exists: append song if not already listed */
        GenreSongNode *curr = root->songsHead;
        while (curr != NULL) {
            if (curr->song.id == song.id) {
                return root;
            }
            if (curr->next == NULL) break;
            curr = curr->next;
        }
        GenreSongNode *sNode = (GenreSongNode *)malloc(sizeof(GenreSongNode));
        if (sNode != NULL) {
            sNode->song = song;
            sNode->next = NULL;
            if (curr != NULL) {
                curr->next = sNode;
            } else {
                root->songsHead = sNode;
            }
        }
    }
    return root;
}

static GenreTreeNode *detachMinGenreNode(GenreTreeNode *node, GenreTreeNode **outMin) {
    if (node->left == NULL) {
        *outMin = node;
        return node->right;
    }
    node->left = detachMinGenreNode(node->left, outMin);
    return node;
}

GenreTreeNode *removeFromGenreTree(GenreTreeNode *root, const char *genre, int songId) {
    if (root == NULL) return NULL;

    int cmp = ciStrCmp(genre, root->genre);
    if (cmp < 0) {
        root->left = removeFromGenreTree(root->left, genre, songId);
    } else if (cmp > 0) {
        root->right = removeFromGenreTree(root->right, genre, songId);
    } else {
        /* Remove songId from this genre's linked list */
        GenreSongNode *curr = root->songsHead;
        GenreSongNode *prev = NULL;
        while (curr != NULL) {
            if (curr->song.id == songId) {
                if (prev == NULL) {
                    root->songsHead = curr->next;
                } else {
                    prev->next = curr->next;
                }
                free(curr);
                break;
            }
            prev = curr;
            curr = curr->next;
        }

        /* If no songs remain under this genre, delete BST node */
        if (root->songsHead == NULL) {
            if (root->left == NULL) {
                GenreTreeNode *rightChild = root->right;
                free(root);
                return rightChild;
            } else if (root->right == NULL) {
                GenreTreeNode *leftChild = root->left;
                free(root);
                return leftChild;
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
    const GenreTreeNode *curr = root;
    while (curr != NULL) {
        int cmp = ciStrCmp(genre, curr->genre);
        if (cmp == 0) return curr;
        curr = (cmp < 0) ? curr->left : curr->right;
    }
    return NULL;
}

int displaySongsByGenre(const GenreTreeNode *root, const char *genre) {
    const GenreTreeNode *node = searchGenreNode(root, genre);
    printf("\n--- Songs in Genre \"%s\" (BST Lookup) ---\n", genre);
    if (node == NULL || node->songsHead == NULL) {
        printf("No songs found for genre \"%s\".\n", genre);
        return 0;
    }
    int count = 0;
    const GenreSongNode *s = node->songsHead;
    while (s != NULL) {
        printf("  ");
        printSongLine(&s->song);
        printf("\n");
        count++;
        s = s->next;
    }
    return count;
}

void displayAllGenresInOrder(const GenreTreeNode *root) {
    if (root == NULL) return;
    displayAllGenresInOrder(root->left);
    printf("  Genre: %s\n", root->genre);
    const GenreSongNode *s = root->songsHead;
    while (s != NULL) {
        printf("    - ");
        printSongLine(&s->song);
        printf("\n");
        s = s->next;
    }
    displayAllGenresInOrder(root->right);
}

void freeGenreTree(GenreTreeNode *root) {
    if (root == NULL) return;
    freeGenreTree(root->left);
    freeGenreTree(root->right);
    GenreSongNode *s = root->songsHead;
    while (s != NULL) {
        GenreSongNode *next = s->next;
        free(s);
        s = next;
    }
    free(root);
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void readLine(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    }
}

static int readInt(const char *prompt) {
    char buf[64];
    printf("%s", prompt);
    readLine(buf, sizeof(buf));
    return atoi(buf);
}

static void printNowPlayingBanner(const MusicSystem *sys) {
    const Song *curr = getCurrentSong(sys);
    printf("\n==================================================\n");
    if (curr != NULL) {
        printf("  NOW PLAYING: [%d] %s - %s (%s, %d:%02d)\n",
               curr->id, curr->title, curr->artist, curr->genre,
               curr->durationSec / 60, curr->durationSec % 60);
    } else {
        printf("  NOW PLAYING: (No song selected)\n");
    }
    printf("==================================================\n");
}

static void runGuidedDemo(MusicSystem *sys) {
    printf("\n>>> Running Guided Demo of All 6 DSA Concepts <<<\n");
    /* Ensure demo songs are in playlist (duplicates are safely ignored) */
    addCatalogSongToPlaylist(sys, 1);
    addCatalogSongToPlaylist(sys, 2);
    addCatalogSongToPlaylist(sys, 3);
    addCatalogSongToPlaylist(sys, 5);
    addCatalogSongToPlaylist(sys, 6);
    displayPlaylist(&sys->playlist);

    printf("\n[Action] Playing next song (Doubly Linked List ->next)...\n");
    playNextSong(sys);
    printNowPlayingBanner(sys);

    printf("\n[Action] Enqueueing song #5 to Up-Next Queue (Circular Queue)...\n");
    const Song *s5 = findSongInCatalogById(&sys->catalog, 5);
    if (s5 != NULL) enqueueUpNext(&sys->upNext, *s5);
    displayUpNextQueue(&sys->upNext);

    printf("\n[Action] Playing next song (consumes Up-Next Queue first)...\n");
    playNextSong(sys);
    printNowPlayingBanner(sys);

    printf("\n[Action] Switching directly to song #3...\n");
    switchToSongById(sys, 3);
    printNowPlayingBanner(sys);

    printf("\n[Action] Playing previous song (Doubly Linked List ->prev)...\n");
    playPreviousSong(sys);
    printNowPlayingBanner(sys);

    displayHistory(&sys->history);

    printf("\n--- All Genres Sorted (BST In-Order Traversal) ---\n");
    displayAllGenresInOrder(sys->genreTree);

    displaySongsByGenre(sys->genreTree, "Jazz");
}

#ifndef TEST_MODE
int main(void) {
    MusicSystem sys;
    initMusicSystem(&sys);
    loadSampleCatalog(&sys);

    /* Preload 4 songs into initial playlist for convenience */
    addCatalogSongToPlaylist(&sys, 1);
    addCatalogSongToPlaylist(&sys, 2);
    addCatalogSongToPlaylist(&sys, 5);
    addCatalogSongToPlaylist(&sys, 7);

    int choice;
    do {
        printNowPlayingBanner(&sys);
        printf("1.  View Master Song Catalog (Array)\n");
        printf("2.  Add New Song to Catalog & Playlist\n");
        printf("3.  Add Existing Catalog Song to Playlist\n");
        printf("4.  Display Playlist (Doubly Linked List)\n");
        printf("5.  Play Next Song (Queue + Doubly Linked List)\n");
        printf("6.  Play Previous Song (Doubly Linked List / Stack)\n");
        printf("7.  Switch to Song by ID or Title\n");
        printf("8.  Queue Song in 'Up Next' (Circular Queue)\n");
        printf("9.  View 'Up Next' Queue\n");
        printf("10. View Recently Played History (Stack LIFO)\n");
        printf("11. Display Songs by Genre (BST Search)\n");
        printf("12. Display All Genres Sorted (BST In-Order)\n");
        printf("13. Remove Song from Playlist\n");
        printf("14. Run Guided DSA Demo\n");
        printf("0.  Exit\n");

        choice = readInt("Enter choice: ");

        switch (choice) {
            case 1:
                displayCatalog(&sys.catalog);
                break;

            case 2: {
                char title[MAX_TITLE_LEN], artist[MAX_ARTIST_LEN], genre[MAX_GENRE_LEN];
                printf("Enter song title: ");
                readLine(title, sizeof(title));
                printf("Enter artist: ");
                readLine(artist, sizeof(artist));
                printf("Enter genre: ");
                readLine(genre, sizeof(genre));
                int dur = readInt("Enter duration (seconds): ");
                int newId = addSongToCatalog(&sys, title, artist, genre, dur);
                if (newId > 0) {
                    addCatalogSongToPlaylist(&sys, newId);
                    printf("Added song [%d] \"%s\" to catalog and playlist.\n", newId, title);
                } else {
                    printf("Catalog is full!\n");
                }
                break;
            }

            case 3: {
                displayCatalog(&sys.catalog);
                int id = readInt("Enter Catalog Song ID to add to playlist: ");
                int res = addCatalogSongToPlaylist(&sys, id);
                if (res == 1) printf("Song added to playlist.\n");
                else if (res == 0) printf("Song is already in the playlist.\n");
                else printf("Song ID not found in catalog.\n");
                break;
            }

            case 4:
                displayPlaylist(&sys.playlist);
                break;

            case 5: {
                int res = playNextSong(&sys);
                if (res == 2) printf("Playing next requested song from Up-Next Queue!\n");
                else if (res == 1) printf("Moved to next song in playlist.\n");
                else printf("Already at the end of the playlist and Up-Next queue is empty.\n");
                break;
            }

            case 6: {
                int res = playPreviousSong(&sys);
                if (res == 1) printf("Moved to previous song in playlist.\n");
                else if (res == 2) printf("Restored previous song from History Stack.\n");
                else printf("No previous song available.\n");
                break;
            }

            case 7: {
                int mode = readInt("Switch by (1) Song ID or (2) Song Title: ");
                if (mode == 1) {
                    int id = readInt("Enter Song ID: ");
                    if (!switchToSongById(&sys, id)) {
                        printf("Song ID %d not found in playlist.\n", id);
                    }
                } else {
                    char title[MAX_TITLE_LEN];
                    printf("Enter exact Song Title: ");
                    readLine(title, sizeof(title));
                    if (!switchToSongByTitle(&sys, title)) {
                        printf("Song \"%s\" not found in playlist.\n", title);
                    }
                }
                break;
            }

            case 8: {
                displayPlaylist(&sys.playlist);
                int id = readInt("Enter Song ID (from playlist/catalog) to enqueue Up Next: ");
                const Song *s = findSongInCatalogById(&sys.catalog, id);
                if (s == NULL) {
                    printf("Song ID %d not found.\n", id);
                } else if (enqueueUpNext(&sys.upNext, *s)) {
                    printf("Queued \"%s\" to Up-Next.\n", s->title);
                } else {
                    printf("Up-Next queue is full.\n");
                }
                break;
            }

            case 9:
                displayUpNextQueue(&sys.upNext);
                break;

            case 10:
                displayHistory(&sys.history);
                break;

            case 11: {
                char genre[MAX_GENRE_LEN];
                printf("Enter genre to display (e.g., Pop, Rock, Jazz, Hip-Hop): ");
                readLine(genre, sizeof(genre));
                displaySongsByGenre(sys.genreTree, genre);
                break;
            }

            case 12:
                printf("\n--- All Genres & Songs (BST In-Order Traversal) ---\n");
                if (sys.genreTree == NULL) {
                    printf("No songs in playlist.\n");
                } else {
                    displayAllGenresInOrder(sys.genreTree);
                }
                break;

            case 13: {
                int id = readInt("Enter Song ID to remove from playlist: ");
                if (removeSongFromPlaylist(&sys, id)) {
                    printf("Removed song ID %d from playlist.\n", id);
                } else {
                    printf("Song ID %d not found in playlist.\n", id);
                }
                break;
            }

            case 14:
                runGuidedDemo(&sys);
                break;

            case 0:
                printf("Exiting Music Playlist System.\n");
                break;

            default:
                printf("Invalid option. Please try again.\n");
        }
    } while (choice != 0);

    freeMusicSystem(&sys);
    return 0;
}
#endif
