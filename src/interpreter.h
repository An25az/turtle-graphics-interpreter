#pragma once
#include "ast.h"
#include "turtle.h"

namespace turtle {

using namespace std;

struct Step {
    size_t sourceLine;
    Memento state; // to show what the turtle looked like after this command.
};

class Trace {
public:
    Trace(Memento initial, vector<Step> steps);

    size_t size() const {
        return steps.size();
    }

    const Memento& stateAt(size_t index) const;
    size_t sourceLineAt(size_t index) const;

private:
    Memento initial;
    vector<Step> steps;
};

class Playback {
public:
    explicit Playback(Trace trace);

    void next();
    void previous();
    void reset();
    void finish();

    size_t position() const {
        return index;
    }

    size_t size() const {
        return trace.size();
    }

    size_t sourceLine() const {
        return trace.sourceLineAt(index);
    }

    const Memento& current() const {
        return trace.stateAt(index);
    }

private:
    Trace trace;
    size_t index = 0; // Step zero is before anything moves.
};

struct DistanceResult {
    double totalDistance = 0;
    double netDisplacement = 0; // How far we ended up from the start.
    Pose finalPose;
};

Trace execute(const Program& program, Turtle& turtle);
DistanceResult measureDistance(const Program& program);

}