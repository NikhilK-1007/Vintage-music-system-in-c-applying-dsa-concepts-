/*
 * Vintage Music Playlist System - Basic Pure C + Win95 Retro GUI
 * DSA Concepts: Structures, Array, Doubly Linked List, Stack, Queue, BST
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

#define MAX_SONGS 50

/* 1. STRUCTURE */
typedef struct {
    int  id;
    char title[80];
    char artist[60];
    char genre[30];
    int  sec;
    char path[MAX_PATH];
} Song;

/* 2. ARRAY (Master Catalog) */
Song catalog[MAX_SONGS];
int  catCount = 0;
int  nextId = 1;

/* 3. DOUBLY LINKED LIST (Active Playlist) */
typedef struct Node {
    Song s;
    struct Node *prev, *next;
} Node;
Node *head = NULL, *tail = NULL, *cur = NULL;

/* 4. STACK (Playback History - LIFO) */
Song historyStack[MAX_SONGS];
int  top = -1;

/* 5. QUEUE (Up-Next Requests - Circular FIFO) */
Song upQueue[MAX_SONGS];
int  qFront = 0, qRear = 0, qCount = 0;

/* 6. TREE (BST sorted by Genre name) */
typedef struct GenreNode {
    char genre[30];
    int  ids[MAX_SONGS];
    int  count;
    struct GenreNode *left, *right;
} GenreNode;
GenreNode *genreRoot = NULL;

/* Case-insensitive string compare */
int cmpCI(const char *a, const char *b) {
    while (*a && *b) {
        int d = tolower((unsigned char)*a) - tolower((unsigned char)*b);
        if (d != 0) return d;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* --- Stack & Queue Helpers --- */
void pushHistory(Song s) {
    if (top < MAX_SONGS - 1) historyStack[++top] = s;
}
void enqueueUp(Song s) {
    if (qCount < MAX_SONGS) {
        upQueue[qRear] = s;
        qRear = (qRear + 1) % MAX_SONGS;
        qCount++;
    }
}
int dequeueUp(Song *out) {
    if (qCount == 0) return 0;
    *out = upQueue[qFront];
    qFront = (qFront + 1) % MAX_SONGS;
    qCount--;
    return 1;
}

/* --- BST Helpers --- */
GenreNode *insertGenreBST(GenreNode *r, Song s) {
    if (!r) {
        r = (GenreNode *)calloc(1, sizeof(GenreNode));
        strncpy(r->genre, s.genre, 29);
        r->ids[r->count++] = s.id;
        return r;
    }
    int c = cmpCI(s.genre, r->genre);
    if (c < 0) r->left = insertGenreBST(r->left, s);
    else if (c > 0) r->right = insertGenreBST(r->right, s);
    else if (r->count < MAX_SONGS) {
        for (int i = 0; i < r->count; i++) if (r->ids[i] == s.id) return r;
        r->ids[r->count++] = s.id;
    }
    return r;
}

void removeFromGenreBST(GenreNode *r, const char *g, int id) {
    if (!r) return;
    int c = cmpCI(g, r->genre);
    if (c < 0) removeFromGenreBST(r->left, g, id);
    else if (c > 0) removeFromGenreBST(r->right, g, id);
    else {
        for (int i = 0; i < r->count; i++) {
            if (r->ids[i] == id) {
                for (int j = i; j < r->count - 1; j++) r->ids[j] = r->ids[j + 1];
                r->count--;
                break;
            }
        }
    }
}

GenreNode *searchGenreBST(GenreNode *r, const char *g) {
    while (r) {
        int c = cmpCI(g, r->genre);
        if (c == 0) return r;
        r = (c < 0) ? r->left : r->right;
    }
    return NULL;
}

/* --- Catalog & Playlist Operations --- */
Song *findInCatalog(int id) {
    for (int i = 0; i < catCount; i++) if (catalog[i].id == id) return &catalog[i];
    return NULL;
}

Node *findInPlaylist(int id) {
    for (Node *p = head; p; p = p->next) if (p->s.id == id) return p;
    return NULL;
}

int addToPlaylist(Song s) {
    if (findInPlaylist(s.id)) return 0;
    Node *n = (Node *)calloc(1, sizeof(Node));
    n->s = s;
    n->prev = tail;
    if (tail) tail->next = n; else { head = n; cur = n; }
    tail = n;
    genreRoot = insertGenreBST(genreRoot, s);
    return 1;
}

void deleteFromPlaylist(int id) {
    Node *t = findInPlaylist(id);
    if (!t) return;
    if (t->prev) t->prev->next = t->next; else head = t->next;
    if (t->next) t->next->prev = t->prev; else tail = t->prev;
    if (cur == t) cur = t->next ? t->next : t->prev;
    removeFromGenreBST(genreRoot, t->s.genre, id);
    free(t);
}

void deleteFromCatalog(int id) {
    for (int i = 0; i < catCount; i++) {
        if (catalog[i].id == id) {
            for (int j = i; j < catCount - 1; j++) catalog[j] = catalog[j + 1];
            catCount--;
            break;
        }
    }
    deleteFromPlaylist(id);
}

/* --- DirectShow Audio + Volume --- */
IGraphBuilder *pGraph = NULL;
IMediaControl *pCtrl  = NULL;
IBasicAudio   *pAudio = NULL;
int isPlaying = 0, isPaused = 0, volPct = 80, isMuted = 0;
int cdSpin = 0;
double cdAngle = 0.0;

HWND lblNow, lblCd, lblVol, lstCat, lstPl, lstQ, lstHist, lstGen, cdBox;
HWND edTitle, edArt, edGen, edSec, edFile, edFilter;
HBRUSH brGray, brDark, brNavy;
HFONT  fnUi, fnMono;

void audioStop(void) {
    if (pCtrl)  { IMediaControl_Stop(pCtrl); IMediaControl_Release(pCtrl); pCtrl = NULL; }
    if (pAudio) { IBasicAudio_Release(pAudio); pAudio = NULL; }
    if (pGraph) { IGraphBuilder_Release(pGraph); pGraph = NULL; }
    isPlaying = 0; isPaused = 0;
}

void applyVolume(void) {
    int v = isMuted ? 0 : volPct;
    if (pAudio) {
        long db = (v == 0) ? -10000L : (long)(2000.0 * log10(v / 100.0));
        IBasicAudio_put_Volume(pAudio, db);
    }
    char bar[11], buf[40];
    for (int i = 0; i < 10; i++) bar[i] = (i < v / 10) ? '|' : '-';
    bar[10] = '\0';
    if (isMuted) snprintf(buf, sizeof(buf), "VOL [MUTED] 0%%");
    else snprintf(buf, sizeof(buf), "VOL [%s] %d%%", bar, volPct);
    SetWindowTextA(lblVol, buf);
}

void audioPlayCurrent(void) {
    audioStop();
    if (!cur || cur->s.path[0] == '\0') return;
    wchar_t wPath[MAX_PATH];
    MultiByteToWideChar(CP_UTF8, 0, cur->s.path, -1, wPath, MAX_PATH);
    if (FAILED(CoCreateInstance(&CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER,
                                &IID_IGraphBuilder, (void **)&pGraph))) return;
    if (FAILED(IGraphBuilder_RenderFile(pGraph, wPath, NULL))) {
        MessageBoxA(NULL, "Could not play file. Try .mp3, .wav, .m4a, or .wma.", "Audio", MB_ICONWARNING);
        audioStop();
        return;
    }
    IGraphBuilder_QueryInterface(pGraph, &IID_IMediaControl, (void **)&pCtrl);
    IGraphBuilder_QueryInterface(pGraph, &IID_IBasicAudio, (void **)&pAudio);
    if (pCtrl) {
        isPlaying = 1; isPaused = 0;
        applyVolume();
        IMediaControl_Run(pCtrl);
    }
}

/* --- GUI Refresh --- */
void fillAllGenres(GenreNode *r) {
    if (!r) return;
    fillAllGenres(r->left);
    if (r->count > 0) {
        char buf[128];
        snprintf(buf, sizeof(buf), "[%s]", r->genre);
        SendMessageA(lstGen, LB_ADDSTRING, 0, (LPARAM)buf);
        for (int i = 0; i < r->count; i++) {
            Song *s = findInCatalog(r->ids[i]);
            if (s) {
                snprintf(buf, sizeof(buf), "  [%d] %s", s->id, s->title);
                SendMessageA(lstGen, LB_ADDSTRING, 0, (LPARAM)buf);
            }
        }
    }
    fillAllGenres(r->right);
}

void refreshUI(const char *filterGenre) {
    char buf[200];
    if (cur) {
        snprintf(buf, sizeof(buf), "NOW PLAYING: [%d] %s - %s (%s)",
                 cur->s.id, cur->s.title, cur->s.artist, cur->s.genre);
    } else {
        snprintf(buf, sizeof(buf), "NOW PLAYING: (Playlist empty)");
    }
    SetWindowTextA(lblNow, buf);
    SetWindowTextA(lblCd, !cur ? "NO DISC" : (cdSpin ? "DISC SPINNING" : "DISC STOPPED"));

    SendMessageA(lstCat, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < catCount; i++) {
        snprintf(buf, sizeof(buf), "[%d] %s - %s", catalog[i].id, catalog[i].title, catalog[i].artist);
        int idx = (int)SendMessageA(lstCat, LB_ADDSTRING, 0, (LPARAM)buf);
        SendMessageA(lstCat, LB_SETITEMDATA, idx, catalog[i].id);
    }

    SendMessageA(lstPl, LB_RESETCONTENT, 0, 0);
    for (Node *p = head; p; p = p->next) {
        snprintf(buf, sizeof(buf), "%s[%d] %s - %s", (p == cur ? ">>> " : "    "),
                 p->s.id, p->s.title, p->s.artist);
        int idx = (int)SendMessageA(lstPl, LB_ADDSTRING, 0, (LPARAM)buf);
        SendMessageA(lstPl, LB_SETITEMDATA, idx, p->s.id);
    }

    SendMessageA(lstQ, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < qCount; i++) {
        Song *s = &upQueue[(qFront + i) % MAX_SONGS];
        snprintf(buf, sizeof(buf), "%d. [%d] %s", i + 1, s->id, s->title);
        SendMessageA(lstQ, LB_ADDSTRING, 0, (LPARAM)buf);
    }

    SendMessageA(lstHist, LB_RESETCONTENT, 0, 0);
    for (int i = top; i >= 0; i--) {
        snprintf(buf, sizeof(buf), "[%d] %s", historyStack[i].id, historyStack[i].title);
        SendMessageA(lstHist, LB_ADDSTRING, 0, (LPARAM)buf);
    }

    SendMessageA(lstGen, LB_RESETCONTENT, 0, 0);
    if (filterGenre && filterGenre[0]) {
        GenreNode *g = searchGenreBST(genreRoot, filterGenre);
        if (!g || g->count == 0) SendMessageA(lstGen, LB_ADDSTRING, 0, (LPARAM)"No songs in genre.");
        else for (int i = 0; i < g->count; i++) {
            Song *s = findInCatalog(g->ids[i]);
            if (s) {
                snprintf(buf, sizeof(buf), "[%d] %s - %s", s->id, s->title, s->artist);
                SendMessageA(lstGen, LB_ADDSTRING, 0, (LPARAM)buf);
            }
        }
    } else fillAllGenres(genreRoot);
}

int getSelId(HWND lst) {
    int i = (int)SendMessageA(lst, LB_GETCURSEL, 0, 0);
    return (i == LB_ERR) ? -1 : (int)SendMessageA(lst, LB_GETITEMDATA, i, 0);
}

/* --- Rotating CD Drawing --- */
LRESULT CALLBACK CdProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hw, &ps), mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, 150, 150), old = SelectObject(mem, bmp);
        RECT rc = {0, 0, 150, 150};
        FillRect(mem, &rc, brDark);
        DrawEdge(mem, &rc, EDGE_SUNKEN, BF_RECT);

        HBRUSH brCd = CreateSolidBrush(RGB(205, 215, 225));
        SelectObject(mem, brCd);
        Ellipse(mem, 15, 15, 135, 135);
        DeleteObject(brCd);

        HPEN pn = CreatePen(PS_SOLID, 2, RGB(0, 0, 140));
        SelectObject(mem, pn);
        for (int k = 0; k < 2; k++) {
            double a = cdAngle + k * 1.5708;
            MoveToEx(mem, 75 - (int)(cos(a) * 56), 75 - (int)(sin(a) * 56), NULL);
            LineTo(mem, 75 + (int)(cos(a) * 56), 75 + (int)(sin(a) * 56));
        }
        DeleteObject(pn);

        SelectObject(mem, brGray); Ellipse(mem, 57, 57, 93, 93);
        SelectObject(mem, brDark); Ellipse(mem, 69, 69, 81, 81);

        BitBlt(hdc, 0, 0, 150, 150, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem);
        EndPaint(hw, &ps);
        return 0;
    }
    return DefWindowProcA(hw, msg, wp, lp);
}

/* --- Short UI Control Builders --- */
HWND mkLbl(HWND p, const char *t, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowA("STATIC", t, WS_CHILD | WS_VISIBLE, x, y, w, h, p, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)fnUi, TRUE);
    return c;
}
HWND mkBtn(HWND p, const char *t, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowA("BUTTON", t, WS_CHILD | WS_VISIBLE, x, y, w, h, p, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)fnUi, TRUE);
    return c;
}
HWND mkEdit(HWND p, const char *t, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", t, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x, y, w, h, p, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)fnMono, TRUE);
    return c;
}
HWND mkList(HWND p, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", NULL, WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY, x, y, w, h, p, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)fnMono, TRUE);
    return c;
}

LRESULT CALLBACK WndProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            brGray = CreateSolidBrush(RGB(192, 192, 192));
            brDark = CreateSolidBrush(RGB(18, 24, 32));
            brNavy = CreateSolidBrush(RGB(0, 0, 128));
            fnUi   = CreateFontA(13, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
            fnMono = CreateFontA(15, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, 0, 0, "Courier New");

            mkLbl(hw, "  Music Playlist Manager (Windows 95 - Basic C)", 16, 12, 1054, 22, 99);
            lblNow = CreateWindowExA(WS_EX_CLIENTEDGE, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, 22, 42, 1042, 24, hw, (HMENU)100, NULL, NULL);
            SendMessageA(lblNow, WM_SETFONT, (WPARAM)fnMono, TRUE);

            mkLbl(hw, "1. Catalog (Array)", 22, 74, 260, 18, 0);
            lstCat = mkList(hw, 22, 94, 260, 190, 101);
            mkBtn(hw, "Add -> Playlist", 22, 290, 126, 24, 1);
            mkBtn(hw, "Delete Catalog", 156, 290, 126, 24, 2);

            mkLbl(hw, "Title:", 22, 326, 48, 18, 0); edTitle = mkEdit(hw, "", 74, 324, 208, 21, 102);
            mkLbl(hw, "Artist:", 22, 352, 48, 18, 0); edArt = mkEdit(hw, "", 74, 350, 208, 21, 103);
            mkLbl(hw, "Genre:", 22, 378, 48, 18, 0); edGen = mkEdit(hw, "", 74, 376, 208, 21, 104);
            mkLbl(hw, "Sec:", 22, 404, 48, 18, 0); edSec = mkEdit(hw, "210", 74, 402, 70, 21, 105);
            mkBtn(hw, "Add Song", 154, 401, 128, 23, 3);
            mkLbl(hw, "File:", 22, 430, 48, 18, 0); edFile = mkEdit(hw, "", 74, 428, 168, 21, 106);
            mkBtn(hw, "...", 246, 427, 36, 23, 4);

            mkLbl(hw, "2. Playlist (Doubly Linked List)", 302, 74, 280, 18, 0);
            lstPl = mkList(hw, 302, 94, 280, 265, 107);
            mkBtn(hw, "<< Prev", 302, 368, 66, 26, 5);
            mkBtn(hw, "Play/Pause", 372, 368, 82, 26, 6);
            mkBtn(hw, "Stop", 458, 368, 54, 26, 7);
            mkBtn(hw, "Next >>", 516, 368, 66, 26, 8);
            mkBtn(hw, "Switch Song", 302, 400, 136, 25, 9);
            mkBtn(hw, "Queue Up Next", 446, 400, 136, 25, 10);
            mkBtn(hw, "Delete from Playlist", 302, 432, 280, 25, 11);

            mkLbl(hw, "3. Up-Next (Queue)", 602, 74, 275, 18, 0);
            lstQ = mkList(hw, 602, 94, 275, 90, 108);
            mkLbl(hw, "4. History (Stack)", 602, 192, 275, 18, 0);
            lstHist = mkList(hw, 602, 212, 275, 95, 109);
            mkLbl(hw, "5. Genre Index (BST)", 602, 315, 275, 18, 0);
            edFilter = mkEdit(hw, "", 602, 335, 120, 21, 110);
            mkBtn(hw, "Filter", 726, 334, 70, 23, 12);
            mkBtn(hw, "All", 802, 334, 75, 23, 13);
            lstGen = mkList(hw, 602, 362, 275, 96, 111);

            mkLbl(hw, "6. CD Drive", 898, 74, 150, 18, 0);
            cdBox = CreateWindowA("SimpleCdClass", NULL, WS_CHILD | WS_VISIBLE, 898, 94, 150, 150, hw, NULL, NULL, NULL);
            lblCd = CreateWindowExA(WS_EX_CLIENTEDGE, "STATIC", "NO DISC", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, 898, 254, 150, 24, hw, (HMENU)112, NULL, NULL);
            SendMessageA(lblCd, WM_SETFONT, (WPARAM)fnMono, TRUE);

            lblVol = CreateWindowExA(WS_EX_CLIENTEDGE, "STATIC", "VOL [||||||||--] 80%", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, 898, 290, 150, 24, hw, (HMENU)113, NULL, NULL);
            SendMessageA(lblVol, WM_SETFONT, (WPARAM)fnMono, TRUE);
            mkBtn(hw, "Vol -", 898, 320, 46, 26, 14);
            mkBtn(hw, "Mute", 948, 320, 50, 26, 15);
            mkBtn(hw, "Vol +", 1002, 320, 46, 26, 16);

            SetTimer(hw, 1, 40, NULL);
            refreshUI(NULL);
            return 0;

        case WM_TIMER:
            if (cdSpin && cur) { cdAngle += 0.12; InvalidateRect(cdBox, NULL, FALSE); }
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps; HDC hdc = BeginPaint(hw, &ps);
            RECT r = {12, 8, 1074, 476};
            FillRect(hdc, &r, brGray); DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
            EndPaint(hw, &ps);
            return 0;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wp; int id = GetDlgCtrlID((HWND)lp);
            if (id == 99) { SetTextColor(hdc, RGB(255, 255, 255)); SetBkColor(hdc, RGB(0, 0, 128)); return (LRESULT)brNavy; }
            if (id >= 100) { SetTextColor(hdc, RGB(0, 255, 102)); SetBkColor(hdc, RGB(18, 24, 32)); return (LRESULT)brDark; }
            SetTextColor(hdc, RGB(0, 0, 0)); SetBkColor(hdc, RGB(192, 192, 192)); return (LRESULT)brGray;
        }
        case WM_CTLCOLORLISTBOX:
            SetTextColor((HDC)wp, RGB(0, 255, 128)); SetBkColor((HDC)wp, RGB(18, 24, 32)); return (LRESULT)brDark;
        case WM_CTLCOLOREDIT:
            SetTextColor((HDC)wp, RGB(255, 220, 90)); SetBkColor((HDC)wp, RGB(18, 24, 32)); return (LRESULT)brDark;

        case WM_COMMAND:
            switch (LOWORD(wp)) {
                case 4: { /* Browse audio file */
                    wchar_t wf[MAX_PATH] = L"";
                    OPENFILENAMEW ofn = {0};
                    ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hw;
                    ofn.lpstrFilter = L"Audio (*.mp3;*.wav;*.m4a;*.wma)\0*.mp3;*.wav;*.m4a;*.wma\0All\0*.*\0";
                    ofn.lpstrFile = wf; ofn.nMaxFile = MAX_PATH; ofn.Flags = OFN_FILEMUSTEXIST;
                    if (GetOpenFileNameW(&ofn)) {
                        char utf8[MAX_PATH];
                        WideCharToMultiByte(CP_UTF8, 0, wf, -1, utf8, MAX_PATH, NULL, NULL);
                        SetWindowTextA(edFile, utf8);
                    }
                    break;
                }
                case 3: { /* Add new song */
                    if (catCount >= MAX_SONGS) break;
                    Song s = {0}; s.id = nextId++;
                    GetWindowTextA(edTitle, s.title, 80); GetWindowTextA(edArt, s.artist, 60);
                    GetWindowTextA(edGen, s.genre, 30);
                    char sb[16], fp[MAX_PATH];
                    GetWindowTextA(edSec, sb, 16); s.sec = atoi(sb) > 0 ? atoi(sb) : 180;
                    GetWindowTextA(edFile, fp, MAX_PATH);
                    const char *p = fp; while (*p == ' ' || *p == '"') p++;
                    strncpy(s.path, p, MAX_PATH - 1);
                    size_t ln = strlen(s.path); while (ln > 0 && (s.path[ln - 1] == ' ' || s.path[ln - 1] == '"')) s.path[--ln] = '\0';
                    if (!s.title[0] || !s.artist[0] || !s.genre[0]) { MessageBoxA(hw, "Enter Title, Artist, Genre.", "Info", 0); break; }
                    catalog[catCount++] = s;
                    int empty = (head == NULL);
                    addToPlaylist(s);
                    if (empty && cur) { cdSpin = 1; audioPlayCurrent(); }
                    SetWindowTextA(edTitle, ""); SetWindowTextA(edArt, ""); SetWindowTextA(edGen, ""); SetWindowTextA(edFile, "");
                    refreshUI(NULL);
                    break;
                }
                case 1: { /* Add catalog -> playlist */
                    Song *s = findInCatalog(getSelId(lstCat));
                    int empty = (head == NULL);
                    if (s && addToPlaylist(*s) && empty && cur) { cdSpin = 1; audioPlayCurrent(); }
                    refreshUI(NULL);
                    break;
                }
                case 2: { /* Delete catalog */
                    int id = getSelId(lstCat), wasCur = (cur && cur->s.id == id);
                    deleteFromCatalog(id);
                    if (wasCur) { audioStop(); cdSpin = (cur != NULL); if (cur) audioPlayCurrent(); }
                    refreshUI(NULL);
                    break;
                }
                case 11: { /* Delete playlist */
                    int id = getSelId(lstPl), wasCur = (cur && cur->s.id == id);
                    deleteFromPlaylist(id);
                    if (wasCur) { audioStop(); cdSpin = (cur != NULL); if (cur) audioPlayCurrent(); }
                    refreshUI(NULL);
                    break;
                }
                case 5: /* Prev */
                    if (cur && cur->prev) { pushHistory(cur->s); cur = cur->prev; cdSpin = 1; audioPlayCurrent(); }
                    refreshUI(NULL);
                    break;
                case 8: { /* Next (Queue first, then Linked List) */
                    Song q;
                    if (dequeueUp(&q)) {
                        if (cur) pushHistory(cur->s);
                        addToPlaylist(q); cur = findInPlaylist(q.id); cdSpin = 1; audioPlayCurrent();
                    } else if (cur && cur->next) {
                        pushHistory(cur->s); cur = cur->next; cdSpin = 1; audioPlayCurrent();
                    }
                    refreshUI(NULL);
                    break;
                }
                case 6: /* Play/Pause */
                    if (!cur) break;
                    if (cur->s.path[0]) {
                        if (!isPlaying) { audioPlayCurrent(); cdSpin = 1; }
                        else if (isPaused) { IMediaControl_Run(pCtrl); isPaused = 0; cdSpin = 1; }
                        else { IMediaControl_Pause(pCtrl); isPaused = 1; cdSpin = 0; }
                    } else cdSpin = !cdSpin;
                    refreshUI(NULL);
                    break;
                case 7: /* Stop */
                    audioStop(); cdSpin = 0; refreshUI(NULL);
                    break;
                case 9: { /* Switch */
                    Node *t = findInPlaylist(getSelId(lstPl));
                    if (t) { if (cur && cur != t) pushHistory(cur->s); cur = t; cdSpin = 1; audioPlayCurrent(); }
                    refreshUI(NULL);
                    break;
                }
                case 10: { /* Queue Up Next */
                    int id = getSelId(lstPl); if (id < 0) id = getSelId(lstCat);
                    Song *s = findInCatalog(id); if (s) enqueueUp(*s);
                    refreshUI(NULL);
                    break;
                }
                case 12: { char g[30]; GetWindowTextA(edFilter, g, 30); refreshUI(g); break; }
                case 13: SetWindowTextA(edFilter, ""); refreshUI(NULL); break;
                case 14: isMuted = 0; volPct = (volPct >= 10) ? volPct - 10 : 0; applyVolume(); break;
                case 15: isMuted = !isMuted; applyVolume(); break;
                case 16: isMuted = 0; volPct = (volPct <= 90) ? volPct + 10 : 100; applyVolume(); break;
            }
            InvalidateRect(cdBox, NULL, FALSE);
            return 0;

        case WM_DESTROY:
            KillTimer(hw, 1); audioStop();
            DeleteObject(brGray); DeleteObject(brDark); DeleteObject(brNavy);
            DeleteObject(fnUi); DeleteObject(fnMono);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hw, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cl, int ns) {
    (void)hp; (void)cl;
    CoInitialize(NULL);

    WNDCLASSA wcCd = {0};
    wcCd.lpfnWndProc = CdProc; wcCd.hInstance = hi;
    wcCd.hCursor = LoadCursorA(NULL, IDC_ARROW); wcCd.lpszClassName = "SimpleCdClass";
    RegisterClassA(&wcCd);

    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WndProc; wc.hInstance = hi;
    wc.hbrBackground = CreateSolidBrush(RGB(0, 128, 128));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW); wc.lpszClassName = "SimpleMusicWin95";
    RegisterClassA(&wc);

    HWND hw = CreateWindowA("SimpleMusicWin95", "Windows 95 - Music Playlist System",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1102, 524, NULL, NULL, hi, NULL);
    ShowWindow(hw, ns); UpdateWindow(hw);

    MSG m;
    while (GetMessageA(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageA(&m); }
    CoUninitialize();
    return 0;
}
