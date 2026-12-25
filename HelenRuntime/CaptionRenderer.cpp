#include <HelenHook/CaptionRenderer.h>
#include "CaptionSurface.h"

#include <cmath>
#include <limits>
#include <stdexcept>
#include <system_error>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

namespace {
    using Microsoft::WRL::ComPtr;

    /** @brief Preserves the failing Windows operation and HRESULT for the consumer. */
    void Check(HRESULT result, const char* operation) {
        if (FAILED(result)) {
            throw std::system_error(static_cast<int>(result), std::system_category(), operation);
        }
    }

    /** @brief Rejects invisible content and embedded terminators before measuring a label or line. */
    bool HasText(const std::wstring& value) {
        return value.find_first_not_of(L" \t\r\n") != std::wstring::npos && value.find(L'\0') == std::wstring::npos;
    }

    /** @brief Collects visible intervals without discarding overlaps or retaining stale state on seek. */
    std::vector<const helen::CaptionCue*> SelectCues(std::span<const helen::CaptionCue> cues,
        std::chrono::milliseconds position) {
        std::vector<const helen::CaptionCue*> active;
        for (const helen::CaptionCue& cue : cues) {
            if (cue.Start.count() < 0 || cue.End <= cue.Start) {
                throw std::invalid_argument("Invalid caption interval " + std::to_string(cue.Start.count()) +
                    " to " + std::to_string(cue.End.count()));
            } else if (!HasText(cue.Text)) {
                throw std::invalid_argument("Invalid caption text at " + std::to_string(cue.Start.count()) +
                    " ms, characters=" + std::to_string(cue.Text.size()));
            } else if (cue.Speaker && (!HasText(cue.Speaker->Name) || cue.Speaker->Rgb > 0xFFFFFF)) {
                throw std::invalid_argument("Invalid caption speaker");
            }
            if (cue.Start <= position && position < cue.End) {
                active.push_back(&cue);
            }
        }
        return active;
    }

    /** @brief Requires the requested family instead of silently substituting a different installed font. */
    ComPtr<IDWriteTextFormat> CreateFormat(IDWriteFactory& factory, const helen::CaptionStyle& style) {
        ComPtr<IDWriteFontCollection> collection;
        Check(factory.GetSystemFontCollection(&collection), "GetSystemFontCollection");
        UINT32 index;
        BOOL found;
        Check(collection->FindFamilyName(style.FontFamily.c_str(), &index, &found), "FindFamilyName");
        if (!found) { throw std::invalid_argument("Caption font family is not installed"); }
        ComPtr<IDWriteTextFormat> format;
        Check(factory.CreateTextFormat(style.FontFamily.c_str(), collection.Get(), DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, static_cast<float>(style.FontPixels),
            L"", &format), "CreateTextFormat");
        Check(format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER), "SetTextAlignment");
        return format;
    }

    /** @brief Measures the whole dialogue block with the same bold label ranges used for drawing. */
    ComPtr<IDWriteTextLayout> Layout(IDWriteFactory& factory, IDWriteTextFormat& format,
        const std::vector<const helen::CaptionCue*>& active, unsigned width, unsigned height,
        std::vector<DWRITE_TEXT_RANGE>& labels, bool speakerNames) {
        std::wstring text;
        for (const helen::CaptionCue* cue : active) {
            if (!text.empty()) { text += L'\n'; }
            if (speakerNames && cue->Speaker) {
                const std::size_t start = text.size();
                text += cue->Speaker->Name;
                text += L"  ";
                labels.push_back({static_cast<UINT32>(start), static_cast<UINT32>(cue->Speaker->Name.size())});
            }
            text += cue->Text;
        }
        if (text.size() > std::numeric_limits<UINT32>::max()) {
            throw std::length_error("Caption block exceeds DirectWrite limits");
        }
        ComPtr<IDWriteTextLayout> layout;
        Check(factory.CreateTextLayout(text.data(), static_cast<UINT32>(text.size()), &format,
            static_cast<float>(width), static_cast<float>(height), &layout), "CreateTextLayout");
        for (const DWRITE_TEXT_RANGE& label : labels) {
            Check(layout->SetFontWeight(DWRITE_FONT_WEIGHT_BOLD, label), "SetFontWeight");
        }
        return layout;
    }

    /** @brief Creates a transparent software surface without touching a game's device or swap chain. */
    ComPtr<ID2D1RenderTarget> CreateTarget(IWICBitmap& bitmap) {
        ComPtr<ID2D1Factory> factory;
        Check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.GetAddressOf()), "D2D1CreateFactory");
        const D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
        ComPtr<ID2D1RenderTarget> target;
        Check(factory->CreateWicBitmapRenderTarget(&bitmap, properties, &target), "CreateWicBitmapRenderTarget");
        target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        return target;
    }

    /** @brief Applies label colors only to known speakers and leaves every dialogue line white. */
    void Paint(ID2D1RenderTarget& target, ID2D1SolidColorBrush& white,
        IDWriteTextLayout& layout, const helen::CaptionStyle& style,
        const std::vector<const helen::CaptionCue*>& active, const std::vector<DWRITE_TEXT_RANGE>& labels,
        unsigned padding) {
        if (style.SpeakerNames && style.SpeakerColors) {
            std::size_t index = 0;
            for (const helen::CaptionCue* cue : active) {
                if (!cue->Speaker) { continue; }
                ComPtr<ID2D1SolidColorBrush> brush;
                Check(target.CreateSolidColorBrush(D2D1::ColorF(cue->Speaker->Rgb), &brush), "Create label brush");
                Check(layout.SetDrawingEffect(brush.Get(), labels.at(index++)), "SetDrawingEffect");
            }
        }
        const float inset = static_cast<float>(padding);
        target.BeginDraw();
        target.Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, static_cast<float>(style.BackgroundOpacity)));
        target.DrawTextLayout(D2D1::Point2F(inset, inset), &layout, &white);
        Check(target.EndDraw(), "Draw caption panel");
    }
}

helen::CaptionSurface::CaptionSurface(unsigned width, unsigned height) : Width(width), Height(height) {
    if (width == 0 || height == 0 || width > 16384 || height > 16384) {
        throw std::invalid_argument("Invalid caption surface dimensions");
    }
    Check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(TextFactory.GetAddressOf())), "DWriteCreateFactory");
    ComPtr<IWICImagingFactory> imaging;
    Check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&imaging)), "Create WIC factory");
    Check(imaging->CreateBitmap(width, height, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &Bitmap),
        "Create caption surface");
    Target = CreateTarget(*Bitmap.Get());
    Check(Target->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), &White), "Create text brush");
}

helen::CaptionRenderer::CaptionRenderer(unsigned width, unsigned height)
    : Surface(std::make_unique<CaptionSurface>(width, height)) {
}

helen::CaptionRenderer::~CaptionRenderer() = default;

std::optional<helen::CaptionFrame> helen::CaptionRenderer::Render(std::span<const CaptionCue> cues,
    std::chrono::milliseconds position, const CaptionStyle& style) {
    if (std::this_thread::get_id() != Surface->Owner) {
        throw std::logic_error("Caption renderer called from a different thread");
    } else if (position.count() < 0) {
        throw std::invalid_argument("Invalid caption clock");
    } else if (!HasText(style.FontFamily) || !(style.FontPixels >= 1 && style.FontPixels <= 16384)
        || !(style.BackgroundOpacity >= 0 && style.BackgroundOpacity <= 1)) {
        throw std::invalid_argument("Invalid caption style");
    }
    const std::vector<const CaptionCue*> active = SelectCues(cues, position);
    if (active.empty()) { return std::nullopt; }

    const unsigned width = Surface->Width;
    const unsigned height = Surface->Height;
    const unsigned padding = static_cast<unsigned>(std::ceil(style.FontPixels / 3.0));
    if (width <= padding * 2 || height <= padding * 2) {
        throw std::length_error("Caption area cannot hold padding");
    }
    IDWriteFactory& factory = *Surface->TextFactory.Get();
    const ComPtr<IDWriteTextFormat> format = CreateFormat(factory, style);
    std::vector<DWRITE_TEXT_RANGE> labels;
    const ComPtr<IDWriteTextLayout> layout = Layout(factory, *format.Get(), active,
        width - padding * 2, height - padding * 2, labels, style.SpeakerNames);
    DWRITE_TEXT_METRICS metrics;
    Check(layout->GetMetrics(&metrics), "GetMetrics");
    if (metrics.height > metrics.layoutHeight || metrics.width > metrics.layoutWidth) {
        throw std::length_error("Caption content exceeds available area");
    }
    const unsigned rows = static_cast<unsigned>(std::ceil(metrics.height)) + padding * 2;
    Paint(*Surface->Target.Get(), *Surface->White.Get(), *layout.Get(), style, active, labels, padding);
    CaptionFrame result{width, rows, std::vector<std::uint32_t>(width * rows)};
    const unsigned stride = width * sizeof(std::uint32_t);
    const WICRect visible{0, 0, static_cast<INT>(width), static_cast<INT>(rows)};
    Check(Surface->Bitmap->CopyPixels(&visible, stride, stride * rows, reinterpret_cast<BYTE*>(result.Pixels.data())),
        "Copy caption pixels");
    return result;
}
