#include "MainWindow.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    if (!MainWindow::RegisterClass(instance)) {
        return 1;
    }

    MainWindow mainWindow(instance);
    if (!mainWindow.Create(showCommand)) {
        return 1;
    }

    return MainWindow::RunMessageLoop();
}
