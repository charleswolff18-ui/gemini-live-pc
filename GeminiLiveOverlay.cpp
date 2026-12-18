#include <windows.h>
#include <gdiplus.h>
#include <cmath>
#include <thread>
#include <atomic>
#include <string>

// Headers Windows Runtime pour la reconnaissance vocale native (Windows 10/11)
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.SpeechRecognition.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "windowsapp.lib")

using namespace Gdiplus;
using namespace winrt;
using namespace Windows::Media::SpeechRecognition;

// --- CONFIGURATION ---
#define HOTKEY_ID 1
#define TIMER_ANIMATION 101
#define BUBBLE_WIDTH 160
#define BUBBLE_HEIGHT 60

// --- VARIABLES GLOBALES ---
HWND g_hwnd = nullptr;
std::atomic<bool> g_isActive(false);
float g_animPhase = 0.0f;

// --- DÉCLENCHEMENT DE GEMINI LIVE ---
void TriggerGeminiLive() {
    if (g_isActive) return;
    g_isActive = true;

    // Affiche la bulle en bas de l'écran
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    SetTimer(g_hwnd, TIMER_ANIMATION, 16, nullptr); // ~60 FPS

    // Ouvre Gemini dans le navigateur par défaut (remplaçable par une app PWA ou une API)
    ShellExecuteW(nullptr, L"open", L"https://google.com", nullptr, nullptr, SW_SHOWNORMAL);

    // Masque la bulle automatiquement après 6 secondes (simulation d'écoute)
    std::thread([]() {
        std::this_thread::sleep_for(std::chrono::seconds(6));
        g_isActive = false;
        KillTimer(g_hwnd, TIMER_ANIMATION);
        ShowWindow(g_hwnd, SW_HIDE);
    }).detach();
}

// --- ÉCOUTE VOCALE ("OK GOOGLE") EN ARRIÈRE-PLAN ---
void StartVoiceWakeWordListener() {
    std::thread([]() {
        winrt::init_apartment();
        try {
            SpeechRecognizer recognizer;
            
            // Ajout du mot-clé cible
            auto listConstraint = SpeechRecognitionListConstraint({ L"Ok Google", L"Hey Gemini" });
            recognizer.Constraints().Append(listConstraint);
            recognizer.CompileConstraintsAsync().get();

            // Boucle d'écoute continue
            while (true) {
                auto result = recognizer.RecognizeAsync().get();
                if (result.Status() == SpeechRecognitionResultStatus::Success) {
                    if (result.Confidence() != SpeechRecognitionConfidence::Rejected) {
                        PostMessage(g_hwnd, WM_APP + 1, 0, 0);
                    }
                }
            }
        } catch (...) {
            // Gère l'absence de micro ou de pack de langue vocale Windows
        }
    }).detach();
}

// --- RENDU GRAPHIQUE DE LA BULLE ---
void DrawBubble(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);

    // Double buffering pour éviter le scintillement
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, BUBBLE_WIDTH, BUBBLE_HEIGHT);
    SelectObject(memDC, memBitmap);

    Graphics graphics(memDC);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);

    // Fond transparent (couleur clé Magenta)
    SolidBrush transBrush(Color(255, 255, 0, 255));
    graphics.FillRectangle(&transBrush, 0, 0, BUBBLE_WIDTH, BUBBLE_HEIGHT);

    // Dessin de la pilule sombre (fond de la bulle)
    GraphicsPath path;
    int radius = BUBBLE_HEIGHT - 10;
    int x = 5, y = 5, w = BUBBLE_WIDTH - 10, h = BUBBLE_HEIGHT - 10;
    path.AddArc(x, y, radius, radius, 90, 180);
    path.AddArc(x + w - radius, y, radius, radius, 270, 180);
    path.CloseFigure();

    SolidBrush pillBrush(Color(240, 25, 25, 30)); // Gris très foncé
    graphics.FillPath(&pillBrush, &path);

    // Dessin des 4 petits points animés (couleurs style Gemini/Google)
    Color dotColors[4] = {
        Color(255, 66, 133, 244),  // Bleu
        Color(255, 155, 114, 203), // Violet
        Color(255, 217, 101, 112), // Rose/Corail
        Color(255, 75, 181, 162)   // Cyan
    };

    int startX = (BUBBLE_WIDTH - (4 * 24)) / 2 + 6;
    for (int i = 0; i < 4; ++i) {
        float offset = std::sin(g_animPhase + i * 0.8f) * 6.0f;
        SolidBrush dotBrush(dotColors[i]);
        graphics.FillEllipse(&dotBrush, (REAL)(startX + i * 24), (REAL)(BUBBLE_HEIGHT / 2 - 5 + offset), 10.0f, 10.0f);
    }

    BitBlt(hdc, 0, 0, BUBBLE_WIDTH, BUBBLE_HEIGHT, memDC, 0, 0, SRCCOPY);

    DeleteObject(memBitmap);
    DeleteDC(memDC);
    EndPaint(hwnd, &ps);
}

// --- GESTIONNAIRE DE FENÊTRE WINDOWS ---
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_HOTKEY:
            if (wParam == HOTKEY_ID) TriggerGeminiLive();
            return 0;

        case WM_APP + 1: // Message envoyé par le thread vocal
            TriggerGeminiLive();
            return 0;

        case WM_TIMER:
            if (wParam == TIMER_ANIMATION) {
                g_animPhase += 0.15f;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;

        case WM_PAINT:
            DrawBubble(hwnd);
            return 0;

        case WM_DESTROY:
            UnregisterHotKey(hwnd, HOTKEY_ID);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// --- POINT D'ENTRÉE ---
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    // Initialisation GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    // Enregistrement de la classe de fenêtre
    const wchar_t CLASS_NAME[] = L"GeminiBubbleClass";
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    RegisterClassW(&wc);

    // Calcul de la position (centré en bas de l'écran)
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX = (screenW - BUBBLE_WIDTH) / 2;
    int posY = screenH - BUBBLE_HEIGHT - 60; // Juste au-dessus de la barre des tâches

    // Création de la fenêtre flottante sans bordure
    g_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED,
        CLASS_NAME, L"Gemini Overlay",
        WS_POPUP,
        posX, posY, BUBBLE_WIDTH, BUBBLE_HEIGHT,
        nullptr, nullptr, hInstance, nullptr
    );

    // Rend le fond magenta transparent
    SetLayeredWindowAttributes(g_hwnd, RGB(255, 0, 255), 0, LWA_COLORKEY);

    // Enregistre le raccourci global : CTRL + ESPACE
    RegisterHotKey(g_hwnd, HOTKEY_ID, MOD_CONTROL, VK_SPACE);

    // Lance l'écoute vocale
    StartVoiceWakeWordListener();

    // Boucle d'événements
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    GdiplusShutdown(gdiplusToken);
    return 0;
}
