#include "interpreter.h"
#include <cmath>
#include <stdexcept>
#include <string>

namespace turtle {

using namespace std;

namespace {

runtime_error atLine(size_t line, const string& error) {
    return runtime_error("Line " + to_string(line) + ": " + error);
}

class WalkingVisitor : public Visitor {
public:
    void walk(const Program& program) {
        for (const auto& command : program) {
            if (++visits > 20000) { // so it will stop really big repeats from keeping the app busy forever.
                throw atLine(command->line, "Program exceeds 20000 command visits.");
            }

            command->accept(*this); // this should allow the command pick which visit function to call.
        }
    }

    void visit(const Repeat& repeat) final {
        if (repeat.body.empty()) {
            return;
        }

        for (unsigned iteration = 0; iteration < repeat.count; ++iteration) {
            walk(repeat.body); // so it goes through the same block each time around the loop.
        }
    }

private:
    size_t visits = 0;
};

class SteppingVisitor final : public WalkingVisitor {
public:
    using WalkingVisitor::visit;

    explicit SteppingVisitor(Turtle& turtle) : target(turtle) {
    }

    void visit(const Move& move) override {
        try {
            target.move(move.distance);
        } catch (const runtime_error& error) {
            throw atLine(move.line, error.what());
        }

        record(move);
    }

    void visit(const Turn& turn) override {
        target.turn(turn.degrees);
        record(turn);
    }

    void visit(const Pen& pen) override {
        target.setPenDown(pen.down);
        record(pen);
    }

    vector<Step> takeSteps() {
        return move(steps);
    }

private:
    Turtle& target;
    vector<Step> steps;

    void record(const Command& command) {
        steps.push_back({command.line, target.save()}); // so window can show line number later so save 
    }
};

class DistanceVisitor final : public WalkingVisitor {
public:
    using WalkingVisitor::visit;

    void visit(const Move& move) override {
        try {
            pose.move(move.distance);
            total += abs(move.distance); // because going backward still adds to how far we went.

            if (!isfinite(total)) {
                throw runtime_error("Total distance exceeds the numeric range.");
            }
        } catch (const runtime_error& error) {
            throw atLine(move.line, error.what());
        }
    }

    void visit(const Turn& turn) override {
        pose.turn(turn.degrees);
    }

    void visit(const Pen& pen) override {
        pose.penDown = pen.down;
    }

    DistanceResult result() const {
        return {
            total,
            hypot(pose.position.x, pose.position.y), // This will be the straight line back to the start.
            pose
        };
    }

private:
    Pose pose;
    double total = 0;
};

} 
Trace::Trace(Memento initial, vector<Step> steps): initial(move(initial)), steps(move(steps)) {
}

const Memento& Trace::stateAt(size_t index) const {
    return index == 0 ? initial : steps.at(index - 1).state; // Frame zero is outside the step list.
}

size_t Trace::sourceLineAt(size_t index) const {
    return index == 0 ? 0 : steps.at(index - 1).sourceLine;
}

Playback::Playback(Trace trace) : trace(move(trace)) {
}

void Playback::next() {
    if (index < size()) {
        ++index;
    }
}

void Playback::previous() {
    if (index > 0) {
        --index;
    }
}

void Playback::reset() {
    index = 0;
}

void Playback::finish() {
    index = size();
}

Trace execute(const Program& program, Turtle& turtle) {
    const auto initial = turtle.save();
    SteppingVisitor visitor(turtle);

    try {
        visitor.walk(program);
        return {initial, visitor.takeSteps()};
    } catch (...) {
        turtle.restore(initial); // so it should put the turtle back if we got partway through and hit an error.
        throw;
    }
}

DistanceResult measureDistance(const Program& program) {
    DistanceVisitor visitor;

    visitor.walk(program);

    return visitor.result();
}

}