#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace turtle {

using namespace std;

struct Move;
struct Turn;
struct Pen;
struct Repeat;

class Visitor {
public:
    virtual ~Visitor() = default;
    virtual void visit(const Move&) = 0;
    virtual void visit(const Turn&) = 0;
    virtual void visit(const Pen&) = 0;
    virtual void visit(const Repeat&) = 0;
};

class Command {
public:
    explicit Command(size_t sourceLine) : line(sourceLine) {
    }

    virtual ~Command() = default;
    virtual void accept(Visitor&) const = 0;

    const size_t line;
};

using Program = vector<unique_ptr<const Command>>; // so now one list can hold different kinds of commands

struct Move final : Command {
    Move(size_t line, double units) : Command(line), distance(units) {
    }

    void accept(Visitor& visitor) const override {
        visitor.visit(*this); // This will be a move here, so it picks visit(Move)
    }

    const double distance;
};

struct Turn final : Command {
    Turn(size_t line, double angle) : Command(line), degrees(angle) {
    }

    void accept(Visitor& visitor) const override {
        visitor.visit(*this);
    }

    const double degrees;
};

struct Pen final : Command {
    Pen(size_t line, bool isDown) : Command(line), down(isDown) {
    }

    void accept(Visitor& visitor) const override {
        visitor.visit(*this);
    }

    const bool down;
};

struct Repeat final : Command {
    Repeat(size_t line, unsigned times, Program commands): Command(line), count(times), body(move(commands)) {
    }

    void accept(Visitor& visitor) const override {
        visitor.visit(*this);
    }

    const unsigned count;
    const Program body; // Keeping one copy of the commands inside the loop.
};

} 