#include <windows.h>
#include <objbase.h>

#include "ui/MainWindow.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
        return 1;
    }

    int result = 1;
    if (MainWindow::RegisterClass(instance)) {
        MainWindow mainWindow(instance);
        if (mainWindow.Create(showCommand)) {
            result = MainWindow::RunMessageLoop();
        }
    }

    CoUninitialize();
    return result;
}
