#include "turtle.h"
#include <cmath>
#include <stdexcept>
#include <utility>

namespace turtle {

using namespace std;

void Pose::move(double distance) {
    constexpr double radiansPerDegree = 0.017453292519943295769;
    const double angle = heading * radiansPerDegree; // degree to radians
    const double cosine = heading == 90 || heading == 270 ? 0 : cos(angle); // to keep x exact when moving straight up or down.
    const double sine = heading == 0 || heading == 180 ? 0 : sin(angle); // Same  for y when going sideways.

    const Point next{
        position.x + distance * cosine,
        position.y + distance * sine
    };

    if (!isfinite(next.x) || !isfinite(next.y)) {
        throw runtime_error("Movement exceeds the numeric coordinate range.");
    }

    position = next;
}

void Pose::turn(double degrees) {
    if (!isfinite(degrees)) {
        throw runtime_error("Turn angle must be finite.");
    }

    heading = fmod(heading + fmod(degrees, 360.0), 360.0); 

    if (heading < 0) {
        heading += 360; // A right turn from 0 can go negative, so bring it back.
    }

    if (heading == 360 || heading == 0) {
        heading = 0;
    }
}

Memento::Memento(shared_ptr<const int> source, Pose pose, size_t size,shared_ptr<const void> state) : owner(move(source)), savedPose(pose), count(size), drawing(move(state)) {
}

void Turtle::move(double distance) {
    Pose next = pose;
    next.move(distance);

    if (pose.penDown && (pose.position.x != next.position.x || pose.position.y != next.position.y)) {
        draw({pose.position, next.position}); 
        ++strokes;
    }

    pose = next;
}

void Turtle::turn(double degrees) {
    pose.turn(degrees);
}

void Turtle::setPenDown(bool down) {
    pose.penDown = down;
}

Memento Turtle::save() const {
    return {identity, pose, strokes, saveDrawing()}; // Saving what i need to get back to this step.
}

void Turtle::restore(const Memento& memento) {
    if (memento.owner != identity) { 
        throw invalid_argument("The memento belongs to a different turtle.");
    }

    restoreDrawing(memento.drawing);
    pose = memento.savedPose;
    strokes = memento.count;
}

void DrawingTurtle::draw(Stroke line) {
    if (trail.visible < trail.strokes->size()) { 
        trail.strokes = make_shared<vector<Stroke>>(trail.strokes->begin(),trail.strokes->begin() + static_cast<ptrdiff_t>(trail.visible)
        );
    }

    trail.strokes->push_back(line);
    ++trail.visible;
}

shared_ptr<const void> DrawingTurtle::saveDrawing() const {
    return make_shared<const Trail>(trail); 
}

void DrawingTurtle::restoreDrawing(const shared_ptr<const void>& state) {
    trail = *static_pointer_cast<const Trail>(state);
}

vector<Stroke> DrawingTurtle::path() const {
    return {
        trail.strokes->begin(),
        trail.strokes->begin() + static_cast<ptrdiff_t>(trail.visible)
    };
}

} 