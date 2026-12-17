#define SDL_MAIN_HANDLED
#include "canvas.h"
#include "parser.h"
#include <SDL.h>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {

using namespace std;
using namespace turtle;

struct SdlSession {
    SdlSession() {
        SDL_SetMainReady(); // We are using our own main function.

        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
            throw runtime_error(SDL_GetError());
        }
    }

    ~SdlSession() {
        SDL_Quit(); 
    }
};

struct View {
    string name;
    DistanceResult distances;
    Canvas canvas;
    Playback playback;

    View(string name, const Program& program): View(move(name), measureDistance(program), draw(program)) {
    }

private:
    struct Drawing {
        Trace trace;
        vector<Stroke> path;
    };

    static Drawing draw(const Program& program) {
        DrawingTurtle turtle;
        auto trace = execute(program, turtle); // so to save the states before we start playing them.

        return {move(trace), turtle.path()};
    }

    View(string name, DistanceResult distances, Drawing drawing): name(move(name)),distances(distances),canvas(drawing.trace, move(drawing.path)),playback(move(drawing.trace)) {
    }
};

View load(const filesystem::path& path) {
    return View(path.filename().u8string(), parseFile(path));
}

string title(const View& view, bool running) {
    const auto& playback = view.playback;
    const auto& pose = playback.current().pose();

    ostringstream text;
    text << setprecision(5) << "Turtle Graphics | " << view.name << " | Step "<< playback.position() << '/' << playback.size();

    if (playback.sourceLine() > 0) { // cause there is no command line to show at step zero.
        text << " (line " << playback.sourceLine() << ')';
    }

    text << " | (" << pose.position.x << ", " << pose.position.y << "), "<< pose.heading << " deg, pen " << (pose.penDown ? "down" : "up") << " | Travel " << view.distances.totalDistance<< " | Net " << view.distances.netDisplacement;

    if (running) {
        text << " | Running";
    }

    return text.str();
}

void printSummary(const DistanceResult& result) {
    const auto& pose = result.finalPose;

    cout << setprecision(12)<< "Total distance: " << result.totalDistance << '\n'<< "Net displacement: " << result.netDisplacement << '\n'<< "Final position: (" << pose.position.x << ", " << pose.position.y << ")\n"<< "Final heading: " << pose.heading << " degrees\n"<< "Pen: " << (pose.penDown ? "down" : "up") << '\n';
}

bool handleKey(SDL_Keycode key, Playback& playback, bool& running) {
    switch (key) {
        case SDLK_ESCAPE:
            return false;

        case SDLK_SPACE:
            if (playback.position() == playback.size() && playback.size() > 0) {
                playback.reset(); // Space will help start it over if we already reached the end.
            }

            running = playback.size() > 0 && !running;
            return true;

        case SDLK_LEFT:
            playback.previous();
            break;

        case SDLK_RIGHT:
            playback.next();
            break;

        case SDLK_HOME:
        case SDLK_r:
            playback.reset();
            break;

        case SDLK_END:
        case SDLK_f:
            playback.finish();
            break;

        default:
            return true;
    }

    running = false; 
    return true;
}

void runWindow(View view) {
    const SdlSession session;

    const unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Turtle Graphics", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 620, SDL_WINDOW_RESIZABLE),SDL_DestroyWindow);

    if (!window) {
        throw runtime_error(SDL_GetError());
    }

    const unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_SOFTWARE),
        SDL_DestroyRenderer
    );

    if (!renderer) {
        throw runtime_error(SDL_GetError());
    }

    cout << "Left/Right: previous/next | Space: run/pause | R: reset | F: finish | Esc: quit\n"<< "Drop a .turtle or .txt file into the window to load another program.\n";

    printSummary(view.distances);

    bool running = false;
    bool open = true;
    bool dirty = true;
    auto lastTick = SDL_GetTicks64();

    while (open) {
        SDL_Event event;

        while (open && SDL_PollEvent(&event)) { // to Check for keys, file drops, and window changes.
            if (event.type == SDL_QUIT) {
                open = false;
            } else if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                open = handleKey(event.key.keysym.sym, view.playback, running);
                lastTick = SDL_GetTicks64();
                dirty = true;
            } else if (event.type == SDL_WINDOWEVENT) {
                dirty = true;
            } else if (event.type == SDL_DROPFILE) {
                const unique_ptr<char, decltype(&SDL_free)> file(
                    event.drop.file, SDL_free
                ); // SDL gave this path, so using SDL to free it.

                running = false;

                if (file) {
                    try {
                        view = load(filesystem::u8path(file.get())); // Keep the old drawing if the new file fails.
                        printSummary(view.distances);
                    } catch (const exception& error) {
                        cerr << "Could not load program: " << error.what() << '\n';

                        SDL_ShowSimpleMessageBox(
                            SDL_MESSAGEBOX_ERROR, "Could not load program",
                            error.what(), window.get()
                        );
                    }
                }

                dirty = true;
            }
        }

        const auto now = SDL_GetTicks64();

        if (running && now - lastTick >= 170) { //need to wait a bit between steps so i  can actually see them.
            view.playback.next();
            running = view.playback.position() < view.playback.size();
            lastTick = now;
            dirty = true;
        }

        if (open && dirty) { // to redraw when something on screen changed.
            SDL_SetWindowTitle(window.get(), title(view, running).c_str());

            view.canvas.paint(
                *renderer, view.playback.current(),
                view.playback.position(), view.playback.size()
            );

            SDL_RenderPresent(renderer.get());
            dirty = false;
        }

        if (open) {
            SDL_Delay(10);
        }
    }
}

} 

int main(int argc, char* argv[]) {
    try {
        const string_view option = argc > 1 ? argv[1] : "";

        if (argc == 3 && option == "--summary") { 
            printSummary(measureDistance(parseFile(filesystem::path(argv[2]))));
            return 0;
        }

        if ((argc == 2 && option == "--help") || argc > 2 || option == "--summary") {
            cout << "Usage: turtle_graphics [program.turtle]\n"<< "       turtle_graphics --summary program.turtle\n";

            return option == "--help" && argc == 2 ? 0 : 2;
        }

        if (argc == 2) {
            runWindow(load(filesystem::path(argv[1])));
        } else {
            runWindow(View("square.turtle", parse("REPEAT 4 { FORWARD 100 LEFT 90 }"))); // so will use the square when no file is given.
        }

        return 0;
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}