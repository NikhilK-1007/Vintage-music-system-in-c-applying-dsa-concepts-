# Vintage Music Playlist System (C + DSA)

A retro **Windows 95-style Music Playlist Manager** written in pure **C**, applying core **Data Structures & Algorithms (DSA)** with real audio playback (`.mp3`, `.wav`, `.m4a`, `.wma`), a rotating CD Drive animation, and volume controls.

---

## Features

- **Add & Delete Songs:** Add custom songs with audio files (`...` file picker), add/remove from the active playlist, or permanently delete from the catalog.
- **Playback Navigation:** Play Next, Play Previous, Switch directly to any song, Play/Pause, and Stop.
- **Up-Next Queue:** Queue song requests so they play next in FIFO order before continuing the playlist.
- **Playback History:** View recently played songs in LIFO order.
- **Genre Filter:** Search and display songs by genre (or view all genres sorted A–Z).
- **Rotating CD Drive & Retro Volume:** Double-buffered spinning CD animation synced with playback, plus `Vol -`, `Mute`, and `Vol +` controls.

---

## DSA Concepts Used (`music_playlist_gui.c`)

| DSA Concept | Implementation | Role in System |
|---|---|---|
| **Structure** | `Song` | Stores song `id`, `title`, `artist`, `genre`, duration, and audio file `path` |
| **Array** | `Song catalog[50]` | Master song library supporting fast indexed access, add, and delete |
| **Doubly Linked List** | `Node *head, *tail, *cur` | Active playlist for `Prev`, `Next`, `Switch`, and `Delete` |
| **Stack (LIFO)** | `Song historyStack[50]` | Tracks recently played songs whenever you change tracks |
| **Circular Queue (FIFO)** | `Song upQueue[50]` | Prioritized "Up Next" song request queue |
| **Binary Search Tree** | `GenreNode *genreRoot` | Alphabetical genre index for fast genre lookup and sorted display |

---

## Files

- `music_playlist_gui.c` — Standalone single-file Windows 95 Retro GUI (with DirectShow audio & rotating CD)
- `main.c` — Pure-C console menu version
- `test_playlist.c` — Automated unit tests for the DSA operations
- `build.bat` — Windows build script using MinGW `gcc`

---

## How to Compile & Run (Windows / MinGW)

Run `build.bat`, or compile the GUI directly with `gcc`:

```bash
gcc -Wall -Wextra -std=gnu11 music_playlist_gui.c -o music_playlist_gui.exe -lole32 -lstrmiids -luuid -lcomdlg32 -mwindows
```

Then launch `music_playlist_gui.exe`, click **`...`** to pick an audio file, click **`Add Song`**, and use **`Switch Song`**, **`Play/Pause`**, **`Next >>`**, **`<< Prev`**, and **`Vol -` / `Mute` / `Vol +`**.
