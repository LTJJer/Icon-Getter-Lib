#include "icongetterlib.hpp"

#include <QDir>
#include <QImageReader>

#include <shlobj.h>



bool isImageFile(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower().toUtf8();
    const QList<QByteArray> supported = QImageReader::supportedImageFormats();

    for (const QByteArray &fmt : supported) if (suffix == QString::fromUtf8(fmt)) return true;

    return false;
}

bool isNonIconImageFile(const QString &path)
{
    if (path.toLower().endsWith(".ico")) return false;
    return isImageFile(path);
}


const QString analyseLink(const QString &path)
{
    QString iconPath;

    CoInitialize(nullptr);

    IShellLinkW *pShellLink = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_IShellLinkW, reinterpret_cast<void **>(&pShellLink));
    if (SUCCEEDED(hr))
    {
        IPersistFile *pPersistFile = nullptr;
        hr = pShellLink->QueryInterface(IID_IPersistFile, reinterpret_cast<void **>(&pPersistFile));
        if (SUCCEEDED(hr))
        {
            hr = pPersistFile->Load(reinterpret_cast<LPCOLESTR>(path.utf16()), STGM_READ);
            if (SUCCEEDED(hr))
            {
                WCHAR szIconPath[MAX_PATH] = {0};
                int iconIndex = 0;

                hr = pShellLink->GetIconLocation(szIconPath, MAX_PATH, &iconIndex);
                if (SUCCEEDED(hr) && szIconPath[0] != L'\0')
                {
                    iconPath = QString::fromWCharArray(szIconPath);
                }

                if (iconPath.isEmpty())
                {
                    WCHAR szTargetPath[MAX_PATH] = {0};
                    hr = pShellLink->GetPath(szTargetPath, MAX_PATH, nullptr, SLGP_RAWPATH);
                    if (SUCCEEDED(hr) && szTargetPath[0] != L'\0')
                    {
                        iconPath = QString::fromWCharArray(szTargetPath);
                    }
                }
            }
            pPersistFile->Release();
        }
        pShellLink->Release();
    }

    CoUninitialize();

    if (iconPath.contains('%'))
    {
        WCHAR expanded[MAX_PATH] = {0};
        DWORD len = ExpandEnvironmentStringsW(reinterpret_cast<LPCWSTR>(iconPath.utf16()), expanded, MAX_PATH);
        if (len > 0 && len <= MAX_PATH)
        {
            iconPath = QString::fromWCharArray(expanded);
        }
    }

    return iconPath;
}

const QString getUrlSettingItem(const QString &path, const QString &itemName)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return "";

    return QRegularExpression(R"pattern(^\h*)pattern" + itemName + R"pattern(\h*=\h*(?<content>.*)\h*$)pattern", QRegularExpression::MultilineOption).match(QTextStream(&f).readAll()).captured("content").trimmed();
}

const QString analyseSteamUrlIconPath(const QString &path)
{
    return getUrlSettingItem(path, "IconFile");
}



namespace IconGetterLib
{
QPixmap getIcon(QString path, bool shouldAnalyseLink, bool shouldAnalyseSteamUrl, int svgSize)
{
    QPixmap pixmap;

    if (shouldAnalyseLink && path.toLower().endsWith(".lnk"))
    {
        path = analyseLink(path);
    }
    if (shouldAnalyseSteamUrl && path.toLower().endsWith(".url"))
    {
        path = analyseSteamUrlIconPath(path);
    }



    if (isNonIconImageFile(path))
    {
        if (path.toLower().endsWith(".svg"))
        {
            // SVG 为矢量图，按 svgSize 直接渲染以保持清晰度
            QImageReader reader(path);
            QSize sz = reader.size();
            if (!sz.isValid()) sz = QSize(svgSize, svgSize);
            sz.scale(svgSize, svgSize, Qt::KeepAspectRatio);
            reader.setScaledSize(sz);
            pixmap = QPixmap::fromImage(reader.read());
        }
        else
        {
            // 位图直接取原图，保持原始分辨率
            pixmap = QPixmap(path);
        }
    }

    if (!pixmap.isNull())
    {
        goto gettingFinished;
    }


    {
        // Windows 图标体系的最大标准尺寸是 256x256
        //（SHIL_JUMBO；ICO 目录项宽高各占 1 字节、0 表示 256，无法存更大的帧）
        const int maxIconSize = 256;

        HICON hIcon = nullptr;

        // 尝试从文件自身提取内嵌图标资源：直接请求最大尺寸
        HRESULT hr = SHDefExtractIconW(
            reinterpret_cast<LPCWSTR>(path.utf16()),
            0, 0, &hIcon, nullptr, MAKELONG(maxIconSize, 0));

        if (FAILED(hr) || !hIcon)
            ExtractIconExW(reinterpret_cast<LPCWSTR>(path.utf16()), 0, &hIcon, nullptr, 1);

        if (hIcon)
        {
            // 按图标自身实际尺寸转换，不再强制缩放
            pixmap = QPixmap::fromImage(QImage::fromHICON(hIcon));
            DestroyIcon(hIcon);
        }

        if (!pixmap.isNull())
        {
            goto gettingFinished;
        }


        // 回退：通过 IShellItemImageFactory 获取 Shell 关联图标（同样请求最大尺寸）
        IShellItemImageFactory *pFactory = nullptr;
        hr = SHCreateItemFromParsingName(
            reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(path).utf16()),
            nullptr, IID_PPV_ARGS(&pFactory));

        if (SUCCEEDED(hr) && pFactory)
        {
            HBITMAP hBitmap = nullptr;
            SIZE sz = { maxIconSize, maxIconSize };
            hr = pFactory->GetImage(sz, SIIGBF_ICONONLY, &hBitmap);

            if (SUCCEEDED(hr) && hBitmap)
            {
                BITMAP bm = {};
                GetObject(hBitmap, sizeof(bm), &bm);

                int w = bm.bmWidth;
                int h = bm.bmHeight;

                BITMAPINFOHEADER bi = {};
                bi.biSize        = sizeof(bi);
                bi.biWidth       = w;
                bi.biHeight      = -h;
                bi.biPlanes      = 1;
                bi.biBitCount    = 32;
                bi.biCompression = BI_RGB;

                QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
                HDC hdc = GetDC(nullptr);
                GetDIBits(hdc, hBitmap, 0, h, img.bits(),
                          reinterpret_cast<BITMAPINFO *>(&bi), DIB_RGB_COLORS);
                ReleaseDC(nullptr, hdc);

                pixmap = QPixmap::fromImage(std::move(img));
                DeleteObject(hBitmap);
            }
            pFactory->Release();
        }

        if (!pixmap.isNull())
        {
            goto gettingFinished;
        }


        // 兜底：SHGetFileInfoW 只能取到 32x32 的“大图标”，仅作最后保障
        SHFILEINFOW sfi = {};
        DWORD_PTR ret = SHGetFileInfoW(
            reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(path).utf16()),
            0, &sfi, sizeof(sfi),
            SHGFI_ICON | SHGFI_LARGEICON);

        if (ret && sfi.hIcon)
        {
            pixmap = QPixmap::fromImage(QImage::fromHICON(sfi.hIcon));
            DestroyIcon(sfi.hIcon);
        }
    }



gettingFinished:
    return pixmap;
}
}