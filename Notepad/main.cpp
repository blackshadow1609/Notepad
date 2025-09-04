#include <Windows.h>
#include <commdlg.h>
#include <string>

HINSTANCE hInst;
HWND hEdit;
std::wstring currentFile;

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    PSTR szCmdLine, int iCmdShow)
{
    hInst = hInstance;

    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"NotepadClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    HWND hwnd = CreateWindow(L"NotepadClass", L"Блокнот - C++",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        800, 600, NULL, NULL, hInstance, NULL);

    ShowWindow(hwnd, iCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return msg.wParam;
}

void CreateMenu(HWND hwnd)
{
    HMENU hMenu = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();

    AppendMenu(hFileMenu, MF_STRING, 1, L"Создать");
    AppendMenu(hFileMenu, MF_STRING, 2, L"Открыть");
    AppendMenu(hFileMenu, MF_STRING, 3, L"Сохранить");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, 4, L"Выход");

    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, L"Файл");
    SetMenu(hwnd, hMenu);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message,
    WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        CreateMenu(hwnd);
        hEdit = CreateWindow(L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
            ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
            0, 0, 0, 0, hwnd, NULL, hInst, NULL);
        break;

    case WM_SIZE:
        MoveWindow(hEdit, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case 1: 
            SetWindowText(hEdit, L"");
            currentFile.clear();
            SetWindowText(hwnd, L"Блокнот - C++");
            break;

        case 2: 
        {
            OPENFILENAME ofn;
            wchar_t szFile[260] = { 0 };

            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = L"Текстовые файлы (*.txt)\0*.txt\0Все файлы\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

            if (GetOpenFileName(&ofn))
            {
                HANDLE hFile = CreateFile(ofn.lpstrFile, GENERIC_READ,
                    0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

                if (hFile != INVALID_HANDLE_VALUE)
                {
                    DWORD dwSize = GetFileSize(hFile, NULL);
                    char* buffer = new char[dwSize + 1];
                    DWORD dwRead;

                    ReadFile(hFile, buffer, dwSize, &dwRead, NULL);
                    buffer[dwSize] = '\0';

                    int wideSize = MultiByteToWideChar(CP_UTF8, 0,
                        buffer, -1, NULL, 0);
                    wchar_t* wideBuffer = new wchar_t[wideSize];

                    MultiByteToWideChar(CP_UTF8, 0, buffer, -1,
                        wideBuffer, wideSize);

                    SetWindowText(hEdit, wideBuffer);

                    delete[] buffer;
                    delete[] wideBuffer;
                    CloseHandle(hFile);

                    currentFile = ofn.lpstrFile;
                    SetWindowText(hwnd, (L"Блокнот - " + currentFile).c_str());
                }
            }
        }
        break;

        case 3: 
        {
            OPENFILENAME ofn;
            wchar_t szFile[260] = { 0 };

            if (!currentFile.empty())
                wcscpy_s(szFile, currentFile.c_str());

            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = L"Текстовые файлы (*.txt)\0*.txt\0Все файлы\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.Flags = OFN_OVERWRITEPROMPT;

            if (GetSaveFileName(&ofn))
            {
                int len = GetWindowTextLength(hEdit);
                wchar_t* buffer = new wchar_t[len + 1];
                GetWindowText(hEdit, buffer, len + 1);

                int multiSize = WideCharToMultiByte(CP_UTF8, 0,
                    buffer, -1, NULL, 0, NULL, NULL);
                char* multiBuffer = new char[multiSize];

                WideCharToMultiByte(CP_UTF8, 0, buffer, -1,
                    multiBuffer, multiSize, NULL, NULL);

                HANDLE hFile = CreateFile(ofn.lpstrFile, GENERIC_WRITE,
                    0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

                if (hFile != INVALID_HANDLE_VALUE)
                {
                    DWORD dwWritten;
                    WriteFile(hFile, multiBuffer, multiSize - 1, &dwWritten, NULL);
                    CloseHandle(hFile);

                    currentFile = ofn.lpstrFile;
                    SetWindowText(hwnd, (L"Блокнот - " + currentFile).c_str());
                }

                delete[] buffer;
                delete[] multiBuffer;
            }
        }
        break;

        case 4: 
            PostQuitMessage(0);
            break;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, message, wParam, lParam);
    }

    return 0;
}