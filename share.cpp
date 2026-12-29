#include <shobjidl.h>
#include <windows.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <winrt/Windows.Foundation.h>
using namespace winrt;
using namespace Windows::ApplicationModel::DataTransfer;
const wchar_t *tr(const wchar_t *en, const wchar_t *ja);
static DataTransferManager manager{nullptr};
static event_token shareToken{};
void releaseShare()
{
    if (manager)
    {
        manager.DataRequested(shareToken);
        manager = nullptr;
    }
}
bool setupShare(HWND window)
{
    try
    {
        auto interop = get_activation_factory<DataTransferManager, IDataTransferManagerInterop>();
        check_hresult(interop->GetForWindow(window, guid_of<DataTransferManager>(), put_abi(manager)));
        shareToken = manager.DataRequested([](auto const &, DataRequestedEventArgs const &args) {
            auto request = args.Request();
            try
            {
                std::wstring value;
                if (OpenClipboard(nullptr))
                {
                    auto data = GetClipboardData(CF_UNICODETEXT);
                    if (data)
                    {
                        auto ptr = static_cast<const wchar_t *>(GlobalLock(data));
                        if (ptr)
                        {
                            try
                            {
                                value.assign(ptr, wcsnlen(ptr, GlobalSize(data) / 2));
                            }
                            catch (...)
                            {
                            }
                            GlobalUnlock(data);
                        }
                    }
                    CloseClipboard();
                }
                if (value.empty())
                {
                    request.FailWithDisplayText(tr(L"Copy text first.", L"テキストをコピーしてください。"));
                    return;
                }
                auto package = request.Data();
                package.Properties().Title(L"Charms");
                package.SetText(value);
            }
            catch (...)
            {
                request.FailWithDisplayText(tr(L"Sharing failed.", L"共有できませんでした。"));
            }
        });
        return true;
    }
    catch (...)
    {
        manager = nullptr;
        return false;
    }
}
bool share(HWND window)
{
    try
    {
        if (!manager && !setupShare(window))
            return false;
        auto interop = get_activation_factory<DataTransferManager, IDataTransferManagerInterop>();
        return SUCCEEDED(interop->ShowShareUIForWindow(window));
    }
    catch (...)
    {
        return false;
    }
}
