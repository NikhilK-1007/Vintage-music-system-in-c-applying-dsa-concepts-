#define TEST_MODE
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void testCatalogAndAddSong(void) {
    MusicSystem sys;
    initMusicSystem(&sys);
    loadSampleCatalog(&sys);

    assert(sys.catalog.count == 8);
    const Song *s1 = findSongInCatalogById(&sys.catalog, 1);
    assert(s1 != NULL);
    assert(strcmp(s1->title, "Blinding Lights") == 0);

    int customId = addSongToCatalog(&sys, "Believer", "Imagine Dragons", "Rock", 204);
    assert(customId == 9);
    assert(sys.catalog.count == 9);

    freeMusicSystem(&sys);
    printf("[PASS] testCatalogAndAddSong\n");
}

static void testDoublyLinkedPlaylistAndNavigation(void) {
    MusicSystem sys;
    initMusicSystem(&sys);
    loadSampleCatalog(&sys);

    assert(addCatalogSongToPlaylist(&sys, 1) == 1);
    assert(addCatalogSongToPlaylist(&sys, 2) == 1);
    assert(addCatalogSongToPlaylist(&sys, 3) == 1);
    /* Duplicate add should return 0 */
    assert(addCatalogSongToPlaylist(&sys, 2) == 0);
    assert(sys.playlist.count == 3);

    /* Current starts at first song (ID 1) */
    assert(getCurrentSong(&sys)->id == 1);

    /* Next -> ID 2 -> ID 3 -> end */
    assert(playNextSong(&sys) == 1);
    assert(getCurrentSong(&sys)->id == 2);
    assert(playNextSong(&sys) == 1);
    assert(getCurrentSong(&sys)->id == 3);
    assert(playNextSong(&sys) == 0);
    assert(getCurrentSong(&sys)->id == 3);

    /* Previous -> ID 2 -> ID 1 */
    assert(playPreviousSong(&sys) == 1);
    assert(getCurrentSong(&sys)->id == 2);
    assert(playPreviousSong(&sys) == 1);
    assert(getCurrentSong(&sys)->id == 1);

    /* Switch by ID and Title */
    assert(switchToSongById(&sys, 3) == 1);
    assert(getCurrentSong(&sys)->id == 3);
    assert(switchToSongByTitle(&sys, "blinding lights") == 1);
    assert(getCurrentSong(&sys)->id == 1);
    assert(switchToSongById(&sys, 999) == 0);

    /* Remove currently playing song updates current safely */
    assert(removeSongFromPlaylist(&sys, 1) == 1);
    assert(sys.playlist.count == 2);
    assert(getCurrentSong(&sys)->id == 2);

    freeMusicSystem(&sys);
    printf("[PASS] testDoublyLinkedPlaylistAndNavigation\n");
}

static void testHistoryStackAndUpNextQueue(void) {
    MusicSystem sys;
    initMusicSystem(&sys);
    loadSampleCatalog(&sys);

    addCatalogSongToPlaylist(&sys, 1);
    addCatalogSongToPlaylist(&sys, 2);

    /* Enqueue song 5 (not yet in playlist) and song 6 */
    const Song *s5 = findSongInCatalogById(&sys.catalog, 5);
    const Song *s6 = findSongInCatalogById(&sys.catalog, 6);
    assert(enqueueUpNext(&sys.upNext, *s5) == 1);
    assert(enqueueUpNext(&sys.upNext, *s6) == 1);
    assert(sys.upNext.count == 2);

    /* playNextSong consumes queue FIFO: first s5, then s6 */
    assert(playNextSong(&sys) == 2);
    assert(getCurrentSong(&sys)->id == 5);
    assert(playNextSong(&sys) == 2);
    assert(getCurrentSong(&sys)->id == 6);
    assert(sys.upNext.count == 0);

    /* History stack holds [1, 5] in LIFO order */
    Song popped;
    assert(popHistory(&sys.history, &popped) == 1);
    assert(popped.id == 5);
    assert(popHistory(&sys.history, &popped) == 1);
    assert(popped.id == 1);
    assert(popHistory(&sys.history, &popped) == 0);

    freeMusicSystem(&sys);
    printf("[PASS] testHistoryStackAndUpNextQueue\n");
}

static void testGenreBST(void) {
    MusicSystem sys;
    initMusicSystem(&sys);
    loadSampleCatalog(&sys);

    /* Add Pop (1, 3), Rock (2, 4), Jazz (5, 6) */
    for (int id = 1; id <= 6; id++) {
        addCatalogSongToPlaylist(&sys, id);
    }

    assert(displaySongsByGenre(sys.genreTree, "pop") == 2);
    assert(displaySongsByGenre(sys.genreTree, "Rock") == 2);
    assert(displaySongsByGenre(sys.genreTree, "Jazz") == 2);
    assert(displaySongsByGenre(sys.genreTree, "Metal") == 0);

    /* Remove one Rock song, then the other (triggers BST node deletion) */
    assert(removeSongFromPlaylist(&sys, 2) == 1);
    assert(displaySongsByGenre(sys.genreTree, "Rock") == 1);
    assert(removeSongFromPlaylist(&sys, 4) == 1);
    assert(displaySongsByGenre(sys.genreTree, "Rock") == 0);
    /* Remaining genres still intact */
    assert(displaySongsByGenre(sys.genreTree, "Pop") == 2);
    assert(displaySongsByGenre(sys.genreTree, "Jazz") == 2);

    freeMusicSystem(&sys);
    printf("[PASS] testGenreBST\n");
}

int main(void) {
    testCatalogAndAddSong();
    testDoublyLinkedPlaylistAndNavigation();
    testHistoryStackAndUpNextQueue();
    testGenreBST();
    printf("\nAll Music Playlist System tests PASSED!\n");
    return 0;
}
