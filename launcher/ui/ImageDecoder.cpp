#include "ImageDecoder.h"

#include <QFile>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>

namespace
{
QImage decodeWithWindows(const QByteArray& data)
{
    using Microsoft::WRL::ComPtr;
    constexpr UINT kMaxSide = 4096;

    ComPtr<IWICImagingFactory> factory;
    ComPtr<IStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICBitmapSource> pixels;
    UINT width = 0;
    UINT height = 0;
    stream.Attach(SHCreateMemStream(
        reinterpret_cast<const BYTE*>(data.constData()), UINT(data.size())));
    if (!stream ||
        FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateDecoderFromStream(
            stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand,
            &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) ||
        FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPRGBA,
                                      frame.Get(), &pixels)) ||
        FAILED(pixels->GetSize(&width, &height)) || width == 0 ||
        height == 0 || width > kMaxSide || height > kMaxSide)
    {
        return {};
    }
    QImage image(int(width), int(height), QImage::Format_RGBA8888_Premultiplied);
    if (image.isNull() ||
        FAILED(pixels->CopyPixels(nullptr, UINT(image.bytesPerLine()),
                                  UINT(image.sizeInBytes()), image.bits())))
    {
        return {};
    }
    return image;
}
}  // namespace
#endif

QImage decodeImage(const QByteArray& data)
{
    QImage image = QImage::fromData(data);
#ifdef Q_OS_WIN
    if (image.isNull() && !data.isEmpty())
    {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        image = decodeWithWindows(data);
        if (SUCCEEDED(com))
        {
            CoUninitialize();
        }
    }
#endif
    return image;
}

QImage decodeImageFile(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? decodeImage(file.readAll())
                                          : QImage();
}
