#include <windows.h>
#include <shellapi.h>
#include <d3d11.h>
#include <tchar.h>
#include <string>
#include <thread>
#include <atomic>
#include <filesystem>

#include "../imgui/imgui.h"
#include "../imgui/imgui_impl_win32.h"
#include "../imgui/imgui_impl_dx11.h"
#include "Pipeline.hpp"

// Глобальные объекты DirectX 11
static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;

// Состояние приложения
static std::string g_inputPath = "";
static std::string g_statusText = "Перетащи видео (.mp4) прямо в это окно";
static std::atomic<bool> g_isProcessing{false};
static int g_fpsIndex = 1;       // 0 = 60, 1 = 120, 2 = 240
static int g_presetIndex = 0;    // 0 = TikTokOptimal, 1 = MaxQuality
static bool g_upscale4K = true;

// Конвертация путей из Windows UTF-16 в UTF-8
std::string WideToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string res(size - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &res[0], size, nullptr, nullptr);
    return res;
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain,
        &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext) != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_DROPFILES: {
        if (!g_isProcessing) {
            HDROP hDrop = (HDROP)wParam;
            wchar_t filePath[MAX_PATH];
            if (DragQueryFileW(hDrop, 0, filePath, MAX_PATH)) {
                g_inputPath = WideToUtf8(filePath);
                g_statusText = "Файл загружен и готов к обработке!";
            }
            DragFinish(hDrop);
        }
        return 0;
    }
    case WM_SIZE:
        if (g_pd3dDevice != nullptr && wParam != SIZE_MINIMIZED) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void SetupModernStyle() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.FrameRounding = 8.0f;
    style.GrabRounding = 8.0f;
    style.FramePadding = ImVec2(12, 8);
    style.ItemSpacing = ImVec2(12, 12);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg]       = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
    colors[ImGuiCol_FrameBg]        = ImVec4(0.15f, 0.15f, 0.19f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.20f, 0.26f, 1.00f);
    colors[ImGuiCol_Button]         = ImVec4(0.95f, 0.18f, 0.38f, 1.00f); // Акцентный TikTok-розовый/красный
    colors[ImGuiCol_ButtonHovered]  = ImVec4(1.00f, 0.28f, 0.46f, 1.00f);
    colors[ImGuiCol_ButtonActive]   = ImVec4(0.80f, 0.12f, 0.30f, 1.00f);
    colors[ImGuiCol_CheckMark]      = ImVec4(0.00f, 0.90f, 0.85f, 1.00f); // Неоново-бирюзовый акцент
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInstance, nullptr, nullptr, nullptr, nullptr, L"TikTokEnhancerWnd", nullptr };
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"TikTok Enhancer AI — 4K & 240 FPS",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        200, 200, 540, 420, nullptr, nullptr, wc.hInstance, nullptr);

    DragAcceptFiles(hwnd, TRUE); // Включаем Drag & Drop файлов

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 19.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());

    SetupModernStyle();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    const int fpsValues[] = { 60, 120, 240 };
    const char* fpsLabels[] = { "60 FPS", "120 FPS (Рекомендуется)", "240 FPS (Ультра плавность)" };
    const char* presetLabels[] = { "Под TikTok (10 Мбит/с, без пережатия)", "Максимум (25 Мбит/с Master)" };

    MSG msg{};
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Main", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

        ImGui::TextColored(ImVec4(0.0f, 0.92f, 0.88f, 1.0f), "TIKTOK ENHANCER AI");
        ImGui::SameLine();
        ImGui::TextDisabled("v1.0  |  Real-ESRGAN + RIFE GPU");
        ImGui::Separator();

        // Блок Drag & Drop
        ImGui::BeginDisabled(g_isProcessing);
        std::string fileName = g_inputPath.empty()
            ? "[ Перетащи сюда видеофайл (.mp4 / .mov) ]"
            : "Файл: " + std::filesystem::path(g_inputPath).filename().string();

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.12f, 0.16f, 1.0f));
        ImGui::BeginChild("DropZone", ImVec2(-1, 65), true);
        ImGui::SetCursorPosY(20);
        ImGui::TextWrapped("%s", fileName.c_str());
        ImGui::EndChild();
        ImGui::PopStyleColor();

        // Настройки
        ImGui::Combo("Целевой FPS", &g_fpsIndex, fpsLabels, 3);
        ImGui::Combo("Пресет качества", &g_presetIndex, presetLabels, 2);
        ImGui::Checkbox("AI Апскейл 4K (Real-ESRGAN AnimeVideoV3)", &g_upscale4K);
        ImGui::EndDisabled();

        ImGui::Spacing();

        // Кнопка запуска
        bool canStart = !g_inputPath.empty() && !g_isProcessing;
        ImGui::BeginDisabled(!canStart);
        if (ImGui::Button(g_isProcessing ? "ИДЕТ НЕЙРО-ОБРАБОТКА..." : "УЛУЧШИТЬ ВИДЕО", ImVec2(-1, 48))) {
            g_isProcessing = true;
            g_statusText = "Рендер запущен... Не закрывай окно (GPU работает на 100%)";

            std::string inFile = g_inputPath;
            std::filesystem::path p(inFile);
            std::string outFile = (p.parent_path() / (p.stem().string() + "_enhanced.mp4")).string();
            int targetFps = fpsValues[g_fpsIndex];
            bool doUpscale = g_upscale4K;
            ExportPreset preset = (g_presetIndex == 0) ? ExportPreset::TikTokOptimal : ExportPreset::MaxQuality;

            std::thread([inFile, outFile, targetFps, doUpscale, preset]() {
                VideoPipeline pipeline;
                bool ok = pipeline.process(inFile, outFile, targetFps, doUpscale, preset);
                g_statusText = ok
                    ? "ГОТОВО! Сохранено как: " + std::filesystem::path(outFile).filename().string()
                    : "ОШИБКА при обработке! Проверь исходник или папку bin/";
                g_isProcessing = false;
            }).detach();
        }
        ImGui::EndDisabled();

        ImGui::Spacing();
        ImGui::TextColored(g_isProcessing ? ImVec4(1.0f, 0.8f, 0.2f, 1.0f) : ImVec4(0.7f, 0.9f, 0.7f, 1.0f),
            "%s", g_statusText.c_str());

        ImGui::End();

        ImGui::Render();
        const float clear_color[4] = { 0.08f, 0.08f, 0.10f, 1.00f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}
