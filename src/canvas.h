#pragma once
#include "interpreter.h"
#include <SDL.h>

namespace turtle {

using namespace std;

class Canvas {
public:
    Canvas(const Trace& trace, vector<Stroke> strokes);

    void paint(SDL_Renderer& renderer, const Memento& frame, size_t step,size_t totalSteps) const; // this is working with the window and the test image.

private:
    vector<Stroke> strokes;
    double extentX = 40; // so i can start with a bit of room around the turtle.
    double extentY = 40;
};

} 