#include "config.h"
#include "drawing.h"
#include "icon_geometry.h"
#include "raylib.h"
#include "raymath.h"
#include <array>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct IconSize {
    int points;
    int pixel_density;
};

constexpr std::array<IconSize, 10> ICONSET_SIZES = {
    {{16, 1}, {16, 2}, {32, 1}, {32, 2}, {128, 1},
     {128, 2}, {256, 1}, {256, 2}, {512, 1}, {512, 2}}};

std::string iconsetFileName(IconSize size) {
    std::string name = "icon_" + std::to_string(size.points) + "x" +
                       std::to_string(size.points);
    if (size.pixel_density > 1)
        name += "@" + std::to_string(size.pixel_density) + "x";
    return name + ".png";
}

std::vector<Vector2> rotated(std::vector<Vector2> points, float angle) {
    for (Vector2 &p : points)
        p = Vector2Rotate(p, angle);
    return points;
}

// drawShark has no offset of its own, so the spine moves by the placement's
// offset in meters.
SharkBody placedShark(const std::vector<Vector2> &spine,
                      IconPlacement placement) {
    SharkBody body;
    Vector2 shift = placement.offset / placement.scale;
    for (Vector2 p : spine)
        body.spine.push_back(p + shift);
    return body;
}

Image renderIcon(const std::vector<Vector2> &spine, int pixels,
                 const IconLookParams &look) {
    int side = pixels * look.supersampling;
    float side_f = (float)side;
    BodyShape shape = buildBodyShape(spine, SHARK_BODY.length);
    IconPlacement placement = fitToIcon(shape, side_f, look.shark_margin * side_f);
    ViewParams view = {.window_width = side,
                       .window_height = side,
                       .meters_per_pixel = 1.0f / placement.scale};

    RenderTexture2D target = LoadRenderTexture(side, side);
    BeginTextureMode(target);
    ClearBackground(BLANK);
    float inset = look.tile_inset * side_f;
    DrawRectangleRounded({inset, inset, side_f - 2 * inset, side_f - 2 * inset},
                         look.tile_roundness, 64, look.background);
    drawShark(placedShark(spine, placement), SHARK_BODY.length, SHARK_LOOK,
              view);
    EndTextureMode();

    Image image = LoadImageFromTexture(target.texture);
    UnloadRenderTexture(target);
    ImageFlipVertical(&image);
    ImageResize(&image, pixels, pixels);
    return image;
}

} // namespace

int main(int argc, char **argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: icon_tool <out.iconset> <out.icns>\n");
        return 2;
    }
    fs::path iconset = argv[1];
    fs::path icns = argv[2];
    fs::create_directories(iconset);

    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(64, 64, "Fishes icon tool");

    std::vector<Vector2> spine =
        rotated(iconSpine(SHARK_BODY.node_count, SHARK_BODY.length,
                          ICON_LOOK.curve_depth),
                ICON_LOOK.rotation);
    bool written = true;
    for (IconSize size : ICONSET_SIZES) {
        Image image =
            renderIcon(spine, size.points * size.pixel_density, ICON_LOOK);
        std::string path = (iconset / iconsetFileName(size)).string();
        written = ExportImage(image, path.c_str()) && written;
        UnloadImage(image);
    }
    CloseWindow();
    if (!written)
        return 1;

    std::string command = "iconutil -c icns -o '" + icns.string() + "' '" +
                          iconset.string() + "'";
    return std::system(command.c_str()) == 0 ? 0 : 1;
}
