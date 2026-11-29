#include "pch.hpp"
#include "onyx/font.hpp"
#include "onyx/image.hpp"
#include "tkit/utils/defer.hpp"

#ifdef ONYX_ENABLE_FONT_LOAD
TKIT_COMPILER_WARNING_IGNORE_PUSH()
TKIT_CLANG_WARNING_IGNORE("-Wint-in-bool-context")
TKIT_CLANG_WARNING_IGNORE("-Wunused-function")
TKIT_CLANG_WARNING_IGNORE("-Wdeprecated-declarations")
TKIT_GCC_WARNING_IGNORE("-Wint-in-bool-context")
TKIT_GCC_WARNING_IGNORE("-Wunused-function")
TKIT_MSVC_WARNING_IGNORE(4458)
TKIT_MSVC_WARNING_IGNORE(4505)
#    define MSDFGEN_PUBLIC
#    include <msdf-atlas-gen/msdf-atlas-gen.h>
TKIT_COMPILER_WARNING_IGNORE_POP()
#    ifdef ONYX_INCLUDE_DEFAULT_FONT
#        include "ttf.hpp"
#    endif
#endif

namespace Onyx
{
#ifdef ONYX_ENABLE_FONT_LOAD
ONYX_NO_DISCARD static Result<FontData> font_Load(msdfgen::FontHandle *font, const FontLoadOptions &opts)
{
    std::vector<msdf_atlas::GlyphGeometry> glyphs;
    msdf_atlas::FontGeometry fgeo{&glyphs};

    FontData data{};
    TKIT_ASSERT(!opts.CharSet.CodePoints.IsEmpty(), "[ONYX][FONT] The char set must not be empty");

    msdf_atlas::Charset chset{};
    for (const CodePoint c : opts.CharSet.CodePoints)
        chset.add(c);

    const u32 loaded = u32(fgeo.loadCharset(font, opts.FontScale, chset));
    TKIT_LOG_DEBUG("[ONYX][FONT] Loaded {}/{} glyphs", loaded, chset.size());
    ONYX_RETURN_ERROR_IF(loaded == 0, Error_LoadFailed, "[ONYX][FONT] No glyph was loaded");

    msdf_atlas::TightAtlasPacker packer{};
    if (opts.AtlasDimensions != 0)
    {
        const i32 dim = i32(opts.AtlasDimensions);
        packer.setDimensions(dim, dim);
    }
    else
        packer.setDimensionsConstraint(msdf_atlas::DimensionsConstraint::SQUARE);

    packer.setPixelRange(opts.SDFRange);
    packer.setMiterLimit(1.0);
    packer.setInnerPixelPadding(msdf_atlas::Padding{opts.Padding});
    packer.setScale(opts.EmSize);

    const i32 left = packer.pack(glyphs.data(), i32(glyphs.size()));
    ONYX_RETURN_ERROR_IF(left != 0, Error_FontPackFailed,
                         "[ONYX][FONT] The atlas packer was not able to pack all the glyphs. Remaining: {}", left);

    i32v2 dims;
    packer.getDimensions(dims[0], dims[1]);
    TKIT_LOG_DEBUG("[ONYX][FONT] Atlas dimensions are {}x{}", dims[0], dims[1]);
    TKIT_ASSERT(dims[0] == dims[1], "[ONYX][FONT] Atlas dimensions must be equal, but w = {} != {} = h", dims[0],
                dims[1]);

    u64 seed = 0;
    for (msdf_atlas::GlyphGeometry &glyph : glyphs)
        glyph.edgeColoring(&msdfgen::edgeColoringInkTrap, opts.MaxCornerAngle, seed++);

    msdf_atlas::ImmediateAtlasGenerator<f32, 4, msdf_atlas::mtsdfGenerator,
                                        msdf_atlas::BitmapAtlasStorage<msdf_atlas::byte, 4>>
        generator{dims[0], dims[1]};

    msdf_atlas::GeneratorAttributes att;
    att.config.overlapSupport = true;
    att.scanlinePass = true;
    generator.setAttributes(att);
    generator.setThreadCount(TKIT_MAX_THREADS);
    generator.generate(glyphs.data(), i32(glyphs.size()));

    const msdfgen::BitmapConstRef<u8, 4> bitmap = generator.atlasStorage();
    ImageData idata;
    idata.Width = u32(bitmap.width);
    idata.Height = u32(bitmap.height);
    idata.Format = Graph::Format_R8G8B8A8_UNORM;

    TKit::StackArray<u8> flipped{};
    flipped.Reserve(idata.Width * idata.Height * 4);

    for (u32 i = 0; i < idata.Height; ++i)
    {
        const u8 *src = bitmap(0, idata.Height - i - 1);
        u8 *dst = flipped.GetData() + i * idata.Width * 4;
        TKit::ForwardCopy(dst, src, idata.Width * 4);
    }

    const usz size = idata.Width * idata.Height * 4;
    idata.Data = scast<std::byte *>(TKit::Allocate(size));
    TKit::ForwardCopy(idata.Data, flipped.GetData(), size);

    f32 top = -1e9f;
    f32 bottom = 1e9f;
    for (const msdf_atlas::GlyphGeometry &glyph : glyphs)
    {
        f64 pl, pb, pr, pt;
        glyph.getQuadPlaneBounds(pl, pb, pr, pt);
        if (pr > pl) // blank glyphs like space have no ink
        {
            top = Math::Max(top, f32(pt));
            bottom = Math::Min(bottom, f32(pb));
        }
    }

    data.AtlasData = idata;

    FontInfo &info = data.Info;
    info.Ascender = top;
    info.Descender = bottom;
    const f32 lh = top - bottom;
    info.LineHeight = opts.LineGapFactor * lh;
    info.UnitRange = opts.SDFRange / f32(dims[0]);
    const f32 yoffset = 0.5f * (info.LineHeight - lh + info.Ascender + info.Descender);

    for (const msdf_atlas::GlyphGeometry &glyph : glyphs)
    {
        GlyphData gdata{};
        gdata.Advance = f32(glyph.getAdvance());

        f64 pl, pb, pr, pt;
        glyph.getQuadPlaneBounds(pl, pb, pr, pt);
        if (pr > pl && pt > pb)
        {
            gdata.Min = {f32(pl), f32(pb) + yoffset};
            gdata.Max = {f32(pr), f32(pt) + yoffset};
        }

        f64 al, ab, ar, at;
        glyph.getQuadAtlasBounds(al, ab, ar, at);
        if (ar > al && at > ab)
        {
            const f32v2 texCoordMin{f32(al), idata.Height - f32(ab)};
            const f32v2 texCoordMax{f32(ar), idata.Height - f32(at)};
            const f32v2 atlasSize{f32(idata.Width), f32(idata.Height)};
            gdata.MinTexCoord = texCoordMin / atlasSize;
            gdata.MaxTexCoord = texCoordMax / atlasSize;
        }

        const auto &bounds = glyph.getShapeBounds();
        if (bounds.r >= bounds.l && bounds.t >= bounds.b)
        {
            const f32 scale = f32(glyph.getGeometryScale());
            gdata.MinInk = {f32(bounds.l) * scale, f32(bounds.b) * scale + yoffset};
            gdata.MaxInk = {f32(bounds.r) * scale, f32(bounds.t) * scale + yoffset};
        }

        info.GlyphMap[glyph.getCodepoint()] = info.Glyphs.GetSize();
        info.Glyphs.Append(gdata);
    }
    for (const msdf_atlas::GlyphGeometry &g1 : glyphs)
        for (const msdf_atlas::GlyphGeometry &g2 : glyphs)
        {
            const msdf_atlas::unicode_t a = g1.getCodepoint();
            const msdf_atlas::unicode_t b = g2.getCodepoint();

            const u64 key = u64(a) << 32 | u64(b);
            f64 kerning = 0.;
            msdfgen::getKerning(kerning, font, a, b, msdfgen::FONT_SCALING_EM_NORMALIZED);
            if (kerning != 0.)
                info.Kerning[key] = f32(kerning);
        }

    return data;
}
Result<FontData> Font_LoadDataFromFile(const TKit::TierPath &filepath, const FontLoadOptions &opts)
{
    ONYX_GENERATE_ERROR_FILE_NOT_FOUND(filepath, "[ONYX][FONT] Font file '{}' does not exist",
                                       "[ONYX][FONT] Expected a font file at '{}', but found a directory");

    msdfgen::FreetypeHandle *ft = msdfgen::initializeFreetype();
    ONYX_RETURN_ERROR_IF(!ft, Error_LoadFailed, "[ONYX][FONT] Failed to initialize FreeType");
    TKIT_DEFER(msdfgen::deinitializeFreetype(ft));

    msdfgen::FontHandle *font = msdfgen::loadFont(ft, filepath.CString());
    ONYX_RETURN_ERROR_IF(!font, Error_Unknown, "[ONYX][FONT] Failed to load font at '{}' because of an unknown reason",
                         filepath);

    TKIT_DEFER(msdfgen::destroyFont(font));
    return font_Load(font, opts);
}

Result<FontData> Font_LoadDataFromMemory(const std::byte *memory, const u32 size, const FontLoadOptions &opts)
{
    msdfgen::FreetypeHandle *ft = msdfgen::initializeFreetype();
    ONYX_RETURN_ERROR_IF(!ft, Error_LoadFailed, "[ONYX][FONT] Failed to initialize FreeType");
    TKIT_DEFER(msdfgen::deinitializeFreetype(ft));

    msdfgen::FontHandle *font = msdfgen::loadFontData(ft, rcast<const unsigned char *>(memory), i32(size));
    ONYX_RETURN_ERROR_IF(!font, Error_Unknown, "[ONYX][FONT] Failed to load font because of an unknown reason");

    TKIT_DEFER(msdfgen::destroyFont(font));
    return font_Load(font, opts);
}

#    ifdef ONYX_INCLUDE_DEFAULT_FONT
Result<FontData> Font_LoadDefaultData(const FontLoadOptions &opts)
{
    msdfgen::FreetypeHandle *ft = msdfgen::initializeFreetype();
    ONYX_RETURN_ERROR_IF(!ft, Error_LoadFailed, "[ONYX][FONT] Failed to initialize FreeType");
    TKIT_DEFER(msdfgen::deinitializeFreetype(ft));

    msdfgen::FontHandle *font =
        msdfgen::loadFontData(ft, NotoSansSymbols_Merged_ttf, i32(NotoSansSymbols_Merged_ttf_len));
    ONYX_RETURN_ERROR_IF(!font, Error_Unknown, "[ONYX][FONT] Failed to load font because of an unknown reason");

    TKIT_DEFER(msdfgen::destroyFont(font));
    return font_Load(font, opts);
}
#    endif
void Font_UnloadData(const FontData &data)
{
    TKit::Deallocate(data.AtlasData.Data);
}
#endif

// NOTE(Isma): At some point we may need to cache/use explicit utf8 strings if this decoding thing becomes a problem
CodePoint DecodeUTF8(const char *code, u32 *count)
{
    if (count)
        *count = 1;
    const u8 byte = *code++;
    if (byte < 0x80)
        return byte;

    u32 cp;
    u32 remaining;

    if ((byte & 0xE0) == 0xC0)
    {
        cp = byte & 0x1F;
        remaining = 1;
    }
    else if ((byte & 0xF0) == 0xE0)
    {
        cp = byte & 0x0F;
        remaining = 2;
    }
    else if ((byte & 0xF8) == 0xF0)
    {
        cp = byte & 0x07;
        remaining = 3;
    }
    else
        return 0xFFFD;

    for (u32 i = 0; i < remaining; ++i)
    {
        if ((*code & 0xC0) != 0x80)
            return 0xFFFD;

        if (count)
            ++(*count);
        cp = (cp << 6) | (*code++ & 0x3F);
    }
    return cp;
}
u32 EncodeUTF8(char *buf, const CodePoint code)
{
    if (code < 0x80)
    {
        buf[0] = code;
        return 1;
    }
    if (code < 0x800)
    {
        buf[0] = 0xC0 | (code >> 6);
        buf[1] = 0x80 | (code & 0x3F);
        return 2;
    }
    if (code < 0x10000)
    {
        buf[0] = 0xE0 | (code >> 12);
        buf[1] = 0x80 | ((code >> 6) & 0x3F);
        buf[2] = 0x80 | (code & 0x3F);
        return 3;
    }
    buf[0] = 0xF0 | (code >> 18);
    buf[1] = 0x80 | ((code >> 12) & 0x3F);
    buf[2] = 0x80 | ((code >> 6) & 0x3F);
    buf[3] = 0x80 | (code & 0x3F);
    return 4;
}

f32v2 FontInfo::ComputeTextSize(const TKit::StringView text) const
{
    f32v2 size{0.f};
    WalkText(text, [&](const WalkInfo &info) {
        if (info.EndOfLine)
        {
            size[0] = Math::Max(size[0], info.ComputeWidth());
            size[1] += LineHeight;
        }
    });
    return size;
}

f32 FontInfo::ComputeTextHeight(const TKit::StringView text) const
{
    const f32 lheight = LineHeight;
    u32 nlcount = 1;
    for (const char c : text)
        // NOTE(Isma): No decode here. we sould be fine
        if (c == '\n')
            ++nlcount;
    return nlcount * lheight;
}

f32 FontInfo::ComputeTextMinimumWidth(const TKit::StringView text) const
{
    if (text.IsEmpty())
        return 0.f;

    f32 size = 0.f;
    u32 start = 0;
    u32 count = 0;
    for (u32 i = 0; i < text.GetSize(); ++i, ++count)
    {
        const char c = text[i];
        if (c == '\n' || c == ' ')
        {
            size = Math::Max(size, ComputeTextWidth(text.SubString(start, count)));
            start = i;
            count = 0;
        }
    }
    if (count != 0)
        size = Math::Max(size, ComputeTextWidth(text.SubString(start, count)));
    return size;
}

TKit::TierString FontInfo::WrapText(const TKit::StringView text, const f32 maxWidth) const
{
    TKit::TierString wrapped = text;

    f32 widthCheckPoint = 0.f;
    f32 widthLastWrap = 0.f;
    u32 lastSpace = TKIT_U32_MAX;

    WalkText(text, [&](const WalkInfo &info) {
        if (info.EndOfLine)
        {
            widthLastWrap = 0.f;
            widthCheckPoint = 0.f;
            return;
        }
        const f32 width = info.ComputeWidth();
        if (info.Code == ' ')
        {
            lastSpace = info.CodeIndex;
            widthCheckPoint = width;
        }

        const f32 widthUntilNow = width - widthLastWrap;
        if (widthUntilNow > maxWidth && lastSpace != TKIT_U32_MAX)
        {
            wrapped[lastSpace] = '\n';
            lastSpace = TKIT_U32_MAX;
            widthLastWrap = widthCheckPoint;
        }
    });

    return wrapped;
}
} // namespace Onyx
