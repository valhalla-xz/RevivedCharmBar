#pragma once
#include <shlobj.h>
#include <string>

struct Preferences
{
    enum Language
    {
        Automatic,
        English,
        Japanese
    };
    int language = Automatic;
    bool corners = true;
    bool animations = true;
    bool clockVisible = true;

    bool japanese() const
    {
        return language == Japanese ||
               (language == Automatic && PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_JAPANESE);
    }
    static std::wstring file(bool create)
    {
        PWSTR base = nullptr;
        if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &base)))
            return {};
        std::wstring dir(base);
        CoTaskMemFree(base);
        dir += L"\\RevivedCharmBar";
        if (create && !CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
            return {};
        return dir + L"\\settings.ini";
    }
    void load()
    {
        auto path = file(false);
        if (path.empty())
            return;
        auto read = [&](const wchar_t *key, int fallback) {
            return GetPrivateProfileIntW(L"Preferences", key, fallback, path.c_str());
        };
        const auto selected = read(L"Language", Automatic);
        language = selected <= Japanese ? static_cast<int>(selected) : Automatic;
        corners = read(L"HotCorners", 1) != 0;
        animations = read(L"Animations", 1) != 0;
        clockVisible = read(L"Clock", 1) != 0;
    }
    bool save() const
    {
        auto path = file(true);
        if (path.empty())
            return false;
        auto put = [&](const wchar_t *key, int value) {
            return WritePrivateProfileStringW(L"Preferences", key, std::to_wstring(value).c_str(), path.c_str());
        };
        return put(L"Language", language) && put(L"HotCorners", corners) && put(L"Animations", animations) &&
               put(L"Clock", clockVisible);
    }
};
