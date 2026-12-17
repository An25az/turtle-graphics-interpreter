#pragma once
#include <cstddef>
#include <memory>
#include <vector>

namespace turtle {

using namespace std;

struct Point {
    double x = 0;
    double y = 0;
};

struct Pose {
    Point position;
    double heading = 0;
    bool penDown = true; //ready to draw

    void move(double distance);
    void turn(double degrees);
};

struct Stroke {
    Point from;
    Point to;
};

class Turtle;

class Memento final {
public:
    const Pose& pose() const {
        return savedPose;
    }

    size_t strokeCount() const {
        return count;
    }

private:
    friend class Turtle; // so Turtle can fill in the private parts of the shot 

    Memento(shared_ptr<const int> owner, Pose pose, size_t count,shared_ptr<const void> drawing);

    shared_ptr<const int> owner;
    Pose savedPose;
    size_t count;
    shared_ptr<const void> drawing;
};

class Turtle {
public:
    Turtle() = default;
    virtual ~Turtle() = default;

    Turtle(const Turtle&) = delete; // because each turtle needs its own identity for saved states.
    Turtle& operator=(const Turtle&) = delete;

    void move(double distance);
    void turn(double degrees);
    void setPenDown(bool down);
    Memento save() const;
    void restore(const Memento& memento);

protected:
    virtual void draw(Stroke line) = 0; // The real turtle should keep the line and the mock can skip it.

    virtual shared_ptr<const void> saveDrawing() const {
        return {}; 
    }

    virtual void restoreDrawing(const shared_ptr<const void>&) {
    }

private:
    const shared_ptr<const int> identity = make_shared<const int>(0);
    Pose pose;
    size_t strokes = 0;
};

class DrawingTurtle final : public Turtle {
public:
    vector<Stroke> path() const;

protected:
    void draw(Stroke line) override;
    shared_ptr<const void> saveDrawing() const override;
    void restoreDrawing(const shared_ptr<const void>& state) override;

private:
    struct Trail {
        shared_ptr<vector<Stroke>> strokes; // need to share the lines so each snapshot avoids a full copy.
        size_t visible = 0; // for showing how many of those lines this state can see.
    };

    Trail trail{make_shared<vector<Stroke>>(), 0};
};

} 