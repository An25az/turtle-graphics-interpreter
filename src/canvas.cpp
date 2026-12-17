#include "canvas.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace turtle {

using namespace std;

Canvas::Canvas(const Trace& trace, vector<Stroke> path) : strokes(move(path)) {
    if (trace.stateAt(trace.size()).strokeCount() != strokes.size()) {
        throw invalid_argument("The stroke path does not match the execution trace.");
    }

    for (size_t i = 0; i <= trace.size(); ++i) {
        const Point position = trace.stateAt(i).pose().position;

        extentX = max(extentX, abs(position.x));
        extentY = max(extentY, abs(position.y));
    }

    for (const auto& stroke : strokes) { // so i will include any lines that were already there before this run.
        extentX = max({extentX, abs(stroke.from.x), abs(stroke.to.x)});
        extentY = max({extentY, abs(stroke.from.y), abs(stroke.to.y)});
    }
}

void Canvas::paint(SDL_Renderer& renderer, const Memento& frame, size_t step,size_t totalSteps) const {
    int width = 0;
    int height = 0;

    if (SDL_GetRendererOutputSize(&renderer, &width, &height) != 0 || width < 1 || height < 1) {
        return;
    }

    const int centerX = width / 2;
    const int centerY = height / 2;

    const double scale = min(
        max(1, centerX - 28) / extentX,
        max(1, centerY - 28) / extentY
    ); // Using the same scale for x and y so a square stays square.

    const auto screenX = [=](double x) {
        return centerX + static_cast<int>(lround(x * scale));
    };

    const auto screenY = [=](double y) {
        return centerY - static_cast<int>(lround(y * scale)); // Screen y goes down, so i flip it here.
    };

    SDL_SetRenderDrawColor(&renderer, 247, 251, 250, 255);
    SDL_RenderClear(&renderer);

    SDL_SetRenderDrawColor(&renderer, 212, 224, 225, 255);
    SDL_RenderDrawLine(&renderer, 0, centerY, width, centerY);
    SDL_RenderDrawLine(&renderer, centerX, 0, centerX, height);

    SDL_SetRenderDrawColor(&renderer, 15, 112, 91, 255);

    for (size_t i = 0; i < frame.strokeCount(); ++i) { // Only drawing the lines i had at this step.
        const auto& line = strokes.at(i);

        SDL_RenderDrawLine(
            &renderer,
            screenX(line.from.x), screenY(line.from.y),
            screenX(line.to.x), screenY(line.to.y)
        );
    }

    const auto& pose = frame.pose();
    const int turtleX = screenX(pose.position.x);
    const int turtleY = screenY(pose.position.y);
    const double angle = pose.heading * 0.017453292519943295769;
    const double cosine = cos(angle);
    const double sine = sin(angle);

    const auto marker = [&](int x, int y) { // need to rotate the little arrow to match the turtle's heading.
        return SDL_Point{
            turtleX + static_cast<int>(lround(x * cosine - y * sine)),
            turtleY - static_cast<int>(lround(x * sine + y * cosine))
        };
    };

    const SDL_Point arrow[]{
        marker(12, 0),
        marker(-8, 7),
        marker(-5, 0),
        marker(-8, -7),
        marker(12, 0)
    };

    SDL_SetRenderDrawColor(&renderer, 174, 66, 28, 255);
    SDL_RenderDrawLines(&renderer, arrow, 5);

    if (pose.penDown) { // i put a line inside the arrow when the pen is down.
        SDL_RenderDrawLine(&renderer, turtleX, turtleY, arrow[0].x, arrow[0].y);
    }

    SDL_SetRenderDrawColor(&renderer, 218, 233, 231, 255);
    const SDL_Rect track{0, height - 5, width, 5};
    SDL_RenderFillRect(&renderer, &track);

    if (totalSteps > 0) { // so that i can skip progress math when there are no steps.
        SDL_SetRenderDrawColor(&renderer, 15, 112, 91, 255);

        const SDL_Rect progress{
            0,
            height - 5,
            static_cast<int>(width * (static_cast<double>(step) / static_cast<double>(totalSteps))),
            5
        };

        SDL_RenderFillRect(&renderer, &progress);
    }
}

} 