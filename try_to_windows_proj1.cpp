#include <windows.h>
#include <commdlg.h>
#include <string>
#include <fstream>
#include <vector>

// 命令ID定义
#define ID_FILE_NEW 101
#define ID_FILE_OPEN 102
#define ID_FILE_SAVE 103
#define ID_FILE_SAVEAS 104
#define ID_APP_EXIT 105
#define ID_EDIT_UNDO 201
#define ID_EDIT_CUT 202
#define ID_EDIT_COPY 203
#define ID_EDIT_PASTE 204
#define IDC_MAIN_EDIT 1001

// 全局变量
HWND g_hEditControl;
std::wstring g_currentFilePath;
OPENFILENAME g_ofn;
HINSTANCE g_hInstance;

// 函数声明
void DoFileNew();
void DoFileOpen();
void DoFileSave();
void DoFileSaveAs();
BOOL DoSaveAs();
void LoadFile(const std::wstring& path);
void SaveFile(const std::wstring& path);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CreateMainMenu(HWND hWnd);

// 应用程序入口点
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    g_hInstance = hInstance;

    // 注册窗口类
    WNDCLASSEX wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = L"SimpleNotepadClass";
    wcex.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wcex))
    {
        MessageBox(NULL, L"Window Registration Failed!", L"Error!", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    // 创建窗口
    HWND hWnd = CreateWindowEx(
        0,
        L"SimpleNotepadClass",
        L"Simple Notepad",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        NULL, NULL, hInstance, NULL);

    if (hWnd == NULL)
    {
        MessageBox(NULL, L"Window Creation Failed!", L"Error!", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // 消息循环
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

// 窗口过程
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        // 创建菜单
        CreateMainMenu(hWnd);

        // 创建编辑控件
        g_hEditControl = CreateWindowEx(
            WS_EX_CLIENTEDGE,
            L"EDIT",
            L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
            0, 0, 0, 0,
            hWnd,
            (HMENU)IDC_MAIN_EDIT,
            g_hInstance,
            NULL);

        // 设置字体
        HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Consolas");
        if (hFont)
        {
            SendMessage(g_hEditControl, WM_SETFONT, (WPARAM)hFont, TRUE);
        }

        // 初始化文件对话框结构
        ZeroMemory(&g_ofn, sizeof(g_ofn));
        g_ofn.lStructSize = sizeof(g_ofn);
        g_ofn.hwndOwner = hWnd;
        g_ofn.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
        g_ofn.lpstrFile = new WCHAR[MAX_PATH];
        g_ofn.lpstrFile[0] = L'\0';
        g_ofn.nMaxFile = MAX_PATH;
        g_ofn.lpstrDefExt = L"txt";
        g_ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;

        break;
    }
    case WM_SIZE:
    {
        // 调整编辑控件大小以适应窗口
        if (g_hEditControl != NULL)
        {
            RECT rcClient;
            GetClientRect(hWnd, &rcClient);
            SetWindowPos(g_hEditControl, NULL, 0, 0, rcClient.right, rcClient.bottom, SWP_NOZORDER);
        }
        break;
    }
    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        // 处理菜单项选择
        switch (wmId)
        {
        case ID_FILE_NEW:
            DoFileNew();
            break;
        case ID_FILE_OPEN:
            DoFileOpen();
            break;
        case ID_FILE_SAVE:
            DoFileSave();
            break;
        case ID_FILE_SAVEAS:
            DoFileSaveAs();
            break;
        case ID_APP_EXIT:
            DestroyWindow(hWnd);
            break;
        case ID_EDIT_UNDO:
            SendMessage(g_hEditControl, WM_UNDO, 0, 0);
            break;
        case ID_EDIT_CUT:
            SendMessage(g_hEditControl, WM_CUT, 0, 0);
            break;
        case ID_EDIT_COPY:
            SendMessage(g_hEditControl, WM_COPY, 0, 0);
            break;
        case ID_EDIT_PASTE:
            SendMessage(g_hEditControl, WM_PASTE, 0, 0);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
        break;
    }
    case WM_DESTROY:
        delete[] g_ofn.lpstrFile; // 清理内存
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// 创建主菜单
void CreateMainMenu(HWND hWnd)
{
    HMENU hMenu = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    HMENU hEditMenu = CreatePopupMenu();

    // 文件菜单
    AppendMenu(hFileMenu, MF_STRING, ID_FILE_NEW, L"&New");
    AppendMenu(hFileMenu, MF_STRING, ID_FILE_OPEN, L"&Open");
    AppendMenu(hFileMenu, MF_STRING, ID_FILE_SAVE, L"&Save");
    AppendMenu(hFileMenu, MF_STRING, ID_FILE_SAVEAS, L"Save &As");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, ID_APP_EXIT, L"E&xit");

    // 编辑菜单
    AppendMenu(hEditMenu, MF_STRING, ID_EDIT_UNDO, L"&Undo");
    AppendMenu(hEditMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hEditMenu, MF_STRING, ID_EDIT_CUT, L"Cu&t");
    AppendMenu(hEditMenu, MF_STRING, ID_EDIT_COPY, L"&Copy");
    AppendMenu(hEditMenu, MF_STRING, ID_EDIT_PASTE, L"&Paste");

    // 主菜单
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, L"&File");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, L"&Edit");

    SetMenu(hWnd, hMenu);
}

// 文件操作函数
void DoFileNew()
{
    g_currentFilePath.clear();
    SetWindowText(g_hEditControl, L"");
    // 在实际应用中，这里应该添加检查是否保存当前文件的逻辑
}

void DoFileOpen()
{
    g_ofn.Flags &= ~OFN_OVERWRITEPROMPT;
    g_ofn.Flags |= OFN_FILEMUSTEXIST;

    if (GetOpenFileName(&g_ofn) == TRUE)
    {
        g_currentFilePath = g_ofn.lpstrFile;
        LoadFile(g_currentFilePath);
    }
}

void DoFileSave()
{
    if (g_currentFilePath.empty())
    {
        DoFileSaveAs();
    }
    else
    {
        SaveFile(g_currentFilePath);
    }
}

void DoFileSaveAs()
{
    if (DoSaveAs())
    {
        SaveFile(g_currentFilePath);
    }
}

BOOL DoSaveAs()
{
    g_ofn.Flags |= OFN_OVERWRITEPROMPT;
    g_ofn.Flags &= ~OFN_FILEMUSTEXIST;

    if (GetSaveFileName(&g_ofn) == TRUE)
    {
        g_currentFilePath = g_ofn.lpstrFile;
        return TRUE;
    }
    return FALSE;
}

void LoadFile(const std::wstring& path)
{
    std::ifstream file(path, std::ios::binary);
    if (file.is_open())
    {
        file.seekg(0, std::ios::end);
        size_t size = file.tellg();
        file.seekg(0, std::ios::beg);

        // 使用char缓冲区读取文件
        std::vector<char> buffer(size + 1);
        file.read(buffer.data(), size);
        buffer[size] = '\0';
        file.close();

        // 将多字节字符转换为宽字符
        int wideSize = MultiByteToWideChar(CP_ACP, 0, buffer.data(), -1, nullptr, 0);
        std::vector<wchar_t> wideBuffer(wideSize);
        MultiByteToWideChar(CP_ACP, 0, buffer.data(), -1, wideBuffer.data(), wideSize);

        SetWindowText(g_hEditControl, wideBuffer.data());
    }
    else
    {
        MessageBox(NULL, L"Failed to open file", L"Error", MB_ICONERROR | MB_OK);
    }
}

void SaveFile(const std::wstring& path)
{
    int textLength = GetWindowTextLength(g_hEditControl);
    std::vector<wchar_t> buffer(textLength + 1);
    GetWindowText(g_hEditControl, buffer.data(), textLength + 1);

    // 将宽字符转换为多字节字符以便输出
    int mbSize = WideCharToMultiByte(CP_ACP, 0, buffer.data(), -1, nullptr, 0, nullptr, nullptr);
    std::vector<char> mbBuffer(mbSize);
    WideCharToMultiByte(CP_ACP, 0, buffer.data(), -1, mbBuffer.data(), mbSize, nullptr, nullptr);

    std::ofstream file(path, std::ios::binary);
    if (file.is_open())
    {
        file.write(mbBuffer.data(), mbSize - 1); // -1 以避免写入终止空字符
        file.close();
    }
    else
    {
        MessageBox(NULL, L"Failed to save file", L"Error", MB_ICONERROR | MB_OK);
    }
}
