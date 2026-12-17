#pragma once

#include "turtle.h"

namespace turtle {

class MockTurtle final : public Turtle {
protected:
    void draw(Stroke) override {
        // the shared Turtle logic should update pose and stroke count while this hook skips drawing.
    }
};

} 
