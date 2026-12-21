#include "graphics/Resources.hpp"
#include <QDataStream>
#include <QFile>
#include <QFileInfo>
#include <QGlyphRun>
#include <QSoundEffect>
#include <QUrl>
#include <cmath>

namespace pistachio {
namespace {
// Convert a game color into a Qt color with the same alpha.
QColor qtColor(Color color) { return {color.r, color.g, color.b, color.a}; }
// Convert a game position to a Qt painter point.
QPointF qtPoint(Vec point) { return {point.x, point.y}; }

// Fit the logical game area inside the widget while preserving its aspect ratio.
QRectF viewport(QSize size) {
    const auto scale = std::min(size.width() / static_cast<qreal>(viewWidth),
                                size.height() / static_cast<qreal>(viewHeight));
    const auto width = viewWidth * scale;
    const auto height = viewHeight * scale;
    return {std::round((size.width() - width) / 2), std::round((size.height() - height) / 2),
            std::round(width), std::round(height)};
}

// Synthesize a WAV cue in the temporary directory for use when audio is missing.
QUrl fallbackSound(const QTemporaryDir& directory, std::size_t i, float pitch) {
    if (!directory.isValid()) return {};
    QFile file(directory.filePath(QString::number(i) + QStringLiteral(".wav")));
    if (!file.open(QIODevice::WriteOnly)) return {};

    constexpr quint32 sampleRate = 22050;
    const auto cue = static_cast<Cue>(i);
    const bool defeat = cue == Cue::Defeat;
    const bool fall = cue == Cue::Fall;
    const bool freeze = cue == Cue::Freeze;
    const quint32 count = defeat || freeze || fall ? 6600u : i >= 3 ? 3600u : 2000u;
    const quint32 bytes = count * sizeof(qint16);
    QDataStream wav(&file);
    wav.setByteOrder(QDataStream::LittleEndian);
    wav.writeRawData("RIFF", 4);
    wav << quint32(36 + bytes);
    wav.writeRawData("WAVEfmt ", 8);
    wav << quint32(16) << quint16(1) << quint16(1) << sampleRate
        << quint32(sampleRate * 2) << quint16(2) << quint16(16);
    wav.writeRawData("data", 4);
    wav << bytes;

    // Generate the waveform one sample at a time.
    for (quint32 s = 0; s < count; ++s) {
        const auto t = static_cast<float>(s) / sampleRate;
        const auto decay = 1.f - static_cast<float>(s) / count;
        const auto glide = fall ? -2.6f : defeat ? -1.4f : i >= 3 ? 2.f : -2.f;
        const auto phase = 6.2831853f * t * pitch * (1.f + glide * t);
        const auto overtone = freeze ? std::sin(phase * 1.73f) * .31f :
                                      defeat ? std::sin(phase * 1.5f) * .32f : 0.f;
        const auto wave = std::sin(phase) + overtone;
        wav << static_cast<qint16>(8000 * decay * decay * wave);
    }
    if (wav.status() != QDataStream::Ok || !file.flush()) return {};
    file.close();
    return QUrl::fromLocalFile(file.fileName());
}
using Glyph = std::array<unsigned char, 7>;
constexpr std::array<Glyph, 26> letters{{
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,2,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}
}};
constexpr std::array<Glyph, 10> digits{{
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
}};
// Look up a bitmap glyph for drawing text without a font file.
Glyph glyph(char letter) {
    if (letter >= 'a' && letter <= 'z') letter = static_cast<char>(letter - 'a' + 'A');
    if (letter >= 'A' && letter <= 'Z') return letters[letter - 'A'];
    if (letter >= '0' && letter <= '9') return digits[letter - '0'];
    switch (letter) {
        case '>': return {16,8,4,2,4,8,16};
        case '<': return {1,2,4,8,4,2,1};
        case '+': return {0,4,4,31,4,4,0};
        case '-': return {0,0,0,31,0,0,0};
        case '!': return {4,4,4,4,4,0,4};
        case '/': return {1,1,2,4,8,16,16};
        case ':': return {0,4,4,0,4,4,0};
        case '.': return {0,0,0,0,0,4,4};
        case ',': return {0,0,0,0,4,4,8};
        case '\'': return {4,4,8,0,0,0,0};
        default: return {};
    }
}
}

Resources::Resources() = default;
Resources::~Resources() = default;

// Load the art, font and sound cues, including replacements for missing audio.
void Resources::load(const std::filesystem::path& assets, QColor skin, QColor shirt) {
    artwork_.load(assets, skin, shirt);
    const QFileInfo fontFile(assets / "fonts" / "ui.ttf");
    if (fontFile.isFile()) font_.loadFromFile(fontFile.filePath(), 16, QFont::PreferFullHinting);

    static constexpr std::array names{"jump", "attack", "hit", "pickup", "checkpoint", "clear", "explosion",
                                     "defeat", "fall", "sticky", "dazed", "singed", "unsteady", "freeze", "jammed", "heavy"};
    static constexpr std::array pitches{380.f, 220.f, 115.f, 630.f, 530.f, 750.f, 64.f,
                                        415.f, 185.f, 295.f, 440.f, 247.f, 147.f, 960.f, 123.f, 90.f};
    static_assert(names.size() == cueCount && pitches.size() == cueCount);
    // Load each named cue with its own fallback pitch.
    for (std::size_t i = 0; i < names.size(); ++i) {
        const QFileInfo file(assets / "audio" / (std::string(names[i]) + ".wav"));
        auto sound = std::make_unique<QSoundEffect>();
        sound->setVolume(.32f);
        // Try the packaged audio first and replace it if decoding fails.
        if (file.isFile()) {
            const auto source = QUrl::fromLocalFile(file.absoluteFilePath());
            QObject::connect(sound.get(), &QSoundEffect::statusChanged, sound.get(),
                [this, effect = sound.get(), source, i] {
                    if (effect->status() == QSoundEffect::Error && effect->source() == source)
                        effect->setSource(fallbackSound(fallbackAudio_, i, pitches[i]));
                }, Qt::QueuedConnection);
            sound->setSource(source);
        } else {
            sound->setSource(fallbackSound(fallbackAudio_, i, pitches[i]));
        }
        sounds_[i] = std::move(sound);
    }
}

// Restart the requested sound if it is ready for playback.
void Resources::play(Cue cue) {
    const auto& sound = sounds_.at(static_cast<std::size_t>(cue));
    if (sound && sound->status() != QSoundEffect::Error && !sound->source().isEmpty()) {
        if (sound->isPlaying()) sound->stop();
        sound->play();
    }
}

// Cache a copy of the loaded font at each requested pixel size.
const QRawFont& Resources::font(unsigned size) const {
    if (!font_.isValid() || size == 0) return font_;
    const auto [font, inserted] = fontSizes_.try_emplace(size, font_);
    if (inserted) font->second.setPixelSize(size);
    return font->second;
}

// Prepare a clipped painter for the logical play area and fill the outer margins.
RenderSurface::RenderSurface(QPainter& painter, QSize size, const Resources& resources)
    : painter_(painter), resources_(resources), sprites_(resources.artwork()), viewport_(viewport(size)) {
    // Extend the illustrated backdrop into the margins on displays wider or taller than 16:9.
    if (viewport_.size() != QSizeF(size)) {
        if (const auto* backdrop = resources.artwork().find("backgrounds/bg1")) {
            const auto& panorama = backdrop->texture->pixels(false);
            const auto cover = panorama.size().scaled(size, Qt::KeepAspectRatioByExpanding);
            const QRectF panel((size.width()-cover.width())/2., (size.height()-cover.height())/2.,
                               cover.width(), cover.height());
            painter_.drawPixmap(panel, panorama, panorama.rect());
            painter_.fillRect(QRect(QPoint(), size), QColor(37, 57, 49, 128));
        }
    }
    painter_.setClipRect(viewport_, Qt::IntersectClip);
    painter_.setPen(Qt::NoPen);
    painter_.setRenderHint(QPainter::Antialiasing, false);
    painter_.setRenderHint(QPainter::SmoothPixmapTransform, false);
    screen();
}

// Draw in screen coordinates by removing horizontal camera scroll.
void RenderSurface::screen() { world(0); }

// Map world coordinates through camera scroll, shake and viewport scaling.
void RenderSurface::world(float left) {
    QTransform transform;
    transform.translate(viewport_.x(), viewport_.y());
    transform.scale(viewport_.width() / viewWidth, viewport_.height() / viewHeight);
    transform.translate(shake_.x - left, shake_.y);
    painter_.setWorldTransform(transform);
}

// Convert a mouse position in widget pixels into logical game coordinates.
Vec RenderSurface::logical(QSize size, QPointF pixel) {
    const auto area = viewport(size);
    if (area.isEmpty()) return {};
    return {static_cast<float>((pixel.x() - area.x()) * viewWidth / area.width()),
            static_cast<float>((pixel.y() - area.y()) * viewHeight / area.height())};
}

// Fill a rectangle with positive width and height.
void RenderSurface::box(Rect area, Color color) {
    if (area.w <= 0 || area.h <= 0) return;
    painter_.fillRect(QRectF(area.x, area.y, area.w, area.h), qtColor(color));
}

// Approximate a disc with a filled twenty-sided polygon.
void RenderSurface::disc(Vec center, float radius, Color color) {
    constexpr int sides = 20;
    std::array<QPointF, sides> points;
    for (int i = 0; i < sides; ++i) {
        const auto angle = i * (6.2831853f / sides);
        points[i] = qtPoint(center + Vec{std::cos(angle) * radius, std::sin(angle) * radius});
    }
    painter_.setBrush(qtColor(color));
    painter_.drawConvexPolygon(points.data(), sides);
}

// Draw a fan of triangles from the polygon's first vertex.
void RenderSurface::polygon(std::initializer_list<Vec> points, Color color) {
    if (points.size() < 3) return;
    painter_.setBrush(qtColor(color));
    const auto first = points.begin();
    for (auto point = first + 1; point + 1 != points.end(); ++point) {
        const QPointF triangle[]{qtPoint(*first), qtPoint(*point), qtPoint(*(point + 1))};
        painter_.drawConvexPolygon(triangle, 3);
    }
}

// Lay out a font glyph run or draw the built-in bitmap lettering.
void RenderSurface::text(Vec position, std::string_view words, unsigned size, Color color) {
    const auto& font = resources_.font(size);
    // Use font metrics to position the glyphs at the requested size.
    if (font.isValid() && size > 0 && !words.empty()) {
        const auto indexes = font.glyphIndexesForString(QString::fromLatin1(words.data(), words.size()));
        const auto advances = font.advancesForGlyphIndexes(indexes, QRawFont::KernedAdvances);
        if (indexes.size() == advances.size()) {
            QList<QPointF> positions;
            positions.reserve(advances.size());
            QPointF offset;
            // Accumulate glyph advances to find each character's baseline position.
            for (const auto& advance : advances) {
                positions.push_back(offset);
                offset += advance;
            }
            QGlyphRun glyphs;
            glyphs.setRawFont(font);
            glyphs.setGlyphIndexes(indexes);
            glyphs.setPositions(positions);
            painter_.save();
            painter_.setPen(qtColor(color));
            painter_.drawGlyphRun(qtPoint(position + Vec{0, static_cast<float>(size)}), glyphs);
            painter_.restore();
            return;
        }
    }

    const auto pixel = std::max(1.f, static_cast<float>(size) / 8);
    float x = position.x;
    // Render missing-font text from the built-in five-column glyphs.
    for (char letter : words) {
        const auto rows = glyph(letter);
        // Read each bitmap row as five bits, one per pixel column.
        for (std::size_t y = 0; y < rows.size(); ++y) {
            for (int col = 0; col < 5; ++col) {
                if (rows[y] & (1 << (4 - col)))
                    box({x + pixel * col, position.y + pixel * y, pixel, pixel}, color);
            }
        }
        x += pixel * 6;
    }
}

// Draw a sprite using its default pose.
bool RenderSurface::sprite(std::string_view id, Rect area, float time, bool flip, bool flash) {
    return animatedSprite(id, {}, area, time, flip, flash);
}

// Delegate frame selection and painting to the sprite renderer.
bool RenderSurface::animatedSprite(std::string_view id, std::string_view pose, Rect area,
                                  float time, bool flip, bool flash) {
    return sprites_.draw(painter_, id, pose, area, time, flip, flash);
}
}
