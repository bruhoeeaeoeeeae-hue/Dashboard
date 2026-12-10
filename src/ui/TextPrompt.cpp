#include "ui/TextPrompt.h"

#include <vector>

namespace {

constexpr wchar_t kWindowClass[] = L"DashboardTextPrompt";
constexpr int kEditId = 401;

struct PromptState {
    HWND window = nullptr;
    HWND edit = nullptr;
    bool accepted = false;
    std::wstring text;
    WNDPROC editProc = nullptr;
};

PromptState* StateOf(HWND window)
{
    return reinterpret_cast<PromptState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

LRESULT CALLBACK EditProc(HWND edit, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND parent = GetParent(edit);
    PromptState* state = StateOf(parent);

    if (message == WM_KEYDOWN) {
        if (wParam == VK_RETURN) {
            SendMessageW(parent, WM_COMMAND, IDOK, 0);
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            SendMessageW(parent, WM_COMMAND, IDCANCEL, 0);
            return 0;
        }
    }

    WNDPROC previous = (state != nullptr && state->editProc != nullptr) ? state->editProc : DefWindowProcW;
    return CallWindowProcW(previous, edit, message, wParam, lParam);
}

LRESULT CALLBACK PromptProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    PromptState* state = StateOf(window);

    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        state = static_cast<PromptState*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        state->window = window;
    }

    if (state == nullptr) {
        return DefWindowProcW(window, message, wParam, lParam);
    }

    switch (message) {
    case WM_CREATE:
        state->edit = CreateWindowExW(
            WS_EX_CLIENTEDGE,
            L"EDIT",
            state->text.c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            0,
            0,
            0,
            0,
            window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditId)),
            nullptr,
            nullptr);

        CreateWindowExW(
            0,
            L"BUTTON",
            L"OK",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            0,
            0,
            0,
            0,
            window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDOK)),
            nullptr,
            nullptr);

        CreateWindowExW(
            0,
            L"BUTTON",
            L"Cancel",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            0,
            0,
            0,
            0,
            window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDCANCEL)),
            nullptr,
            nullptr);

        if (state->edit != nullptr) {
            SendMessageW(state->edit, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
            state->editProc = reinterpret_cast<WNDPROC>(
                SetWindowLongPtrW(state->edit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&EditProc)));
        }
        return 0;

    case WM_SIZE: {
        RECT client{};
        GetClientRect(window, &client);
        const int width = client.right;

        MoveWindow(state->edit, 16, 16, width - 32, 26, TRUE);
        MoveWindow(GetDlgItem(window, IDOK), width - 196, 56, 80, 28, TRUE);
        MoveWindow(GetDlgItem(window, IDCANCEL), width - 104, 56, 88, 28, TRUE);
        return 0;
    }

    case WM_COMMAND: {
        const int id = LOWORD(wParam);

        if (id == IDOK) {
            const int length = GetWindowTextLengthW(state->edit);
            std::vector<wchar_t> buffer(static_cast<std::size_t>(length) + 1, L'\0');
            GetWindowTextW(state->edit, buffer.data(), length + 1);
            state->text = buffer.data();
            state->accepted = true;
            DestroyWindow(window);
        } else if (id == IDCANCEL) {
            DestroyWindow(window);
        }
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(window);
        return 0;

    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

} // namespace

std::optional<std::wstring> TextPrompt::Show(
    HWND owner,
    HINSTANCE instance,
    const std::wstring& title,
    const std::wstring& initial)
{
    PromptState state;
    state.text = initial;

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = &PromptProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = kWindowClass;

    if (RegisterClassExW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return std::nullopt;
    }

    RECT ownerRect{0, 0, 800, 600};
    if (owner != nullptr) {
        GetWindowRect(owner, &ownerRect);
    }

    const int width = 380;
    const int height = 140;
    const int x = ownerRect.left + ((ownerRect.right - ownerRect.left) - width) / 2;
    const int y = ownerRect.top + ((ownerRect.bottom - ownerRect.top) - height) / 2;

    if (CreateWindowExW(
            WS_EX_DLGMODALFRAME,
            kWindowClass,
            title.c_str(),
            WS_POPUP | WS_CAPTION | WS_SYSMENU,
            x,
            y,
            width,
            height,
            owner,
            nullptr,
            instance,
            &state) == nullptr) {
        return std::nullopt;
    }

    if (owner != nullptr) {
        EnableWindow(owner, FALSE);
    }

    ShowWindow(state.window, SW_SHOW);
    SetForegroundWindow(state.window);

    if (state.edit != nullptr) {
        SetFocus(state.edit);
        SendMessageW(state.edit, EM_SETSEL, 0, -1);
    }

    MSG message{};
    while (IsWindow(state.window) && GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    if (owner != nullptr) {
        EnableWindow(owner, TRUE);
        SetActiveWindow(owner);
    }

    if (!state.accepted) {
        return std::nullopt;
    }

    return state.text;
}
