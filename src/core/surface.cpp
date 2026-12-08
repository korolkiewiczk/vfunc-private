#include "core/surface.h"
#include "feval/eval.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>
#include <string>

namespace phase {
namespace {

bool validExpression(std::string_view expression) {
    if (expression.empty() || expression.size() > 192) return false;

    bool operand = true;
    char previous = 0;
    int depth = 0;
    for (std::size_t i = 0; i < expression.size();) {
        const char ch = expression[i];
        if ((ch >= '0' && ch <= '9') || ch == '.') {
            if (!operand) return false;
            const auto begin = i;
            while (i < expression.size() && ((expression[i] >= '0' && expression[i] <= '9') || expression[i] == '.')) ++i;
            if (i - begin > 32) return false;
            operand = false;
            previous = '0';
            continue;
        }
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) {
            if (!operand && previous != '0') return false;
            std::string name;
            while (i < expression.size()) {
                const char letter = expression[i];
                if (letter >= 'A' && letter <= 'Z') name += static_cast<char>(letter - 'A' + 'a');
                else if (letter >= 'a' && letter <= 'z') name += letter;
                else break;
                ++i;
            }
            if (name == "pi" || name == "e" || name == "t" || name == "s" || name == "time") {
                operand = false;
                previous = 'n';
            } else {
                if (name != "sin" && name != "cos" && name != "tan" && name != "ctan" &&
                    name != "abs" && name != "sgn" && name != "floor" && name != "ceil") return false;
                if (i == expression.size() || expression[i] != '(') return false;
                operand = true;
                previous = 'f';
            }
            continue;
        }
        if (ch == '(') {
            if ((!operand && previous != '0') || ++depth > 24) return false;
            operand = true;
        } else if (ch == ')') {
            if (operand || --depth < 0) return false;
        } else if (ch == '-' && operand && (previous == 0 || previous == '(')) {
            // fEval supports unary minus at the start of an expression or group.
        } else if (ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '^') {
            if (operand) return false;
            operand = true;
        } else {
            return false;
        }
        previous = ch;
        ++i;
    }
    return !operand && depth == 0;
}

bool compile(CEval<double>& evaluator, std::string expression) {
    expression.erase(std::remove_if(expression.begin(), expression.end(),
        [](char ch) { return ch == ' ' || ch == '\t' || ch == '\r'; }), expression.end());
    return validExpression(expression) && evaluator.Set(expression.c_str());
}

bool bounded(double value) {
    return std::isfinite(value) && std::abs(value) <= 64.0;
}

}

std::optional<Mesh> sampleSurface(std::string_view bytes, int around, int along) {
    if (bytes.empty() || bytes.size() > 2048 || around < 1 || around > 128 || along < 1 || along > 128)
        return std::nullopt;

    std::istringstream input{std::string(bytes)};
    std::string header, bounds;
    if (!std::getline(input, header) || !std::getline(input, bounds)) return std::nullopt;
    std::istringstream format(header);
    std::string kind, color, extra;
    if (!(format >> kind) || kind != "S") return std::nullopt;
    if (format >> color && (color.size() > 8 || color.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos ||
                            format >> extra)) return std::nullopt;

    std::istringstream range(bounds);
    std::array<double, 4> endpoints{};
    CEval<double> scalar;
    for (auto& value : endpoints) {
        std::string expression;
        if (!(range >> expression) || !compile(scalar, expression) || !bounded(value = scalar()))
            return std::nullopt;
    }
    int sourceResolution;
    if (!(range >> sourceResolution) || sourceResolution < 1 || sourceResolution > 1024 ||
        range >> extra || endpoints[1] <= endpoints[0] || endpoints[3] <= endpoints[2])
        return std::nullopt;

    std::array<CEval<double>, 3> geometry;
    for (auto& coordinate : geometry) {
        std::string expression;
        if (!std::getline(input, expression)) return std::nullopt;
        coordinate.AddVar("t", 0);
        coordinate.AddVar("s", 0);
        coordinate.AddVar("time", 0);
        if (!compile(coordinate, expression)) return std::nullopt;
    }
    if (input >> extra) return std::nullopt;

    Mesh mesh{around, along, {}};
    mesh.vertices.reserve(static_cast<std::size_t>((around + 1) * (along + 1)));
    for (int j = 0; j <= along; ++j) {
        for (int i = 0; i <= around; ++i) {
            const double t = endpoints[0] + (endpoints[1] - endpoints[0]) * i / around;
            const double s = endpoints[2] + (endpoints[3] - endpoints[2]) * j / along;
            for (auto& coordinate : geometry) {
                *coordinate.GetVarPtr("t") = t;
                *coordinate.GetVarPtr("s") = s;
            }
            const Vec3 point{geometry[0](), geometry[1](), geometry[2]()};
            if (!bounded(point.x) || !bounded(point.y) || !bounded(point.z)) return std::nullopt;
            mesh.vertices.push_back(point);
        }
    }
    return mesh;
}

}

