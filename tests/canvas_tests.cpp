#define SDL_MAIN_HANDLED
#include "canvas.h"
#include "mock_turtle.h"
#include "parser.h"
#include <SDL.h>
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
using namespace std;
using namespace turtle;

void require(bool condition, const char* description) {
    if (!condition) {
        throw runtime_error(description);
    }
}

size_t pixelsOfColor(SDL_Renderer& renderer, SDL_PixelFormat& format, SDL_Rect area,Uint8 red, Uint8 green, Uint8 blue) {
    const auto color = SDL_MapRGB(&format, red, green, blue); // to match the format the renderer uses.
    vector<Uint32> pixels(static_cast<size_t>(area.w) * area.h);

    require(SDL_RenderReadPixels(&renderer, &area, format.format, pixels.data(), area.w * sizeof(Uint32)) == 0,SDL_GetError());

    return static_cast<size_t>(count(pixels.begin(), pixels.end(), color));
}

void verifyRendering() {
    using SurfacePtr = unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)>;
    using RendererPtr = unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;

    SurfacePtr surface(SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_ARGB8888),SDL_FreeSurface); //this should allow to draw into memory so the test can run without a window.

    require(surface != nullptr, SDL_GetError());

    RendererPtr renderer(SDL_CreateSoftwareRenderer(surface.get()),SDL_DestroyRenderer);

    require(renderer != nullptr, SDL_GetError());

    MockTurtle mock;
    const auto dryTrace = execute(parse("PENUP FORWARD 100"), mock);
    Canvas dryCanvas(dryTrace, {}); // through this the turtle moves, but no ink to pass in.

    dryCanvas.paint(*renderer, dryTrace.stateAt(dryTrace.size()), dryTrace.size(), dryTrace.size());

    require(pixelsOfColor(*renderer, *surface->format, {321, 220, 300, 40}, 174, 66, 28) > 10,"The mock turtle's saved position paints a marker to the right of the origin");

    require( pixelsOfColor(*renderer, *surface->format, {0, 0, 640, 475}, 15, 112, 91) == 0,"The mock's pen up playback leaves no ink");

    MockTurtle northMock;
    const auto northTrace = execute(parse("PENUP LEFT 90 FORWARD 80"), northMock);
    Canvas northCanvas(northTrace, {});

    northCanvas.paint(*renderer, northTrace.stateAt(3), 3, 3);

    require(pixelsOfColor(*renderer, *surface->format, {308, 0, 25, 55}, 174, 66, 28) > 10,"Positive world y renders above the center of the canvas");

    DrawingTurtle real;
    auto trace = execute(parse("FORWARD 100 LEFT 90 FORWARD 100"), real);
    Canvas canvas(trace, real.path());
    Playback playback(move(trace));

    const auto ink = [&] {
        canvas.paint(*renderer, playback.current(), playback.position(), playback.size());

        return pixelsOfColor(*renderer, *surface->format, {0, 0, 640, 475}, 15, 112, 91); 
    };

    require(ink() == 0, "Frame zero has no trail");

    playback.next();
    const auto first = ink();
    require(first > 100, "First frame renders the horizontal stroke");

    playback.finish();
    require(ink() > first * 1.8, "Both strokes are visible in the final frame");

    playback.previous();
    require(ink() == first, "Previous hides the last stroke");

    playback.reset();
    require(ink() == 0, "Reset hides all strokes");
}

}

int main() {
    SDL_SetMainReady();

    if (SDL_Init(0) != 0) {
        cerr << SDL_GetError() << '\n';
        return 1;
    }

    int status = 0;

    try {
        verifyRendering();
        cout << "PASS: SDL2 off screen rendering and playback\n";
    } catch (const exception& error) {
        cerr << "FAIL: " << error.what() << '\n';
        status = 1;
    }

    SDL_Quit();

    return status;
}