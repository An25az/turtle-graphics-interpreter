#include "interpreter.h"
#include "mock_turtle.h"
#include "parser.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace std;
using namespace turtle;

void require(bool condition, const string& description) {
    if (!condition) {
        throw runtime_error(description);
    }
}

void near(double actual, double expected, const string& description) {
    require(abs(actual - expected) < 1e-8, description + " expected " + to_string(expected) + ", got " + to_string(actual));
}

template <typename Action>
void expectError(const Action& action, const string& text) {
    try {
        action();
    } catch (const exception& error) {
        require(string(error.what()).find(text) != string::npos, error.what());
        return;
    }

    throw runtime_error("Expected error containing: " + text);
}

void square(const filesystem::path& examples) {
    const auto program = parseFile(examples / "square.turtle");
    require(program.size() == 1, "Square has one root command");

    const auto* repeat = dynamic_cast<const Repeat*>(program.front().get()); // because the square should still be one loop in the AST.
    require(repeat && repeat->count == 4 && repeat->body.size() == 2, "Square AST retains loop");

    MockTurtle mock;
    const auto trace = execute(program, mock);
    require(trace.size() == 8, "Square has eight primitive steps");

    const Point corners[]{
        {100, 0},
        {100, 100},
        {0, 100},
        {0, 0}
    };

    for (size_t i = 0; i < 4; ++i) {
        const auto actual = trace.stateAt(2 * i + 1).pose().position; // These even steps will just be turns.
        near(actual.x, corners[i].x, "Corner x");
        near(actual.y, corners[i].y, "Corner y");
    }

    require(trace.sourceLineAt(1) == 3 && trace.sourceLineAt(2) == 4, "Trace has source lines");
    near(trace.stateAt(2).pose().heading, 90, "Step two turns left");
    near(trace.stateAt(8).pose().heading, 0, "Square ends facing east");

    const auto result = measureDistance(program);
    near(result.totalDistance, 400, "Closed path distance");
    near(result.netDisplacement, 0, "Closed path displacement");
    require(mock.save().strokeCount() == 4, "Mock preserves four pen-down movements");
}

void nestedGeometry() {
    const auto program = parse(
        "\xef\xbb\xbfRePeAt 2{repeat 2{forward 1.5}} # after block\r\n"
        "repeat 0 { backward 100 }\r\nrepeat 2147483647{}\r\n"
        "left 450 right 45 forward +2e0"
    ); // Mixed up the formatting a bit so to see what the parser accepts.

    MockTurtle mock;
    const auto trace = execute(program, mock);
    require(trace.size() == 7, "Loop expansion and skipped zero/empty blocks");

    const auto result = measureDistance(program);
    near(result.totalDistance, 8, "Diagonal motion contributes its full length");
    near(result.finalPose.position.x, 6 + sqrt(2.0), "Cosine projection");
    near(result.finalPose.position.y, sqrt(2.0), "Sine projection");
    near(result.finalPose.heading, 45, "Heading wraps and uses both turns");
    near(measureDistance(parse("right 30")).finalPose.heading, 330, "Clockwise heading wraps");
    require(execute(parse("# empty"), mock).size() == 0, "Empty program");
}

void backwardAndPen(const filesystem::path& examples) {
    const auto program = parseFile(examples / "pen-and-backward.turtle");
    MockTurtle mock;
    DrawingTurtle real;

    const auto mockTrace = execute(program, mock);
    const auto realTrace = execute(program, real);
    require(mockTrace.size() == realTrace.size(), "Mock and drawing step counts");

    for (size_t i = 0; i <= mockTrace.size(); ++i) {
        const auto& a = mockTrace.stateAt(i);
        const auto& b = realTrace.stateAt(i);

        near(a.pose().position.x, b.pose().position.x, "Mock and drawing x");
        near(a.pose().position.y, b.pose().position.y, "Mock and drawing y");
        near(a.pose().heading, b.pose().heading, "Mock and drawing heading");
        require(a.pose().penDown == b.pose().penDown, "Mock and drawing pen state");
        require(a.strokeCount() == b.strokeCount(), "Mock and drawing stroke count");
    }

    const auto result = measureDistance(program);
    near(result.totalDistance, 130, "Reverse and pen-up travel are included");
    near(result.netDisplacement, 50, "Net straight-line distance");
    near(result.finalPose.position.x, 30, "Final x");
    near(result.finalPose.position.y, 40, "Final y");
    require(mockTrace.stateAt(2).strokeCount() == 0, "Pen-up move has no trail");

    const auto path = real.path();
    require(path.size() == 4, "Four nonzero pen-down movements");
    near(path.at(0).from.x, 50, "First stroke begins after pen-up move");
    near(path.at(0).to.x, 30, "First stroke travels backward");
}

void mementos() {
    DrawingTurtle real;
    auto trace = execute(parse("forward 10 left 90 forward 20"), real);

    const auto first = trace.stateAt(1);
    const auto final = trace.stateAt(3); 
    Playback playback(move(trace));

    playback.previous();
    require(playback.position() == 0 && playback.current().strokeCount() == 0, "Lower bound");

    playback.next();
    near(playback.current().pose().position.x, 10, "Next selects first snapshot");

    playback.finish();
    playback.next();
    require(playback.position() == 3 && playback.current().strokeCount() == 2, "Upper bound");

    playback.previous();
    near(playback.current().pose().heading, 90, "Reverse restores heading");
    require(playback.current().strokeCount() == 1, "Reverse shows one stroke");

    playback.reset();
    require(playback.position() == 0, "Reset returns to initial frame");

    real.restore(first);
    require(real.path().size() == 1, "Restore visible trail");

    real.move(5);
    near(real.path().back().to.x, 15, "Branch from saved state");

    real.restore(final);
    near(real.path().back().to.y, 20, "Old future snapshot retains its trail");

    MockTurtle mock;
    expectError([&] {
        mock.restore(final);
    }, "different turtle");
}

void zeroMovesAndTurns() {
    const auto program = parse("PENUP BACKWARD 0 RIGHT 720 PENDOWN FORWARD 0"); 
    MockTurtle mock;
    const auto trace = execute(program, mock);

    require(trace.size() == 5, "Zero moves and full turns still have their own steps");
    require(!trace.stateAt(3).pose().penDown, "Right turn preserves pen-up state");
    require(trace.stateAt(5).pose().penDown, "PENDOWN changes the saved pen state");
    require(trace.stateAt(5).strokeCount() == 0, "Zero-length moves leave no strokes");

    const auto result = measureDistance(program);
    near(result.totalDistance, 0, "Turns and zero moves contribute zero distance");
    near(result.netDisplacement, 0, "The turtle stays at the origin");
    near(result.finalPose.heading, 0, "Two full right turns end facing east");

    mock.restore(trace.stateAt(1));
    require(!mock.save().pose().penDown, "Restoring a memento restores its pen state");
}

void diagnostics() {
    expectError([] {parse("# comment\r\nFLY 10");  }, "Line 2, column 1");

    expectError([] {parse("forward");}, "distance");

    expectError([] { parse("backward -1");}, "nonnegative");

    expectError([] {parse("left nan");}, "finite");

    expectError([] { parse("left 1e309"); }, "finite");

    expectError([] {parse("forward 0x1p2"); }, "distance");

    expectError([] { parse("PENDOWN\n  LEFT 15deg"); }, "Line 2, column 8");

    expectError([] {  parse("repeat 2.5 {}");}, "integer");

    expectError([] { parse("repeat 2 forward 10");}, "Expected '{'");

    expectError([] { parse("repeat 2 { forward 10");}, "Expected '}'");

    expectError([] { parse("}");}, "Unexpected");

    string nested;

    for (int i = 0; i < 65; ++i) { 
        nested += "repeat 1 { ";
    }

    expectError([&] {parse(nested); }, "nesting exceeds");
}

void limits() {
    const auto large = parse("repeat 20000 { forward 1 }");
    MockTurtle mock;
    mock.move(2); 

    expectError([&] { execute(large, mock);}, "20000 command visits");

    near(mock.save().pose().position.x, 2, "Failed execution restores initial pose");
    require(mock.save().strokeCount() == 1, "Failed execution restores stroke count");

    expectError([&] { measureDistance(large);}, "20000 command visits");

    const auto exactLimit = parse("repeat 19999 { penup }"); 
    require(execute(exactLimit, mock).size() == 19999, "The exact command visit limit is allowed");

    const auto nested = parse("repeat 30000 { repeat 0 { forward 1 } }");

    expectError([&] { measureDistance(nested); }, "20000 command visits");

    expectError([&] { execute(parse("forward 1e308\nforward 1e308"), mock);}, "Line 2");

    expectError([] { measureDistance(parse("forward 1e308 backward 1e308"));}, "Total distance exceeds");
}

}

int main(int argc, char* argv[]) {
    try {
        require(argc == 2, "Pass the examples directory to the core tests");

        square(argv[1]);
        nestedGeometry();
        backwardAndPen(argv[1]);
        mementos();
        zeroMovesAndTurns();
        diagnostics();
        limits();

        cout << "PASS: 7 core test groups\n";
        return 0;
    } catch (const exception& error) {
        cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}