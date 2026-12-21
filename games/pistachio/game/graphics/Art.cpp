#include "graphics/Art.hpp"
#include "graphics/Canvas.hpp"
#include <array>
#include <cmath>

namespace pistachio {
namespace {
constexpr Color ink{39, 33, 58}, cream{255, 234, 183}, mint{202, 244, 117}, leaf{133, 178, 71};
constexpr Color plum{109, 49, 83}, amber{248, 163, 80}, copper{168, 86, 56};
// Group the colors used to paint one district.
struct Palette {
    Color sky, horizon, distance, facade, shadow, trim, glass, floor, top;
};
constexpr std::array<Palette, 3> palettes{{
    {{38, 36, 79}, {224, 118, 111}, {118, 82, 120}, {157, 92, 103}, {111, 66, 88},
     {241, 166, 111}, {59, 53, 81}, {88, 58, 79}, {240, 171, 109}},
    {{36, 65, 88}, {111, 163, 160}, {63, 112, 130}, {89, 133, 128}, {59, 94, 111},
     {222, 187, 128}, {48, 70, 95}, {66, 83, 98}, {224, 186, 121}},
    {{38, 31, 61}, {145, 77, 116}, {98, 54, 101}, {112, 66, 105}, {76, 47, 87},
     {229, 146, 100}, {51, 38, 74}, {78, 53, 89}, {191, 151, 113}}
}};
// Look up the palette for the current district.
const Palette& palette(District district) { return palettes[static_cast<std::size_t>(district)]; }
// Interpolate the channels of two colors.
Color blend(Color a, Color b, float f) {
    const auto channel = [f](int u, int v) { return static_cast<std::uint8_t>(u + (v - u) * f); };
    return {channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b)};
}
// Paint a storefront using the district colors and the variation seed.
void storefront(Canvas& c, float x, float y, int seed, const Palette& p, District district) {
    const auto storefrontColor = blend(p.facade, p.trim, .07f * (seed % 3));
    c.box({x, y, 219, 620 - y}, storefrontColor);
    c.box({x - 7, y - 11, 233, 12}, p.shadow);
    c.box({x, y + 3, 219, 5}, p.trim);
    c.box({x + 208, y + 12, 11, 610 - y}, p.shadow);
    // Add repeating masonry marks to the facade.
    for (float row = y + 32; row < 510; row += 42) {
        c.box({x + 3, row, 205, 2}, p.shadow);
        for (int i = 0; i < 3; ++i)
            c.box({x + 12 + i * 72 + (static_cast<int>(row) % 2) * 14, row - 8, 14, 3}, p.shadow);
    }
    // Frame two arched windows on the upper floor.
    for (float w : {x + 26, x + 126}) {
        c.box({w, y + 32, 57, 65}, p.shadow);
        c.disc({w + 28, y + 33}, 27, p.shadow);
        c.box({w + 6, y + 34, 45, 57}, p.glass);
        c.disc({w + 28, y + 35}, 21, p.glass);
        c.box({w + 28, y + 22, 3, 65}, p.trim);
        c.box({w + 4, y + 52, 48, 3}, p.trim);
        c.box({w - 4, y + 93, 64, 5}, p.trim);
    }
    const float sill = 467;
    // Give factory buildings shutters and pipes.
    if (district == District::Factory) {
        c.box({x + 24, sill - 9, 161, 140}, p.shadow);
        for (int i = 0; i < 7; ++i)
            c.box({x + 32, sill + 12.f * i, 145, 4}, storefrontColor);
        c.box({x + 93, y + 113, 18, sill - y - 113}, p.trim);
        c.box({x + 111, y + 116, 80, 12}, p.trim);
    } else {
        static constexpr std::array<std::string_view, 6> signs{
            "KONAFA", "ASHTOTA", "CAIRO SWEETS", "LOTUS", "BAKERY", "HELWAN DELI"
        };
        const auto label = signs[static_cast<std::size_t>(seed) % signs.size()];
        c.box({x + 17, sill - 39, 187, 33}, p.shadow);
        c.text({x + 29, sill - 29}, label, 16, p.trim);
        c.box({x + 19, sill + 16, 116, 114}, p.glass);
        c.box({x + 148, sill + 14, 49, 139}, p.shadow);
        c.box({x + 154, sill + 20, 36, 80}, p.glass);
        c.box({x + 74, sill + 23, 3, 101}, p.trim);
        // Alternate stripe colors across the shop awning.
        for (int i = 0; i < 9; ++i) {
            const float px = x + 14 + i * 21;
            c.polygon({{px, sill - 4}, {px + 21, sill - 4}, {px + 28, sill + 21},
                       {px + 7, sill + 21}}, i % 2 ? p.trim : p.shadow);
        }
    }
}
}
// Layer the district scenery behind the scrolling playfield.
void drawBackdrop(Canvas& c, District district, float camera, float age) {
    const auto& p = palette(district);
    for (int y = 0; y < 720; y += 12)
        c.box({0, static_cast<float>(y), viewWidth, 12}, blend(p.sky, p.horizon, std::min(.98f, y / 617.f)));
    const Vec sun{1014 - camera * .038f, 194};
    c.disc(sun, 88, {245, 160, 132, 62});
    c.disc(sun, 66, {255, 201, 145, 190});
    // Scatter small lights across the sky.
    for (int i = 0; i < 39; ++i) {
        const float x = static_cast<float>((i * 173 + 71) % 1290);
        const float y = static_cast<float>((i * 47 + 12) % 240);
        c.box({x, y, (i % 4 == 0) ? 3.f : 2.f, 2},
              {253, 207, 185, static_cast<std::uint8_t>(75 + (i * 43) % 105)});
    }
    const float offset = std::fmod(camera * .19f, 142.f);
    const int first = static_cast<int>(camera * .19f / 142.f);
    // Scroll the distant skyline more slowly than the storefronts.
    for (int i = -1; i < 11; ++i) {
        const float x = i * 142.f - offset;
        const float y = 330.f + static_cast<float>((i + first + 3) * 37 % 107);
        c.box({x, y, 126, 640 - y}, p.distance);
        if (district == District::Factory) {
            c.box({x + 16, y - 75, 21, 75}, p.distance);
            c.box({x + 10, y - 76, 33, 7}, p.distance);
            // Raise three smoke puffs from each factory chimney.
            for (int n = 0; n < 3; ++n) {
                const float up = std::fmod(age * 25.f + n * 29.f, 90.f);
                c.disc({x + 28 + up * .55f, y - 84 - up}, 9 + up * .17f, {198, 129, 157, 67});
            }
        } else if ((i + first) % 3 == 0) {
            c.disc({x + 69, y + 2}, 37, p.distance);
            c.box({x + 67, y - 55, 4, 24}, p.distance);
        } else {
            c.box({x + 91, y - 60, 13, 60}, p.distance);
            c.polygon({{x + 84, y - 60}, {x + 98, y - 87}, {x + 111, y - 60}}, p.distance);
        }
    }
    const float near = std::fmod(camera * .46f, 258.f);
    const int block = static_cast<int>(camera * .46f / 258.f);
    // Draw the nearer shopfronts and their street lamps.
    for (int i = -1; i < 7; ++i) {
        const auto seed = block + i + 2;
        const float x = i * 258.f - near;
        storefront(c, x, 298.f + static_cast<float>((seed * 37) % 87), seed, p, district);
        const float lamp = x + 239;
        c.box({lamp, 469, 5, 151}, p.shadow);
        c.disc({lamp + 2, 461}, 18, {255, 197, 113, 52});
        c.box({lamp - 5, 453, 15, 15}, p.trim);
        c.box({lamp - 8, 453, 21, 3}, p.shadow);
    }
    c.box({0, 606, viewWidth, 114}, blend(p.shadow, ink, .38f));
    for (float x = -std::fmod(camera * .47f, 61.f); x < viewWidth; x += 61)
        c.box({x, 611, 33, 3}, p.distance);
}
// Draw platform surfaces and distinguish hazardous terrain.
void drawPlatform(Canvas& c, Rect r, District district, bool hazard) {
    const auto& p = palette(district);
    // Draw spikes across the width of hazardous terrain.
    if (hazard) {
        for (float x = r.x; x < r.right(); x += 17) {
            const auto edge = std::min(x + 17, r.right());
            c.polygon({{x, r.bottom()}, {(x + edge) / 2, r.y}, {edge, r.bottom()}}, {241, 111, 112});
            c.polygon({{x + 2, r.bottom()}, {(x + edge) / 2, r.y + 6},
                       {(x + edge) / 2, r.bottom()}}, {255, 184, 142});
        }
        return;
    }
    c.box(r, p.floor);
    c.box({r.x, r.y, r.w, 8}, p.top);
    c.box({r.x, r.y + 8, r.w, 5}, ink);
    // Lay out the repeating masonry pattern on the platform face.
    for (float y = r.y + 27; y < r.bottom() - 4; y += 25) {
        c.box({r.x, y, r.w, 2}, blend(p.floor, ink, .44f));
        const float shift = static_cast<int>((y - r.y) / 25) % 2 ? 23.f : 0.f;
        for (float x = r.x + shift; x < r.right() - 6; x += 54)
            c.box({x, y - 8, 13, 2}, blend(p.floor, p.top, .26f));
    }
}
// Draw the current player pose, using shapes when sprite art is unavailable.
void drawPlayer(Canvas& c, Rect b, float age, int facing, bool flash,
                bool grounded, bool running, WeaponSlot weapon, float swing, std::string_view clip, float time) {
    const auto center = b.center();
    const float phase = grounded && running ? std::sin(age * 24) : 0;
    const Rect spriteArea{center.x - 53, b.bottom() - 74, 106, 74};
    const bool hasSprite = c.animatedSprite("player", clip, spriteArea, time, facing < 0, flash);
    // Construct the player from shapes when its animated sprite is missing.
    if (!hasSprite) {
        if (clip == "death") {
            c.box({b.x - 10, b.bottom() - 16, b.w + 20, 15}, ink);
            c.box({b.x + 3, b.bottom() - 13, b.w - 6, 9}, {65, 180, 181});
            return;
        }
        const Color jacket = flash ? Color{255, 251, 232} : Color{65, 180, 181};
        const Color scarf = flash ? cream : Color{246, 102, 99};
        const float y = b.y + (grounded ? std::abs(phase) * 2 : -2);
        c.box({b.x + 5, y + 21, 30, 32}, ink);
        c.box({b.x + 8, y + 26, 24, 19}, jacket);
        c.box({b.x + 10, y + 30, 4, 13}, {151, 224, 186});
        c.box({b.x + 5, b.bottom() - 11 + phase * 4, 14, 11}, ink);
        c.box({b.x + 23, b.bottom() - 11 - phase * 4, 14, 11}, ink);
        c.box({b.x + 5, b.bottom() - 4 + phase * 4, 14, 4}, cream);
        c.box({b.x + 23, b.bottom() - 4 - phase * 4, 14, 4}, cream);
        c.box({b.x + 6, y + 4, 29, 25}, ink);
        c.box({b.x + 10, y + 10, 22, 14}, {237, 160, 117});
        c.box({b.x + 3, y + 1, 34, 9}, ink);
        c.box({b.x + 5, y - 2, 30, 7}, {255, 222, 153});
        c.box({center.x + facing * 6 - 2, y + 14, 4, 5}, ink);
        c.box({b.x + 5, y + 23, 30, 5}, scarf);
        c.polygon({{center.x - facing * 11, y + 23}, {center.x - facing * 27, y + 20 + phase * 4},
                   {center.x - facing * 24, y + 28}, {center.x - facing * 8, y + 29}}, scarf);
    }
    if (clip == "death") return;
    const float recoil = weapon == WeaponSlot::Gun ? std::max(0.f, swing - .08f) * 57.f : 0.f;
    const float hand = center.x + facing * (16 + (swing > 0 ? 10 : 0) - recoil);
    const float y = b.y + 39;
    if (!hasSprite) c.box({hand - 5, y - 4, 10, 10}, cream);
    // Place the selected weapon at the player's hand.
    if (weapon == WeaponSlot::Gun) {
        if (!c.sprite("weapons/lotus_gun", {hand + (facing < 0 ? -38.f : -8.f), y - 17, 48, 27}, 0, facing < 0, false)) {
            const float x = hand + (facing < 0 ? -34.f : -7.f);
            c.box({x, y - 12, 40, 14}, ink);
            c.box({x + 2, y - 10, 36, 10}, amber);
            c.text({x + 5, y - 9}, "LOTUS", 8, copper);
            c.box({hand - 2, y, 6, 8}, copper);
        }
    } else if (weapon == WeaponSlot::Knife) {
        const float tip = hand + facing * 29;
        if (!c.sprite("weapons/knife", {std::min(hand, tip) - 5, y - (swing > 0 ? 21.f : 13.f), 35, 21},
                      0, facing < 0, false)) {
            c.polygon({{hand, y - 4}, {tip, y - (swing > 0 ? 15.f : 1.f)}, {hand, y + 5}}, {234, 244, 216});
            c.box({hand - 4, y - 5, 9, 10}, copper);
        }
    } else if (weapon == WeaponSlot::Bomb) {
        if (!c.sprite("items/bomb", {hand + facing * 8 - 14, y - 22, 28, 28}, 0, false, false)) {
            c.disc({hand + facing * 8, y - 5}, 11, copper);
            c.box({hand + facing * 8 - 9, y - 9, 18, 7}, cream);
            c.text({hand + facing * 8 - 8, y - 8}, "Nutella", 3, copper);
        }
    }
}
namespace {
// Position dessert details relative to the enemy's body.
struct DessertPainter {
    Canvas& c;
    Rect b;
    Color green;
    // Draw a rectangular detail in the enemy's local coordinates.
    void block(float x, float y, float w, float h, Color color) const {
        c.box({b.x + x * b.w, b.y + y * b.h, w * b.w, h * b.h}, color);
    }
    // Draw a round detail in the enemy's local coordinates.
    void oval(float x, float y, float radius, Color color) const {
        c.disc({b.x + x * b.w, b.y + y * b.h}, radius * b.w, color);
    }
    // Shade the enemy body to give its edge depth.
    void bevel() const {
        block(.02f, .16f, .96f, .76f, ink);
        block(.10f, .19f, .80f, .66f, green);
    }
};
// Paint the jar's identifying details.
void jar(const DessertPainter& d) {
    d.bevel();
    d.block(.18f, 0, .64f, .19f, ink);
    d.block(.17f, .045f, .66f, .095f, cream);
    d.block(.06f, .30f, .88f, .40f, cream);
    d.block(.14f, .35f, .72f, .29f, d.green);
    d.block(.14f, .73f, .09f, .13f, mint);
}
// Paint Ashtota's identifying details.
void ashtota(const DessertPainter& d) {
    d.oval(.50f, .43f, .47f, ink);
    d.oval(.50f, .40f, .40f, cream);
    d.oval(.34f, .36f, .22f, d.green);
    d.oval(.64f, .34f, .22f, mint);
    d.block(.06f, .56f, .88f, .30f, ink);
    d.block(.14f, .59f, .72f, .25f, d.green);
    d.block(.19f, .79f, .61f, .07f, copper);
}
// Paint Konafa's identifying details.
void konafa(const DessertPainter& d) {
    d.bevel();
    d.block(.07f, .13f, .86f, .20f, copper);
    for (int i = 0; i < 6; ++i)
        d.block(.11f + i * .13f, (i % 2 == 0) ? .11f : .17f, .10f, .15f, amber);
    d.block(.11f, .71f, .78f, .09f, copper);
}
// Paint the croissant's identifying details.
void croissant(const DessertPainter& d) {
    for (int i = 0; i < 5; ++i) {
        const float y = .35f + std::abs(i - 2) * .15f;
        d.oval(.20f + i * .15f, y, .20f, ink);
        d.oval(.20f + i * .15f, y, .16f, i % 2 == 0 ? d.green : amber);
    }
    d.block(.30f, .40f, .40f, .26f, d.green);
}
// Paint the ice cream's identifying details.
void icecream(const DessertPainter& d) {
    const auto b = d.b;
    d.c.polygon({{b.x + .06f * b.w, b.y + .53f * b.h}, {b.right() - .06f * b.w, b.y + .53f * b.h},
        {b.x + .5f * b.w, b.bottom()}}, ink);
    d.c.polygon({{b.x + .16f * b.w, b.y + .56f * b.h}, {b.right() - .16f * b.w, b.y + .56f * b.h},
        {b.x + .5f * b.w, b.bottom() - .09f * b.h}}, amber);
    d.oval(.50f, .37f, .48f, ink);
    d.oval(.50f, .34f, .42f, d.green);
    d.oval(.34f, .22f, .10f, mint);
    d.block(.68f, .48f, .13f, .14f, d.green);
}
// Paint the chocolate enemy's identifying details.
void dubai(const DessertPainter& d) {
    d.bevel();
    d.block(.07f, .15f, .33f, .73f, copper);
    d.block(.09f, .20f, .25f, .65f, plum);
    d.block(.10f, .44f, .24f, .045f, ink);
    d.block(.10f, .66f, .24f, .045f, ink);
    d.block(.42f, .19f, .49f, .10f, mint);
    d.block(.61f, .70f, .23f, .14f, cream);
}
// Paint the boss's identifying details.
void king(const DessertPainter& d) {
    d.bevel();
    d.block(.07f, .24f, .87f, .61f, d.green);
    d.block(.16f, .14f, .68f, .14f, amber);
    for (int i = 0; i < 3; ++i) {
        d.block(.16f + i * .27f, .04f - .03f * (i % 2), .14f, .16f, cream);
        d.block(.20f + i * .27f, .135f, .06f, .047f, plum);
    }
    d.block(.04f, .65f, .92f, .16f, plum);
    d.block(.42f, .67f, .16f, .13f, amber);
}
}
// Draw the dessert animation or use the shape painter for this enemy.
void drawDessert(Canvas& c, std::string_view art, Rect body, float age, int facing, bool flash,
                 std::string_view clip, float time) {
    const float scale = art == "king" ? body.h / 145.f : std::max(.85f, body.h / (art == "icecream" ? 73.f : 63.f));
    const float spriteHeight = (art == "king" ? 152.f : 78.f) * scale;
    const float spriteWidth = (art == "king" ? 212.f : 100.f) * scale;
    const Rect area{body.center().x - spriteWidth / 2, body.bottom() - spriteHeight, spriteWidth, spriteHeight};
    if (c.animatedSprite(art, clip, area, time < 0 ? age : time, facing < 0, flash)) return;
    // Adjust the fallback body for the death pose.
    if (clip == "death") {
        const auto fraction = std::max(.18f, 1.f - time * 2.1f);
        body.y += body.h * (1.f - fraction);
        body.h *= fraction;
    }
    const float bounce = std::sin(age * (art == "king" ? 5 : 11)) * (art == "king" ? 2.f : 2.4f);
    body.y += bounce;
    using Painter = void (*)(const DessertPainter&);
    // Associate a dessert's appearance with its drawing routine.
    struct Style { std::string_view id; Painter painter; };
    static constexpr std::array<Style, 7> styles{{
        {"jar", jar}, {"ashtota", ashtota}, {"konafa", konafa}, {"croissant", croissant},
        {"icecream", icecream}, {"dubai", dubai}, {"king", king}
    }};
    const DessertPainter d{c, body, flash ? cream : leaf};
    if (art != "icecream") {
        d.block(.18f, .83f, .22f, .16f, ink);
        d.block(.60f, .83f, .22f, .16f, ink);
        d.block(.20f, .93f, .17f, .055f, mint);
        d.block(.62f, .93f, .16f, .055f, mint);
    }
    for (const auto& style : styles) if (art == style.id) style.painter(d);
    const float x = .44f + facing * .063f + (art == "dubai" ? .18f : 0);
    d.block(x - .16f, .36f, .11f, .10f, ink);
    d.block(x + .10f, .36f, .11f, .10f, ink);
    d.block(x - .18f, .33f, .16f, .041f, ink);
    d.block(x + .075f, .33f, .16f, .041f, ink);
    d.block(x - .11f, .39f, .045f, .040f, cream);
    d.block(x + .15f, .39f, .045f, .040f, cream);
    d.block(x - .045f, .51f, .16f, .045f, ink);
}
}
