#include <Windows.h>
#include <iostream>
#include <array>
#include <filesystem>

std::filesystem::path workingDir;
std::filesystem::path geodeDir;
std::filesystem::path updatesDir;
std::filesystem::path resourcesDir;

constexpr static auto MAX_PATH_CHARS = 32768u;
constexpr wchar_t VCREDIST_LINK[] = L"https://aka.ms/vc14/vc_redist.x64.exe";

void showError(std::wstring const& error) {
    MessageBoxW(nullptr, error.c_str(), L"Error Loading Geode", MB_ICONERROR);
}

std::wstring utf8ToWide(std::string const& str) {
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    std::wstring wstr(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], size);
    return wstr;
}

void showError(std::wstring error, std::error_code ec) {
    error += L" - " + utf8ToWide(ec.message());
    MessageBoxW(nullptr, error.c_str(), L"Error Loading Geode", MB_ICONERROR);
}

bool waitForFile(std::filesystem::path const& path) {
    if (!path.has_filename())
        return false;

    int delay = 10;
    int maxDelayAttempts = 20;
    HANDLE hFile;
    while ((hFile = CreateFileW(path.c_str(), FILE_GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL)) == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_SHARING_VIOLATION) {
            Sleep(delay);
            // the delay would raise and go up to about 1 second, after which it will start a 20 second countdown
            if (delay < 1024) {
                delay *= 2;
            } else {
                maxDelayAttempts--;
                // delay too long, failed too many times, just give up now
                if (maxDelayAttempts == 0) {
                    hFile = NULL;
                    break;
                }
            }
        } else {
            break;
        }
    }
    if (hFile) {
        CloseHandle(hFile);
    } else {
        auto filename = path.filename();
        showError(L"Unable to update Geode: " + filename.native() + L" is open by another process.\n\nTry opening Geometry Dash once again or restart your PC if this issue persists.");
        return false;
    }
    return true;
}

bool updateFile(std::string const& name) {
    std::error_code error;
    if (!std::filesystem::exists(updatesDir / name, error) || error)
        return true;
    if (!waitForFile(workingDir / name))
        return false;

    std::filesystem::rename(updatesDir / name, workingDir / name, error);
    if (error) {
        showError(L"Unable to update Geode: Unable to move " + utf8ToWide(name), error);
        return false;
    }
    return true;
}

void removePath(std::filesystem::path const& path) {
    std::error_code error;
    if (!std::filesystem::exists(path, error) || error)
        return;
    if (path.has_filename() && !waitForFile(path))
        return;

    if (std::filesystem::is_directory(path) && !std::filesystem::is_empty(path))
        std::filesystem::remove_all(path, error);
    std::filesystem::remove(path, error);
    if (error) {
        if (path.has_filename())
            showError(L"Unable to update Geode: Unable to remove " + path.filename().native(), error);
        else
            showError(L"Unable to update Geode: Unable to remove " + path.native(), error);
        return;
    }
}

void updateResources() {
    std::error_code error;
    if (!std::filesystem::exists(updatesDir / "resources", error) || error)
        return;

    std::filesystem::remove_all(resourcesDir / "geode.loader", error);
    if (error) {
        showError(L"Unable to update Geode resources", error);
        return;
    }

    std::filesystem::rename(updatesDir / "resources", resourcesDir / "geode.loader", error);
    if (error) {
        showError(L"Unable to update Geode resources", error);
        return;
    }
}

DWORD WINAPI vcredistThread(LPVOID lpParam) {
    HRESULT coHr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    std::wstring tempPath(MAX_PATH_CHARS, L'\0');
    DWORD size = GetTempPathW(tempPath.size(), tempPath.data());
    if (size && size < tempPath.size()) {
        tempPath.resize(size);
        tempPath += L"geode_vc_redist.x64.exe";
    }

    HRESULT hr = URLDownloadToFileW(NULL, VCREDIST_LINK, tempPath.c_str(), 0, NULL);

    if (SUCCEEDED(hr)) {
        ShellExecuteW(NULL, L"open", tempPath.c_str(), NULL, NULL, SW_SHOWNORMAL);
    } else {
        ShellExecuteW(NULL, L"open", VCREDIST_LINK, NULL, NULL, SW_SHOWNORMAL);
    }

    if (SUCCEEDED(coHr)) CoUninitialize();
    
    return 0;
}

void updateRedist() {
    auto thread = CreateThread(NULL, 0, vcredistThread, NULL, 0, NULL);
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
}

int main(int argc, char* argv[]) {
    workingDir = std::filesystem::current_path();
    geodeDir = workingDir / "geode";
    updatesDir = geodeDir / "update";
    resourcesDir = geodeDir / "resources";

    if (std::filesystem::exists(workingDir / "GeodeBootstrapper.dll"))
        removePath(workingDir / "GeodeBootstrapper.dll");

    if (std::filesystem::exists(geodeDir) && std::filesystem::exists(updatesDir)) {
        bool updateSuccess = true;
        updateSuccess &= updateFile("XInput1_4.dll");
        updateSuccess &= updateFile("Geode.dll");
        updateSuccess &= updateFile("Geode.pdb");
        updateResources();
        // if couldnt update the files, dont delete the updates folder
        if (updateSuccess)
            removePath(updatesDir);
    }

    // gd always restarts with its executable as the 1st arg
    if (argc < 2){
        if(MessageBoxW(
            NULL, L"GeodeUpdater is an internal utility. If you want to update "
            L"Geode manually, please download the installer from https://geode-sdk.org/install "
            L"and follow the instructions.\n\nOpen the download page?", 
            L"Geode Updater", MB_ICONINFORMATION | MB_YESNO
        ) == IDYES) {
            ShellExecuteW(NULL, L"open", L"https://github.com/Omax64MXG4ming/geodeLoader/releases", NULL, NULL, TRUE);
        }

        return 0;
    }

    if (std::string_view(argv[1]) == "/redist") {
        updateRedist();
        return 0;
    }

    if (!waitForFile(workingDir / argv[1])) {
        showError(L"There was an error restarting GD. Please, restart the game manually.");
        return 0;
    }

    // build up args for gd
    std::wstring args;
    for (int i = 2; i < argc; i++) {
        args += L" " + utf8ToWide(argv[i]);
    }

    // restart gd using the provided path
    ShellExecuteW(NULL, L"open", (workingDir / argv[1]).c_str(), args.c_str(), workingDir.c_str(), TRUE);
    return 0;
}
