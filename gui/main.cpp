// =====================================================================
//  XGhidra GUI - Aplikasi Simulasi Operasi Himpunan (Matematika Diskrit)
//  Dibuat menggunakan library GUI Raylib (C++)
//
//  Operasi yang diselesaikan:
//    1. Irisan (A irisan B)
//    2. Gabungan (A gabungan B)
//    3. Selisih (A - B dan B - A)
//    4. Beda Setangkup (A (+) B)
//    5. Komplemen (A^c dan B^c) - input S hanya diminta di menu ini
//    6. Perkalian Kartesian (A x B dan B x A)
//
//  Compile di macOS (setelah `brew install raylib`):
//    clang++ -std=c++11 main_gui.cpp -o xghidra_gui \
//      $(pkg-config --cflags --libs raylib) \
//      -framework Cocoa -framework IOKit -framework CoreVideo
// =====================================================================

#include "raylib.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

typedef vector<int> Himpunan;
typedef pair<int, int> Pasangan;
typedef vector<Pasangan> Kartesian;

const int MAKS_ANGGOTA = 20;
const int MAKS_SEMESTA = MAKS_ANGGOTA * 2;

enum OperasiAktif {
    OP_NONE = 0,
    OP_IRISAN,
    OP_GABUNGAN,
    OP_SELISIH,
    OP_BEDA_SETANGKUP,
    OP_KOMPLEMEN,
    OP_KARTESIAN
};

// ---------------------------------------------------------------------
//  WARNA TEMA (Light Academic)
// ---------------------------------------------------------------------
Color rgba(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255)
{
    Color c = { r, g, b, a };
    return c;
}

const Color COL_BG        = { 244, 246, 250, 255 };
const Color COL_PANEL     = { 255, 255, 255, 255 };
const Color COL_HEADER    = {  30,  41,  59, 255 };
const Color COL_BORDER    = { 203, 213, 225, 255 };
const Color COL_TEXT      = {  30,  41,  59, 255 };
const Color COL_MUTED     = { 100, 116, 139, 255 };
const Color COL_PRIMARY   = {  37,  99, 235, 255 };
const Color COL_PRIMARY_H = {  29,  78, 216, 255 };
const Color COL_ACTIVE    = {  15, 118, 110, 255 };
const Color COL_ERR       = { 220,  38,  38, 255 };
const Color COL_OK        = {  22, 163,  74, 255 };
const Color COL_SHADE_A   = { 147, 197, 253, 255 }; // Biru muda arsiran hasil
const Color COL_SHADE_B   = { 110, 231, 183, 255 }; // Hijau muda arsiran sekunder
const Color COL_EMPTY_REG = { 248, 250, 252, 255 };
const Color COL_RING_A    = {  37,  99, 235, 255 };
const Color COL_RING_B    = { 217, 119,   6, 255 };

// ---------------------------------------------------------------------
//  MANAJEMEN FONT (TTF / SISTEM / DEFAULT)
// ---------------------------------------------------------------------
Font gFont;
bool gFontLoaded = false;

void loadAppFont()
{
    const char *candidates[] = {
        "font.ttf",
        "font.otf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Supplemental/Verdana.ttf",
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };
    int count = (int)(sizeof(candidates) / sizeof(candidates[0]));
    for (int i = 0; i < count; i++) {
        if (FileExists(candidates[i])) {
            Font f = LoadFontEx(candidates[i], 32, NULL, 0);
            if (f.texture.id > 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                gFont = f;
                gFontLoaded = true;
                return;
            }
        }
    }
    gFont = GetFontDefault();
    gFontLoaded = false;
}

void drawUiText(const char *text, int x, int y, int fontSize, Color col)
{
    if (!gFontLoaded) {
        DrawText(text, x, y, fontSize, col);
        return;
    }
    Vector2 pos = { (float)x, (float)y };
    DrawTextEx(gFont, text, pos, (float)fontSize, 0.5f, col);
}

int measureUiText(const char *text, int fontSize)
{
    if (!gFontLoaded) {
        return MeasureText(text, fontSize);
    }
    Vector2 sz = MeasureTextEx(gFont, text, (float)fontSize, 0.5f);
    return (int)(sz.x + 0.5f);
}

// ---------------------------------------------------------------------
//  FUNGSI BANTU FORMAT & HIMPUNAN
// ---------------------------------------------------------------------
string angka(int x)
{
    ostringstream o;
    o << x;
    return o.str();
}

string tulis(const Himpunan &H)
{
    if (H.empty()) return "{} (himpunan kosong)";
    string s = "{";
    for (size_t i = 0; i < H.size(); i++) {
        if (i > 0) s += ", ";
        s += angka(H[i]);
    }
    s += "}";
    return s;
}

string tulisRingkas(const Himpunan &H)
{
    if (H.empty()) return "{}";
    string s = "{";
    for (size_t i = 0; i < H.size(); i++) {
        if (i > 0) s += ", ";
        s += angka(H[i]);
    }
    s += "}";
    return s;
}

string tulisKartesian(const Kartesian &K)
{
    if (K.empty()) return "{} (himpunan kosong)";
    string s = "{";
    for (size_t i = 0; i < K.size(); i++) {
        if (i > 0) s += ", ";
        s += "(" + angka(K[i].first) + ", " + angka(K[i].second) + ")";
    }
    s += "}";
    return s;
}

bool ada(const Himpunan &H, int x)
{
    return find(H.begin(), H.end(), x) != H.end();
}

Himpunan irisan(const Himpunan &A, const Himpunan &B)
{
    Himpunan H;
    for (size_t i = 0; i < A.size(); i++)
        if (ada(B, A[i])) H.push_back(A[i]);
    return H;
}

Himpunan gabungan(const Himpunan &A, const Himpunan &B)
{
    Himpunan H = A;
    for (size_t i = 0; i < B.size(); i++)
        if (!ada(A, B[i])) H.push_back(B[i]);
    sort(H.begin(), H.end());
    return H;
}

Himpunan selisih(const Himpunan &A, const Himpunan &B)
{
    Himpunan H;
    for (size_t i = 0; i < A.size(); i++)
        if (!ada(B, A[i])) H.push_back(A[i]);
    return H;
}

Himpunan bedaSetangkup(const Himpunan &A, const Himpunan &B)
{
    return gabungan(selisih(A, B), selisih(B, A));
}

Himpunan komplemen(const Himpunan &S, const Himpunan &X)
{
    return selisih(S, X);
}

Kartesian perkalianKartesian(const Himpunan &X, const Himpunan &Y)
{
    Kartesian K;
    for (size_t i = 0; i < X.size(); i++) {
        for (size_t j = 0; j < Y.size(); j++) {
            K.push_back(make_pair(X[i], Y[j]));
        }
    }
    return K;
}

// Parse teks input (pisahkan spasi atau koma) menjadi Himpunan terurut tanpa duplikat.
bool parseHimpunan(const string &teks, const string &nama, int maks, Himpunan &out, string &errMsg)
{
    out.clear();
    string bersih = teks;
    for (size_t i = 0; i < bersih.size(); i++) {
        if (bersih[i] == ',') bersih[i] = ' ';
    }

    istringstream iss(bersih);
    string token;
    while (iss >> token) {
        size_t pos = 0;
        if (token[0] == '-' || token[0] == '+') {
            if (token.size() == 1) {
                errMsg = nama + ": '" + token + "' bukan bilangan bulat.";
                return false;
            }
            pos = 1;
        }
        for (size_t i = pos; i < token.size(); i++) {
            if (!isdigit((unsigned char)token[i])) {
                errMsg = nama + ": '" + token + "' bukan bilangan bulat.";
                return false;
            }
        }

        char *endPtr = NULL;
        long val = strtol(token.c_str(), &endPtr, 10);
        if (val < INT_MIN || val > INT_MAX) {
            errMsg = nama + ": '" + token + "' di luar batas integer.";
            return false;
        }
        int x = (int)val;

        if (ada(out, x)) {
            errMsg = nama + ": " + angka(x) + " ganda (himpunan tidak boleh ada anggota sama).";
            return false;
        }
        if ((int)out.size() >= maks) {
            errMsg = nama + ": maksimal " + angka(maks) + " anggota.";
            return false;
        }
        out.push_back(x);
    }

    sort(out.begin(), out.end());
    errMsg.clear();
    return true;
}

// ---------------------------------------------------------------------
//  STRUKTUR UI & HELPER GAMBAR TEKS
// ---------------------------------------------------------------------
struct TextBox {
    Rectangle rect;
    string text;
    string placeholder;
    bool focused;
    int maxChars;
    float backspaceTimer;
};

bool gModalBlocking = false;

bool drawButton(Rectangle rec, const char *label, Color bg, Color bgHover, Color textColor, bool active = false)
{
    Vector2 m = GetMousePosition();
    bool hover = !gModalBlocking && CheckCollisionPointRec(m, rec);
    Color fill = active ? COL_ACTIVE : (hover ? bgHover : bg);

    DrawRectangleRounded(rec, 0.18f, 6, fill);
    if (active) {
        DrawRectangleRoundedLinesEx(rec, 0.18f, 6, 2.0f, COL_HEADER);
    }

    int tw = measureUiText(label, 15);
    int tx = (int)(rec.x + (rec.width - tw) / 2);
    int ty = (int)(rec.y + (rec.height - 15) / 2);
    drawUiText(label, tx, ty, 15, textColor);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void updateTextBox(TextBox &tb, bool &changed)
{
    changed = false;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        tb.focused = CheckCollisionPointRec(GetMousePosition(), tb.rect);
    }
    if (!tb.focused) {
        tb.backspaceTimer = 0.0f;
        return;
    }

    int ch = GetCharPressed();
    while (ch > 0) {
        if ((ch >= '0' && ch <= '9') || ch == '-' || ch == ' ' || ch == ',') {
            if ((int)tb.text.size() < tb.maxChars) {
                tb.text.push_back((char)ch);
                changed = true;
            }
        }
        ch = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE)) {
        if (!tb.text.empty()) {
            tb.text.pop_back();
            changed = true;
        }
        tb.backspaceTimer = 0.40f;
    } else if (IsKeyDown(KEY_BACKSPACE)) {
        tb.backspaceTimer -= GetFrameTime();
        if (tb.backspaceTimer <= 0.0f) {
            if (!tb.text.empty()) {
                tb.text.pop_back();
                changed = true;
            }
            tb.backspaceTimer = 0.045f;
        }
    } else {
        tb.backspaceTimer = 0.0f;
    }
}

void drawTextBox(const TextBox &tb, const char *label)
{
    drawUiText(label, (int)tb.rect.x, (int)tb.rect.y - 19, 14, COL_TEXT);
    DrawRectangleRounded(tb.rect, 0.14f, 6, WHITE);
    DrawRectangleRoundedLinesEx(tb.rect, 0.14f, 6, tb.focused ? 2.0f : 1.0f,
                                tb.focused ? COL_PRIMARY : COL_BORDER);

    BeginScissorMode((int)tb.rect.x + 6, (int)tb.rect.y + 2,
                     (int)tb.rect.width - 12, (int)tb.rect.height - 4);

    if (tb.text.empty() && !tb.focused) {
        drawUiText(tb.placeholder.c_str(), (int)tb.rect.x + 10, (int)tb.rect.y + 10, 15, COL_MUTED);
    } else {
        string shown = tb.text;
        int tw = measureUiText(shown.c_str(), 15);
        int maxW = (int)tb.rect.width - 20;
        int offsetX = (tw > maxW) ? (maxW - tw) : 0;
        drawUiText(shown.c_str(), (int)tb.rect.x + 10 + offsetX, (int)tb.rect.y + 10, 15, COL_TEXT);

        if (tb.focused && ((int)(GetTime() * 2.0) % 2 == 0)) {
            int cx = (int)tb.rect.x + 10 + offsetX + tw + 1;
            DrawLine(cx, (int)tb.rect.y + 7, cx, (int)tb.rect.y + (int)tb.rect.height - 7, COL_PRIMARY);
        }
    }

    EndScissorMode();
}

// Memecah teks panjang menjadi beberapa baris agar muat di lebar tertentu
vector<string> wrapTextLines(const string &line, int maxWidth, int fontSize)
{
    vector<string> out;
    if (line.empty()) {
        out.push_back("");
        return out;
    }
    if (measureUiText(line.c_str(), fontSize) <= maxWidth) {
        out.push_back(line);
        return out;
    }

    string cur;
    istringstream iss(line);
    string word;
    while (iss >> word) {
        string cand = cur.empty() ? word : (cur + " " + word);
        if (measureUiText(cand.c_str(), fontSize) <= maxWidth) {
            cur = cand;
        } else {
            if (!cur.empty()) out.push_back(cur);
            cur = word;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

// ---------------------------------------------------------------------
//  RENDER DIAGRAM VENN KE TEXTURE (ARSIRAN EXACT PER-PIXEL)
// ---------------------------------------------------------------------
struct VennDiagramCache {
    Image img;
    Texture2D tex;
    bool initialized;
    int width;
    int height;
};

void initVennCache(VennDiagramCache &vc, int w, int h)
{
    vc.width = w;
    vc.height = h;
    vc.img = GenImageColor(w, h, COL_EMPTY_REG);
    vc.tex = LoadTextureFromImage(vc.img);
    vc.initialized = true;
}

void unloadVennCache(VennDiagramCache &vc)
{
    if (vc.initialized) {
        UnloadTexture(vc.tex);
        UnloadImage(vc.img);
        vc.initialized = false;
    }
}

void renderVennTexture(VennDiagramCache &vc, bool adaS, bool r1, bool r2, bool r3, bool r4, Color shade)
{
    int w = vc.width;
    int h = vc.height;

    float cy = h * 0.52f;
    float R  = h * 0.36f;
    float cxA = w * 0.37f;
    float cxB = w * 0.63f;

    int boxPadX = 16;
    int boxPadY = 14;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            bool inBox = (!adaS) || (x >= boxPadX && x <= w - boxPadX && y >= boxPadY && y <= h - boxPadY);
            float dxA = x - cxA;
            float dyA = y - cy;
            float dA2 = dxA * dxA + dyA * dyA;

            float dxB = x - cxB;
            float dyB = y - cy;
            float dB2 = dxB * dxB + dyB * dyB;

            bool inA = dA2 <= R * R;
            bool inB = dB2 <= R * R;

            Color c = WHITE;
            if (!inBox) {
                c = COL_PANEL;
            } else {
                bool active = false;
                if (inA && !inB) active = r1;
                else if (inA && inB) active = r2;
                else if (!inA && inB) active = r3;
                else active = (adaS && r4);

                c = active ? shade : COL_EMPTY_REG;
            }

            // Garis tepi lingkaran A dan B
            if (dA2 >= (R - 2.2f) * (R - 2.2f) && dA2 <= (R + 1.0f) * (R + 1.0f)) {
                c = COL_RING_A;
            }
            if (dB2 >= (R - 2.2f) * (R - 2.2f) && dB2 <= (R + 1.0f) * (R + 1.0f)) {
                c = COL_RING_B;
            }

            // Garis kotak Semesta S
            if (adaS && inBox &&
                (x <= boxPadX + 1 || x >= w - boxPadX - 1 || y <= boxPadY + 1 || y >= h - boxPadY - 1)) {
                c = COL_HEADER;
            }

            ImageDrawPixel(&vc.img, x, y, c);
        }
    }

    UpdateTexture(vc.tex, vc.img.data);
}

void drawCenteredWrapped(const string &text, int cx, int cy, int maxW, int fontSize, Color col)
{
    vector<string> lines = wrapTextLines(text, maxW, fontSize);
    int maxLines = min((int)lines.size(), 3);
    int totalH = maxLines * (fontSize + 2);
    int startY = cy - totalH / 2;
    for (int i = 0; i < maxLines; i++) {
        string line = lines[i];
        if (i == maxLines - 1 && (int)lines.size() > maxLines) {
            if (line.size() > 3) line = line.substr(0, line.size() - 3) + "...";
        }
        int tw = measureUiText(line.c_str(), fontSize);
        drawUiText(line.c_str(), cx - tw / 2, startY + i * (fontSize + 2), fontSize, col);
    }
}

void drawVennPanel(const VennDiagramCache &vc, int px, int py, const char *judulVenn,
                   const Himpunan &A, const Himpunan &B, const Himpunan &S,
                   bool adaS, bool r1, bool r2, bool r3, bool r4)
{
    drawUiText(judulVenn, px, py, 16, COL_HEADER);
    int tx = px;
    int ty = py + 24;
    DrawTexture(vc.tex, tx, ty, WHITE);

    int w = vc.width;
    int h = vc.height;
    float cy = h * 0.52f;
    float cxA = w * 0.37f;
    float cxB = w * 0.63f;

    // Label himpunan A, B, S
    drawUiText("A", tx + (int)(cxA - w * 0.16f), ty + 18, 17, COL_RING_A);
    drawUiText("B", tx + (int)(cxB + w * 0.13f), ty + 18, 17, COL_RING_B);
    if (adaS) {
        drawUiText("S", tx + 24, ty + 20, 17, COL_HEADER);
    }

    // Anggota di dalam masing-masing daerah
    Himpunan d1 = selisih(A, B);
    Himpunan d2 = irisan(A, B);
    Himpunan d3 = selisih(B, A);
    Himpunan d4 = adaS ? selisih(S, gabungan(A, B)) : Himpunan();

    int c1x = tx + (int)(w * 0.27f);
    int c2x = tx + (int)(w * 0.50f);
    int c3x = tx + (int)(w * 0.73f);
    int ccy = ty + (int)cy;

    drawCenteredWrapped(tulisRingkas(d1), c1x, ccy, (int)(w * 0.18f), 13, r1 ? COL_HEADER : COL_MUTED);
    drawCenteredWrapped(tulisRingkas(d2), c2x, ccy, (int)(w * 0.14f), 13, r2 ? COL_HEADER : COL_MUTED);
    drawCenteredWrapped(tulisRingkas(d3), c3x, ccy, (int)(w * 0.18f), 13, r3 ? COL_HEADER : COL_MUTED);

    if (adaS) {
        string luar = "Luar: " + tulisRingkas(d4);
        drawUiText(luar.c_str(), tx + 24, ty + h - 34, 13, r4 ? COL_HEADER : COL_MUTED);
    }
}

// ---------------------------------------------------------------------
//  PEMBANGUN TEKS STEP-BY-STEP UNTUK PANEL BAWAH
// ---------------------------------------------------------------------
struct AppState {
    Himpunan A, B, S;
    bool siapAB;
    bool dirtyAB;
    bool siapS;
    bool showSInput;
    bool showTutorial;
    int tutorialPage;
    OperasiAktif op;
    int subTab; // 0 = A x B, 1 = B x A untuk Kartesian
    vector<string> steps;
    string statusMsg;
    Color statusColor;
    float stepsScroll;
};

void buildStepsIrisan(AppState &st)
{
    st.steps.clear();
    st.steps.push_back("Rumus : A irisan B = {x | x anggota A dan x anggota B}");
    st.steps.push_back("");
    st.steps.push_back("Langkah 1: Periksa setiap anggota A, apakah juga ada di B.");
    if (st.A.empty()) st.steps.push_back("   (A kosong, tidak ada anggota yang diperiksa)");
    Himpunan hasil;
    for (size_t i = 0; i < st.A.size(); i++) {
        bool di = ada(st.B, st.A[i]);
        st.steps.push_back("   " + angka(st.A[i]) + " ada di B? " +
                           (di ? "Ya -> masuk irisan" : "Tidak -> tidak masuk"));
        if (di) hasil.push_back(st.A[i]);
    }
    st.steps.push_back("Langkah 2: A irisan B = " + tulis(hasil));
    st.steps.push_back("Langkah 3: Kardinalitas |A irisan B| = " + angka((int)hasil.size()));
    Himpunan cek = irisan(st.B, st.A);
    st.steps.push_back("Pengecekan (komutatif): B irisan A = " + tulis(cek) + " -> " +
                       (cek == hasil ? "sama" : "TIDAK sama"));
}

void buildStepsGabungan(AppState &st)
{
    st.steps.clear();
    st.steps.push_back("Rumus : A gabungan B = {x | x anggota A atau x anggota B}");
    st.steps.push_back("");
    st.steps.push_back("Langkah 1: Mulai dari semua anggota A = " + tulis(st.A));
    st.steps.push_back("Langkah 2: Periksa anggota B yang belum ada di A.");
    if (st.B.empty()) st.steps.push_back("   (B kosong, tidak ada anggota yang diperiksa)");
    for (size_t i = 0; i < st.B.size(); i++) {
        bool di = ada(st.A, st.B[i]);
        st.steps.push_back("   " + angka(st.B[i]) + " sudah di A? " +
                           (di ? "Ya -> dilewati" : "Tidak -> ditambahkan"));
    }
    Himpunan hasil = gabungan(st.A, st.B);
    st.steps.push_back("Langkah 3: Urutkan hasil -> A gabungan B = " + tulis(hasil));
    st.steps.push_back("Langkah 4: Kardinalitas |A gabungan B| = " + angka((int)hasil.size()));
    int irs = (int)irisan(st.A, st.B).size();
    int rumus = (int)st.A.size() + (int)st.B.size() - irs;
    st.steps.push_back("Pengecekan (Inklusi-Eksklusi): |A| + |B| - |A irisan B| = " +
                       angka((int)st.A.size()) + " + " + angka((int)st.B.size()) + " - " +
                       angka(irs) + " = " + angka(rumus) + " -> " +
                       (rumus == (int)hasil.size() ? "sama dengan hasil" : "TIDAK sama"));
}

void appendSelisihSteps(vector<string> &steps, const Himpunan &X, const Himpunan &Y,
                        const string &nx, const string &ny)
{
    string op = nx + " - " + ny;
    steps.push_back("--- " + op + " ---");
    steps.push_back("Rumus : " + op + " = {x | x anggota " + nx + " dan x bukan anggota " + ny + "}");
    if (X.empty()) steps.push_back("   (" + nx + " kosong)");
    Himpunan hasil;
    for (size_t i = 0; i < X.size(); i++) {
        bool di = ada(Y, X[i]);
        steps.push_back("   " + angka(X[i]) + " ada di " + ny + "? " +
                        (di ? "Ya -> dibuang" : "Tidak -> masuk hasil"));
        if (!di) hasil.push_back(X[i]);
    }
    int irs = (int)irisan(X, Y).size();
    int rumus = (int)X.size() - irs;
    steps.push_back("Hasil : " + op + " = " + tulis(hasil) + "   (|" + op + "| = " + angka((int)hasil.size()) + ")");
    steps.push_back("Cek   : |" + nx + "| - |" + nx + " irisan " + ny + "| = " + angka(rumus) +
                    (rumus == (int)hasil.size() ? " (sama)" : " (TIDAK sama)"));
    steps.push_back("");
}

void buildStepsSelisih(AppState &st)
{
    st.steps.clear();
    appendSelisihSteps(st.steps, st.A, st.B, "A", "B");
    appendSelisihSteps(st.steps, st.B, st.A, "B", "A");
    st.steps.push_back("Catatan: A - B tidak selalu sama dengan B - A (tidak komutatif).");
}

void buildStepsBedaSetangkup(AppState &st)
{
    st.steps.clear();
    Himpunan ab = selisih(st.A, st.B);
    Himpunan ba = selisih(st.B, st.A);
    Himpunan hasil = gabungan(ab, ba);
    Himpunan gab = gabungan(st.A, st.B);
    Himpunan irs = irisan(st.A, st.B);
    Himpunan cek = selisih(gab, irs);

    st.steps.push_back("Rumus : A (+) B = (A - B) gabungan (B - A)");
    st.steps.push_back("");
    st.steps.push_back("Langkah 1: A - B = " + tulis(ab));
    st.steps.push_back("Langkah 2: B - A = " + tulis(ba));
    st.steps.push_back("Langkah 3: (A - B) gabungan (B - A) = " + tulis(hasil));
    st.steps.push_back("Langkah 4: Kardinalitas |A (+) B| = " + angka((int)hasil.size()));
    st.steps.push_back("");
    st.steps.push_back("Pengecekan: (A gabungan B) - (A irisan B) = " + tulis(gab) + " - " +
                       tulis(irs) + " = " + tulis(cek) + " -> " +
                       (cek == hasil ? "sama dengan hasil" : "TIDAK sama"));
}

void appendKomplemenSteps(vector<string> &steps, const Himpunan &S, const Himpunan &X, const string &nx)
{
    string op = nx + "^c";
    steps.push_back("--- " + op + " ---");
    steps.push_back("Rumus : " + op + " = S - " + nx + " = {x | x anggota S dan x bukan anggota " + nx + "}");
    Himpunan hasil = komplemen(S, X);
    for (size_t i = 0; i < S.size(); i++) {
        bool di = ada(X, S[i]);
        steps.push_back("   " + angka(S[i]) + " ada di " + nx + "? " +
                        (di ? "Ya -> bukan komplemen" : "Tidak -> masuk " + op));
    }
    int rumus = (int)S.size() - (int)X.size();
    Himpunan ganda = komplemen(S, hasil);
    steps.push_back("Hasil : " + op + " = " + tulis(hasil) + "   (|" + op + "| = " + angka((int)hasil.size()) + ")");
    steps.push_back("Cek 1 : |S| - |" + nx + "| = " + angka(rumus) +
                    (rumus == (int)hasil.size() ? " (sama)" : " (TIDAK sama)"));
    steps.push_back("Cek 2 : (" + op + ")^c = " + tulis(ganda) +
                    (ganda == X ? " (sama dengan " + nx + ")" : " (TIDAK sama)"));
    steps.push_back("");
}

void buildStepsKomplemen(AppState &st)
{
    st.steps.clear();
    st.steps.push_back("Himpunan Semesta S = " + tulis(st.S) + "   (|S| = " + angka((int)st.S.size()) + ")");
    st.steps.push_back("");
    appendKomplemenSteps(st.steps, st.S, st.A, "A");
    appendKomplemenSteps(st.steps, st.S, st.B, "B");

    Himpunan kiri = komplemen(st.S, gabungan(st.A, st.B));
    Himpunan kanan = irisan(komplemen(st.S, st.A), komplemen(st.S, st.B));
    st.steps.push_back("Pengecekan Hukum De Morgan:");
    st.steps.push_back("  (A gabungan B)^c = " + tulis(kiri));
    st.steps.push_back("  A^c irisan B^c   = " + tulis(kanan) + " -> " +
                       (kiri == kanan ? "sama (Hukum De Morgan terpenuhi)" : "TIDAK sama"));
}

void buildStepsKartesian(AppState &st)
{
    st.steps.clear();
    Kartesian ab = perkalianKartesian(st.A, st.B);
    Kartesian ba = perkalianKartesian(st.B, st.A);

    st.steps.push_back("Rumus : A x B = {(x, y) | x anggota A dan y anggota B}");
    st.steps.push_back("");
    st.steps.push_back("1. A x B = " + tulisKartesian(ab));
    st.steps.push_back("   |A x B| = " + angka((int)ab.size()) + "  (cek: |A| * |B| = " +
                       angka((int)st.A.size()) + " * " + angka((int)st.B.size()) + " = " +
                       angka((int)(st.A.size() * st.B.size())) + ")");
    st.steps.push_back("");
    st.steps.push_back("2. B x A = " + tulisKartesian(ba));
    st.steps.push_back("   |B x A| = " + angka((int)ba.size()) + "  (cek: |B| * |A| = " +
                       angka((int)st.B.size()) + " * " + angka((int)st.A.size()) + " = " +
                       angka((int)(st.B.size() * st.A.size())) + ")");
    st.steps.push_back("");
    st.steps.push_back(string("Catatan: A x B ") + (ab == ba ? "sama dengan" : "tidak sama dengan") +
                       " B x A (tidak selalu komutatif).");
}

// ---------------------------------------------------------------------
//  GAMBAR TABEL KARTESIAN
// ---------------------------------------------------------------------
void drawKartesianTable(int px, int py, int pw, int ph, const Himpunan &X, const Himpunan &Y,
                        const string &nx, const string &ny)
{
    string title = "Tabel Pasangan Terurut (" + nx + " x " + ny + ")";
    drawUiText(title.c_str(), px, py, 16, COL_HEADER);

    if (X.empty() || Y.empty()) {
        drawUiText("(Tabel kosong karena salah satu himpunan tidak memiliki anggota)", px, py + 40, 15, COL_MUTED);
        return;
    }

    int startY = py + 30;
    int availW = pw - 10;
    int availH = ph - 36;

    int cols = (int)Y.size() + 1;
    int rows = (int)X.size() + 1;
    int cellW = max(58, min(110, availW / cols));
    int cellH = max(24, min(36, availH / rows));

    BeginScissorMode(px, startY, availW, availH);

    // Header baris & kolom
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            Rectangle cell = { (float)(px + c * cellW), (float)(startY + r * cellH), (float)cellW, (float)cellH };
            Color bg = (r == 0 || c == 0) ? rgba(226, 232, 240) : WHITE;
            if (r == 0 && c == 0) bg = rgba(203, 213, 225);

            DrawRectangleRec(cell, bg);
            DrawRectangleLinesEx(cell, 1.0f, COL_BORDER);

            string txt;
            Color tcol = COL_TEXT;
            if (r == 0 && c == 0) {
                txt = nx + " \\ " + ny;
            } else if (r == 0) {
                txt = angka(Y[c - 1]);
                tcol = COL_RING_B;
            } else if (c == 0) {
                txt = angka(X[r - 1]);
                tcol = COL_RING_A;
            } else {
                txt = "(" + angka(X[r - 1]) + "," + angka(Y[c - 1]) + ")";
            }

            int fs = (cellW < 72) ? 12 : 13;
            int tw = measureUiText(txt.c_str(), fs);
            drawUiText(txt.c_str(), (int)(cell.x + (cell.width - tw) / 2),
                       (int)(cell.y + (cell.height - fs) / 2), fs, tcol);
        }
    }

    EndScissorMode();
}

// ---------------------------------------------------------------------
//  FUNGSI SINKRONISASI INPUT & OPERASI
// ---------------------------------------------------------------------
bool trySaveAB(AppState &st, const TextBox &tbA, const TextBox &tbB)
{
    Himpunan newA, newB;
    string err;
    if (!parseHimpunan(tbA.text, "Himpunan A", MAKS_ANGGOTA, newA, err)) {
        st.statusMsg = err;
        st.statusColor = COL_ERR;
        return false;
    }
    if (!parseHimpunan(tbB.text, "Himpunan B", MAKS_ANGGOTA, newB, err)) {
        st.statusMsg = err;
        st.statusColor = COL_ERR;
        return false;
    }
    st.A = newA;
    st.B = newB;
    st.siapAB = true;
    st.dirtyAB = false;
    st.S.clear();
    st.siapS = false;
    st.statusMsg = "Himpunan A dan B tersimpan.";
    st.statusColor = COL_OK;
    return true;
}

void updateVennVisuals(const AppState &st, VennDiagramCache &vc1, VennDiagramCache &vc2)
{
    switch (st.op) {
        case OP_IRISAN:
            renderVennTexture(vc1, false, false, true, false, false, COL_SHADE_A);
            break;
        case OP_GABUNGAN:
            renderVennTexture(vc1, false, true, true, true, false, COL_SHADE_A);
            break;
        case OP_SELISIH:
            renderVennTexture(vc1, false, true, false, false, false, COL_SHADE_A);
            renderVennTexture(vc2, false, false, false, true, false, COL_SHADE_B);
            break;
        case OP_BEDA_SETANGKUP:
            renderVennTexture(vc1, false, true, false, true, false, COL_SHADE_A);
            break;
        case OP_KOMPLEMEN:
            renderVennTexture(vc1, true, false, false, true, true, COL_SHADE_A);
            renderVennTexture(vc2, true, true, false, false, true, COL_SHADE_B);
            break;
        default:
            break;
    }
}

void activateOperation(AppState &st, OperasiAktif op, VennDiagramCache &vc1, VennDiagramCache &vc2)
{
    st.op = op;
    st.stepsScroll = 0.0f;
    st.subTab = 0;

    if (op == OP_IRISAN) buildStepsIrisan(st);
    else if (op == OP_GABUNGAN) buildStepsGabungan(st);
    else if (op == OP_SELISIH) buildStepsSelisih(st);
    else if (op == OP_BEDA_SETANGKUP) buildStepsBedaSetangkup(st);
    else if (op == OP_KOMPLEMEN) buildStepsKomplemen(st);
    else if (op == OP_KARTESIAN) buildStepsKartesian(st);

    updateVennVisuals(st, vc1, vc2);
}

void drawTutorialPopup(AppState &st, int winW, int winH)
{
    if (!st.showTutorial) return;

    gModalBlocking = false;

    // Latar belakang gelap semi-transparan
    DrawRectangle(0, 0, winW, winH, rgba(15, 23, 42, 155));

    int mw = 650;
    int mh = 420;
    int mx = (winW - mw) / 2;
    int my = (winH - mh) / 2;

    Rectangle modal = { (float)mx, (float)my, (float)mw, (float)mh };
    DrawRectangleRounded(modal, 0.04f, 8, WHITE);
    DrawRectangleRoundedLinesEx(modal, 0.04f, 8, 1.5f, COL_BORDER);

    // Header modal
    DrawRectangleRounded({ (float)mx, (float)my, (float)mw, 56 }, 0.04f, 8, COL_PRIMARY);
    DrawRectangle(mx, my + 28, mw, 28, COL_PRIMARY);
    drawUiText("Panduan Cara Pakai Aplikasi (Untuk Pemula)", mx + 22, my + 16, 19, WHITE);

    if (drawButton({ (float)(mx + mw - 46), (float)(my + 12), 32, 32 }, "X",
                   rgba(29, 78, 216), rgba(30, 64, 175), WHITE)) {
        st.showTutorial = false;
        return;
    }

    // Indikator halaman
    string pageInfo = "Langkah " + angka(st.tutorialPage + 1) + " dari 3";
    drawUiText(pageInfo.c_str(), mx + 24, my + 70, 14, COL_PRIMARY);

    int cx = mx + 24;
    int cy = my + 94;
    int cw = mw - 48;

    if (st.tutorialPage == 0) {
        drawUiText("1. Mengisi Himpunan A dan B", cx, cy, 18, COL_HEADER);
        const char *lines[] = {
            "Himpunan adalah kumpulan angka unik (tidak boleh ada angka kembar).",
            "",
            "- Klik kotak 'Himpunan A' di panel sebelah kiri.",
            "- Ketik bilangan bulat, pisahkan dengan spasi atau koma.",
            "  Contoh: 1 2 3   atau   -2, 0, 5",
            "- Lakukan hal yang sama untuk kotak 'Himpunan B'.",
            "- Klik tombol 'Simpan A & B' (atau tekan Enter)."
        };
        for (int i = 0; i < 7; i++) {
            drawUiText(lines[i], cx, cy + 28 + i * 22, 14, COL_TEXT);
        }
        DrawRectangleRounded({ (float)cx, (float)(my + 296), (float)cw, 38 }, 0.15f, 6, rgba(239, 246, 255));
        drawUiText("Tips: Maksimal 20 angka per himpunan. Untuk himpunan kosong, biarkan kotak kosong.",
                cx + 12, my + 308, 13, COL_PRIMARY);
    } else if (st.tutorialPage == 1) {
        drawUiText("2. Memilih Operasi & Membaca Hasil", cx, cy, 18, COL_HEADER);
        const char *lines[] = {
            "Setelah A & B disimpan, pilih salah satu tombol operasi di kiri:",
            "- Irisan: angka yang ada di A dan di B sekaligus.",
            "- Gabungan: seluruh angka dari A dan B tanpa duplikat.",
            "- Selisih (A - B / B - A): angka yang hanya ada di salah satu himpunan.",
            "- Beda Setangkup: gabungan A dan B dikurangi irisannya.",
            "- Perkalian Kartesian: semua pasangan (x, y) dalam bentuk tabel.",
            "",
            "Area berwarna pada Diagram Venn di kanan atas adalah hasil akhirnya."
        };
        for (int i = 0; i < 8; i++) {
            drawUiText(lines[i], cx, cy + 28 + i * 24, 14, COL_TEXT);
        }
    } else {
        drawUiText("3. Menu Komplemen & Kontrol Layar", cx, cy, 18, COL_HEADER);
        const char *lines[] = {
            "- Menu [5] Komplemen mencari angka di luar A atau B.",
            "- Saat memilih Komplemen, akan muncul kotak 'Himpunan Semesta S'.",
            "  Isi S dengan semua angka semesta yang mencakup seluruh A dan B",
            "  (contoh: jika A={1,2} dan B={2,3}, S bisa diisi 1 2 3 4 5).",
            "- Setelah diproses, S otomatis tampil di bagian 'Data saat ini'.",
            "- Klik 'Layar Penuh' (atau F11) untuk memperbesar jendela.",
            "- Klik tombol 'Tutorial' di kanan atas untuk membuka panduan ini lagi."
        };
        for (int i = 0; i < 7; i++) {
            drawUiText(lines[i], cx, cy + 30 + i * 24, 14, COL_TEXT);
        }
    }

    // Garis & tombol navigasi bawah
    DrawLine(mx + 20, my + mh - 62, mx + mw - 20, my + mh - 62, COL_BORDER);

    if (drawButton({ (float)(mx + 24), (float)(my + mh - 48), 96, 34 }, "Tutup",
                   rgba(241, 245, 249), rgba(226, 232, 240), COL_MUTED)) {
        st.showTutorial = false;
        return;
    }

    if (st.tutorialPage > 0) {
        if (drawButton({ (float)(mx + mw - 252), (float)(my + mh - 48), 110, 34 }, "Sebelumnya",
                       rgba(226, 232, 240), rgba(203, 213, 225), COL_TEXT)) {
            st.tutorialPage--;
        }
    }

    if (st.tutorialPage < 2) {
        if (drawButton({ (float)(mx + mw - 134), (float)(my + mh - 48), 110, 34 }, "Berikutnya",
                    COL_PRIMARY, COL_PRIMARY_H, WHITE)) {
            st.tutorialPage++;
        }
    } else {
        if (drawButton({ (float)(mx + mw - 144), (float)(my + mh - 48), 120, 34 }, "Mulai Pakai",
                    COL_OK, rgba(21, 128, 61), WHITE)) {
            st.showTutorial = false;
        }
    }
}

// ---------------------------------------------------------------------
//  MAIN LOOP GUI
// ---------------------------------------------------------------------
int main()
{
    const int WIN_W = 1180;
    const int WIN_H = 760;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(WIN_W, WIN_H, "XGhidra GUI - Simulasi Operasi Himpunan (Matematika Diskrit)");
    SetExitKey(KEY_NULL);
    SetWindowMinSize(960, 680);
    SetTargetFPS(60);
    loadAppFont();

    VennDiagramCache vcSingle, vcDual1, vcDual2;
    initVennCache(vcSingle, 520, 265);
    initVennCache(vcDual1, 368, 250);
    initVennCache(vcDual2, 368, 250);

    TextBox tbA = { { 28, 98, 304, 34 }, "", "Contoh: 1 2 3", false, 100, 0.0f };
    TextBox tbB = { { 28, 158, 304, 34 }, "", "Contoh: 2 3 4", false, 100, 0.0f };
    TextBox tbS = { { 28, 512, 304, 34 }, "", "Contoh: 1 2 3 4 5 6", false, 180, 0.0f };

    AppState st;
    st.siapAB = false;
    st.dirtyAB = false;
    st.siapS = false;
    st.showSInput = false;
    st.showTutorial = true;
    st.tutorialPage = 0;
    st.op = OP_NONE;
    st.subTab = 0;
    st.stepsScroll = 0.0f;
    st.statusMsg = "Masukkan anggota himpunan A dan B (bilangan bulat).";
    st.statusColor = COL_MUTED;

    while (!WindowShouldClose()) {
        // ------------------ UPDATE INPUT ------------------
        if (st.showTutorial && IsKeyPressed(KEY_ESCAPE)) {
            st.showTutorial = false;
        }

        bool changedA = false, changedB = false, changedS = false;
        if (!st.showTutorial) {
            updateTextBox(tbA, changedA);
            updateTextBox(tbB, changedB);
            if (st.showSInput) {
                updateTextBox(tbS, changedS);
            }
        }

        if (changedA || changedB) {
            st.dirtyAB = true;
            st.siapS = false;
        }

        // ------------------ LAYOUT DINAMIS ----------------
        int winW = GetScreenWidth();
        int winH = GetScreenHeight();

        if (!st.showTutorial && IsKeyPressed(KEY_F11)) {
            if (IsWindowMaximized()) RestoreWindow();
            else MaximizeWindow();
        }

        float visH = (float)max(310, (int)((winH - 106) * 0.48f));
        Rectangle panelLeft  = { 16, 76, 328, (float)(winH - 92) };
        Rectangle panelVis   = { 360, 76, (float)(winW - 376), visH };
        Rectangle panelSteps = { 360, 76 + visH + 14, (float)(winW - 376), (float)(winH - (76 + visH + 30)) };

        // Scroll di panel langkah
        Vector2 mouse = GetMousePosition();
        if (!st.showTutorial && CheckCollisionPointRec(mouse, panelSteps)) {
            float wheel = GetMouseWheelMove();
            st.stepsScroll -= wheel * 28.0f;
            if (st.stepsScroll < 0.0f) st.stepsScroll = 0.0f;
        }

        // ------------------ RENDER ------------------------
        gModalBlocking = st.showTutorial;
        BeginDrawing();
        ClearBackground(COL_BG);

        // Header Bar
        DrawRectangle(0, 0, winW, 60, COL_HEADER);
        drawUiText("XGhidra - Simulasi Operasi Himpunan", 20, 14, 22, WHITE);
        drawUiText("Matematika Diskrit (GUI)", 20, 39, 13, rgba(148, 163, 184));

        // Tombol Tutorial & Layar Penuh di pojok kanan header
        if (drawButton({ (float)(winW - 230), 14, 92, 32 }, "Tutorial",
                       COL_PRIMARY, COL_PRIMARY_H, WHITE)) {
            st.showTutorial = true;
            st.tutorialPage = 0;
        }

        bool isMax = IsWindowMaximized();
        if (drawButton({ (float)(winW - 130), 14, 114, 32 },
                       isMax ? "Normal" : "Layar Penuh",
                       rgba(51, 65, 85), rgba(71, 85, 105), WHITE)) {
            if (isMax) RestoreWindow();
            else MaximizeWindow();
        }

        // Data saat ini di pojok kanan header
        if (st.siapAB) {
            string info = "A = " + tulisRingkas(st.A) + "   |   B = " + tulisRingkas(st.B);
            if (st.siapS) info += "   |   S = " + tulisRingkas(st.S);
            int iw = measureUiText(info.c_str(), 14);
            int maxInfoX = winW - 246;
            if (maxInfoX - iw > 360) {
                drawUiText(info.c_str(), maxInfoX - iw, 23, 14, rgba(226, 232, 240));
            }
        }

        // Panel Kiri
        DrawRectangleRounded(panelLeft, 0.03f, 8, COL_PANEL);
        DrawRectangleRoundedLinesEx(panelLeft, 0.03f, 8, 1.0f, COL_BORDER);

        drawTextBox(tbA, "Himpunan A (maks 20, pisah spasi/koma):");
        drawTextBox(tbB, "Himpunan B (maks 20, pisah spasi/koma):");

        bool klikSimpan = drawButton({ 28, 202, 194, 32 }, "Simpan A & B", COL_PRIMARY, COL_PRIMARY_H, WHITE);
        bool klikReset  = drawButton({ 230, 202, 102, 32 }, "Reset", rgba(100, 116, 139), rgba(71, 85, 105), WHITE);

        if (!st.showTutorial && (klikSimpan || ((tbA.focused || tbB.focused) && IsKeyPressed(KEY_ENTER)))) {
            if (trySaveAB(st, tbA, tbB)) {
                st.showSInput = false;
                if (st.op == OP_KOMPLEMEN) {
                    st.op = OP_NONE;
                } else if (st.op == OP_SELISIH) {
                    activateOperation(st, OP_SELISIH, vcDual1, vcDual2);
                } else if (st.op != OP_NONE) {
                    activateOperation(st, st.op, vcSingle, vcDual2);
                }
            }
        }
        if (klikReset) {
            tbA.text.clear();
            tbB.text.clear();
            tbS.text.clear();
            st.A.clear();
            st.B.clear();
            st.S.clear();
            st.siapAB = false;
            st.dirtyAB = false;
            st.siapS = false;
            st.showSInput = false;
            st.op = OP_NONE;
            st.steps.clear();
            st.statusMsg = "Data direset. Masukkan kembali himpunan A dan B.";
            st.statusColor = COL_MUTED;
        }

        // Daftar tombol operasi
        drawUiText("Pilih Operasi Himpunan:", 28, 244, 15, COL_HEADER);
        const char *opLabels[6] = {
            "[1] Irisan (A irisan B)",
            "[2] Gabungan (A gabungan B)",
            "[3] Selisih (A - B dan B - A)",
            "[4] Beda Setangkup (A (+) B)",
            "[5] Komplemen (A^c dan B^c)",
            "[6] Perkalian Kartesian (A x B)"
        };
        OperasiAktif opEnum[6] = {
            OP_IRISAN, OP_GABUNGAN, OP_SELISIH, OP_BEDA_SETANGKUP, OP_KOMPLEMEN, OP_KARTESIAN
        };

        for (int i = 0; i < 6; i++) {
            Rectangle btn = { 28, (float)(266 + i * 36), 304, 31 };
            bool isAktif = (st.op == opEnum[i]);
            if (drawButton(btn, opLabels[i], rgba(241, 245, 249),
                           rgba(226, 232, 240), isAktif ? WHITE : COL_TEXT, isAktif)) {
                if ((!st.siapAB || st.dirtyAB) && !trySaveAB(st, tbA, tbB)) {
                    // Status error sudah diset oleh trySaveAB
                } else {
                    if (opEnum[i] == OP_KOMPLEMEN) {
                        st.showSInput = true;
                        st.statusMsg = "Masukkan himpunan semesta S (memuat A gabungan B).";
                        st.statusColor = COL_PRIMARY;
                    } else {
                        st.showSInput = false;
                        if (opEnum[i] == OP_SELISIH) {
                            activateOperation(st, OP_SELISIH, vcDual1, vcDual2);
                        } else {
                            activateOperation(st, opEnum[i], vcSingle, vcDual2);
                        }
                    }
                }
            }
        }

        // Input Himpunan S (HANYA muncul saat user memilih menu Komplemen)
        if (st.showSInput) {
            DrawRectangleRounded({ 24, 486, 312, 114 }, 0.06f, 6, rgba(239, 246, 255));
            DrawRectangleRoundedLinesEx({ 24, 486, 312, 114 }, 0.06f, 6, 1.0f, COL_PRIMARY);
            drawTextBox(tbS, "Himpunan Semesta S (wajib muat A u B):");

            bool klikProsesS = drawButton({ 28, 556, 304, 32 }, "Proses Komplemen", COL_PRIMARY, COL_PRIMARY_H, WHITE);
            if (!st.showTutorial && (klikProsesS || (tbS.focused && IsKeyPressed(KEY_ENTER)))) {
                Himpunan newS;
                string err;
                if (!parseHimpunan(tbS.text, "Himpunan S", MAKS_SEMESTA, newS, err)) {
                    st.statusMsg = err;
                    st.statusColor = COL_ERR;
                } else {
                    Himpunan kurang = selisih(gabungan(st.A, st.B), newS);
                    if (!kurang.empty()) {
                        st.statusMsg = "S belum memuat: " + tulisRingkas(kurang);
                        st.statusColor = COL_ERR;
                    } else {
                        st.S = newS;
                        st.siapS = true;
                        activateOperation(st, OP_KOMPLEMEN, vcDual1, vcDual2);
                        st.statusMsg = "Komplemen dihitung. S ditambahkan ke data saat ini.";
                        st.statusColor = COL_OK;
                    }
                }
            }
        }

        // Pesan status & Data Saat Ini di bagian bawah panel kiri
        int statusY = st.showSInput ? 608 : 494;
        vector<string> statusLines = wrapTextLines(st.statusMsg, 304, 13);
        for (size_t i = 0; i < statusLines.size() && i < 2; i++) {
            drawUiText(statusLines[i].c_str(), 28, statusY + (int)i * 16, 13, st.statusColor);
        }

        int dataY = st.showSInput ? 648 : 540;
        if (st.siapAB) {
            DrawLine(28, dataY - 8, 332, dataY - 8, COL_BORDER);
            drawUiText("Data saat ini:", 28, dataY, 14, COL_HEADER);
            BeginScissorMode(26, dataY + 18, 308, 72);
            string sA = "A = " + tulisRingkas(st.A) + "  (|A|=" + angka((int)st.A.size()) + ")";
            string sB = "B = " + tulisRingkas(st.B) + "  (|B|=" + angka((int)st.B.size()) + ")";
            drawUiText(sA.c_str(), 28, dataY + 20, 13, COL_RING_A);
            drawUiText(sB.c_str(), 28, dataY + 38, 13, COL_RING_B);
            if (st.siapS) {
                string sS = "S = " + tulisRingkas(st.S) + "  (|S|=" + angka((int)st.S.size()) + ")";
                drawUiText(sS.c_str(), 28, dataY + 56, 13, COL_TEXT);
            }
            EndScissorMode();
        }

        // ------------------ PANEL KANAN ATAS (VISUAL) ------------------
        DrawRectangleRounded(panelVis, 0.02f, 8, COL_PANEL);
        DrawRectangleRoundedLinesEx(panelVis, 0.02f, 8, 1.0f, COL_BORDER);

        int vx = (int)panelVis.x + 20;
        int vy = (int)panelVis.y + 16;
        int visInnerW = (int)panelVis.width - 40;
        int singleX = vx + max(0, (visInnerW - vcSingle.width) / 2);
        int dualGap = max(16, (visInnerW - 2 * vcDual1.width) / 3);
        int dualX1 = vx + dualGap;
        int dualX2 = vx + dualGap * 2 + vcDual1.width;

        if (st.op == OP_NONE) {
            drawUiText("Visualisasi Diagram", vx, vy, 18, COL_HEADER);
            drawUiText("Isi himpunan A & B di sebelah kiri, lalu pilih operasi untuk melihat Diagram Venn / Tabel.",
                       vx, vy + 130, 15, COL_MUTED);
        } else if (st.op == OP_IRISAN) {
            drawVennPanel(vcSingle, singleX, vy, "Diagram Venn: Irisan (A irisan B)",
                          st.A, st.B, st.S, false, false, true, false, false);
        } else if (st.op == OP_GABUNGAN) {
            drawVennPanel(vcSingle, singleX, vy, "Diagram Venn: Gabungan (A gabungan B)",
                          st.A, st.B, st.S, false, true, true, true, false);
        } else if (st.op == OP_BEDA_SETANGKUP) {
            drawVennPanel(vcSingle, singleX, vy, "Diagram Venn: Beda Setangkup (A (+) B)",
                          st.A, st.B, st.S, false, true, false, true, false);
        } else if (st.op == OP_SELISIH) {
            drawVennPanel(vcDual1, dualX1, vy, "Diagram Venn: A - B",
                          st.A, st.B, st.S, false, true, false, false, false);
            drawVennPanel(vcDual2, dualX2, vy, "Diagram Venn: B - A",
                          st.A, st.B, st.S, false, false, false, true, false);
        } else if (st.op == OP_KOMPLEMEN) {
            drawVennPanel(vcDual1, dualX1, vy, "Diagram Venn: Komplemen A^c",
                          st.A, st.B, st.S, true, false, false, true, true);
            drawVennPanel(vcDual2, dualX2, vy, "Diagram Venn: Komplemen B^c",
                          st.A, st.B, st.S, true, true, false, false, true);
        } else if (st.op == OP_KARTESIAN) {
            if (drawButton({ (float)(vx + visInnerW - 210), (float)(vy - 2), 100, 26 }, "A x B",
                           rgba(226, 232, 240), rgba(203, 213, 225),
                           st.subTab == 0 ? WHITE : COL_TEXT, st.subTab == 0)) {
                st.subTab = 0;
            }
            if (drawButton({ (float)(vx + visInnerW - 100), (float)(vy - 2), 100, 26 }, "B x A",
                        rgba(226, 232, 240), rgba(203, 213, 225),
                        st.subTab == 1 ? WHITE : COL_TEXT, st.subTab == 1)) {
                st.subTab = 1;
            }
            if (st.subTab == 0) {
                drawKartesianTable(vx, vy, visInnerW, (int)panelVis.height - 28,
                                st.A, st.B, "A", "B");
            } else {
                drawKartesianTable(vx, vy, visInnerW, (int)panelVis.height - 28,
                                st.B, st.A, "B", "A");
            }
        }

        // ------------------ PANEL KANAN BAWAH (LANGKAH) ----------------
        DrawRectangleRounded(panelSteps, 0.02f, 8, COL_PANEL);
        DrawRectangleRoundedLinesEx(panelSteps, 0.02f, 8, 1.0f, COL_BORDER);

        int sx = (int)panelSteps.x + 20;
        int sy = (int)panelSteps.y + 14;
        drawUiText("Penyelesaian & Pengecekan", sx, sy, 17, COL_HEADER);
        drawUiText("(Scroll mouse jika teks panjang)", (int)(panelSteps.x + panelSteps.width - 215), sy + 2, 12, COL_MUTED);
        DrawLine(sx, sy + 26, (int)(panelSteps.x + panelSteps.width - 20), sy + 26, COL_BORDER);

        int clipY = sy + 34;
        int clipH = (int)panelSteps.height - 54;
        int maxTextW = (int)panelSteps.width - 44;

        vector<string> renderedLines;
        for (size_t i = 0; i < st.steps.size(); i++) {
            vector<string> wrapped = wrapTextLines(st.steps[i], maxTextW, 14);
            for (size_t k = 0; k < wrapped.size(); k++) {
                renderedLines.push_back(wrapped[k]);
            }
        }

        int totalContentH = (int)renderedLines.size() * 20;
        float maxScroll = (float)max(0, totalContentH - clipH);
        if (st.stepsScroll > maxScroll) st.stepsScroll = maxScroll;

        BeginScissorMode(sx, clipY, maxTextW, clipH);
        for (size_t i = 0; i < renderedLines.size(); i++) {
            int ly = clipY + (int)i * 20 - (int)st.stepsScroll;
            if (ly + 16 >= clipY && ly <= clipY + clipH) {
                drawUiText(renderedLines[i].c_str(), sx, ly, 14, COL_TEXT);
            }
        }
        EndScissorMode();

        drawTutorialPopup(st, winW, winH);

        EndDrawing();
    }

    if (gFontLoaded) UnloadFont(gFont);
    unloadVennCache(vcSingle);
    unloadVennCache(vcDual1);
    unloadVennCache(vcDual2);
    CloseWindow();
    return 0;
}
