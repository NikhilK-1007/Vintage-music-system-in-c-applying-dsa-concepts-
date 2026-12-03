#include "playlist.h"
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
