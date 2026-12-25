#include "calculator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

// Maximum number of digits that can be typed into one entry
static const int MAX_ENTRY_DIGITS = 16;

// Maximum nesting depth of parentheses
static const int MAX_PAREN_DEPTH = 25;

// Error message for division by zero
static const char *const ERROR_DIVIDE_BY_ZERO_ptr = "Cannot divide by zero";

// Error message for invalid input such as sqrt of a negative number
static const char *const ERROR_INVALID_INPUT_ptr = "Invalid input";

// Error message for results that are too large
static const char *const ERROR_OVERFLOW_ptr = "Overflow";

// Error message for undefined results such as tan(90°)
static const char *const ERROR_UNDEFINED_ptr = "Result is undefined";

// Maximum number of digits in the exponent of an entry
static const int MAX_EXPONENT_DIGITS = 3;

// Value of pi
static const double PI = 3.14159265358979323846;

// Largest integer argument for which the factorial is finite
static const double MAX_FACTORIAL_ARGUMENT = 170.0;

// Tolerance used to detect exact multiples of a quarter turn in trigonometric functions
static const double QUARTER_TURN_EPSILON = 1e-12;

/*
 * Returns the precedence of a binary operator.
 *
 * Parameters:
 * - op: Operator character.
 *
 * Returns: 4 for power and root, 3 for nPr and nCr, 2 for multiplication, division and modulo, 1 otherwise.
 */
static int precedence(char op)
{
    if (op == '^' || op == 'r')
    {
        return 4;
    }

    if (op == 'P' || op == 'C')
    {
        return 3;
    }

    if (op == '*' || op == '/' || op == 'm')
    {
        return 2;
    }

    return 1;
}

/*
 * Tells whether a binary operator is right associative (2 ^ 3 ^ 2 = 2 ^ 9).
 *
 * Parameters:
 * - op: Operator character.
 *
 * Returns: True for power and root.
 */
static bool isRightAssociative(char op)
{
    return op == '^' || op == 'r';
}

/*
 * Tells whether a value is a whole number.
 *
 * Parameters:
 * - value: Value to check.
 *
 * Returns: True if the value has no fractional part.
 */
static bool isInteger(double value)
{
    return std::isfinite(value) && std::floor(value) == value;
}

/*
 * Computes permutations nPr or combinations nCr.
 *
 * Parameters:
 * - n: Number of items (non-negative integer).
 * - r: Number of chosen items (integer from 0 to n).
 * - combination: True for nCr, false for nPr.
 *
 * Returns: Result (throws std::runtime_error on invalid input).
 */
static double permutations(double n, double r, bool combination)
{
    if (!isInteger(n) || !isInteger(r) || n < 0.0 || r < 0.0 || r > n)
    {
        throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
    }

    double result = 1.0;

    if (combination)
    {
        double k = std::min(r, n - r);

        for (double index = 1.0; index <= k && std::isfinite(result); index += 1.0)
        {
            result = result * (n - k + index) / index;
        }

        return std::round(result);
    }

    for (double index = 0.0; index < r && std::isfinite(result); index += 1.0)
    {
        result *= n - index;
    }

    return result;
}

/*
 * Ensures that a computed value is finite.
 *
 * Parameters:
 * - value: Value to check.
 *
 * Returns: The same value (throws std::runtime_error when not finite).
 */
static double checkFinite(double value)
{
    if (std::isnan(value))
    {
        throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
    }

    if (std::isinf(value))
    {
        throw std::runtime_error(ERROR_OVERFLOW_ptr);
    }

    return value;
}

/*
 * Pops one operator and two values and pushes the result.
 *
 * Parameters:
 * - values: Value stack.
 * - operators: Operator stack.
 */
static void applyTopOperator(std::vector<double> &values, std::vector<char> &operators)
{
    char op = operators.back();
    operators.pop_back();

    if (values.size() < 2)
    {
        throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
    }

    double right = values.back();
    values.pop_back();
    double left = values.back();
    values.pop_back();
    double result = 0.0;

    switch (op)
    {
        case '+':
            result = left + right;
            break;

        case '-':
            result = left - right;
            break;

        case '*':
            result = left * right;
            break;

        case '/':
            if (right == 0.0)
            {
                throw std::runtime_error(ERROR_DIVIDE_BY_ZERO_ptr);
            }

            result = left / right;
            break;

        case 'm':
            if (right == 0.0)
            {
                throw std::runtime_error(ERROR_DIVIDE_BY_ZERO_ptr);
            }

            result = std::fmod(left, right);
            break;

        case '^':
            if (left == 0.0 && right < 0.0)
            {
                throw std::runtime_error(ERROR_DIVIDE_BY_ZERO_ptr);
            }

            result = std::pow(left, right);
            break;

        case 'r':
            // Left is the radicand, right is the degree of the root
            if (right == 0.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            if (left < 0.0 && isInteger(right) && std::fmod(std::fabs(right), 2.0) == 1.0)
            {
                result = -std::pow(-left, 1.0 / right);
            }
            else
            {
                result = std::pow(left, 1.0 / right);
            }

            break;

        case 'P':
            result = permutations(left, right, false);
            break;

        case 'C':
            result = permutations(left, right, true);
            break;

        default:
            throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
    }

    values.push_back(checkFinite(result));
}

/*
 * Creates a calculator in cleared state.
 */
Calculator::Calculator()
    : entry("0"), entryIsResult(false), resultValue(0.0), justEvaluated(false), lastValue(0.0), openParens(0),
      memory(0.0), memorySet(false), angleMode(AngleMode::Degrees), scientificNotation(false)
{
}

/*
 * Formats a number for display.
 *
 * Parameters:
 * - value: Number to format.
 *
 * Returns: Formatted text.
 */
std::string Calculator::formatNumber(double value)
{
    if (value == 0.0)
    {
        return "0";
    }

    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.15g", value);

    return std::string(buffer);
}

/*
 * Formats a number in scientific notation.
 *
 * Parameters:
 * - value: Number to format.
 *
 * Returns: Formatted text, e.g. 1.5e+3.
 */
std::string Calculator::formatScientific(double value)
{
    if (value == 0.0)
    {
        return "0e+0";
    }

    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.14e", value);
    std::string text = buffer;
    size_t exponentPos = text.find('e');
    std::string mantissa = text.substr(0, exponentPos);
    std::string exponent = text.substr(exponentPos + 1);

    if (mantissa.find('.') != std::string::npos)
    {
        while (!mantissa.empty() && mantissa.back() == '0')
        {
            mantissa.pop_back();
        }

        if (!mantissa.empty() && mantissa.back() == '.')
        {
            mantissa.pop_back();
        }
    }

    char sign = exponent[0];
    std::string digits = exponent.substr(1);

    while (digits.size() > 1 && digits[0] == '0')
    {
        digits.erase(0, 1);
    }

    return mantissa + "e" + sign + digits;
}

/*
 * Sets the current entry to a computed value.
 *
 * Parameters:
 * - value: Computed value (kept with full precision).
 */
void Calculator::setResult(double value)
{
    entry = formatNumber(value);
    entryIsResult = true;
    resultValue = value;
}

/*
 * Returns the numeric value of the current entry.
 *
 * Returns: Entry value (full precision for computed values).
 */
double Calculator::entryValue() const
{
    if (entryIsResult)
    {
        return resultValue;
    }

    return std::strtod(entry.c_str(), nullptr);
}

/*
 * Returns the current value: the entry or the last computed value.
 *
 * Returns: Current value.
 */
double Calculator::currentValue() const
{
    if (!entry.empty())
    {
        return entryValue();
    }

    return lastValue;
}

/*
 * Tells whether the current entry is being typed in exponent (EXP) form.
 *
 * Returns: True when the entry contains an exponent.
 */
bool Calculator::entryHasExponent() const
{
    return entry.find('e') != std::string::npos;
}

/*
 * Prepares state at the start of every input (resets error and result display).
 */
void Calculator::startInput()
{
    if (!errorText.empty())
    {
        clearAll();
    }

    if (justEvaluated)
    {
        justEvaluated = false;
        history.clear();
    }
}

/*
 * Moves the current entry into the token list as a number.
 */
void Calculator::pushEntry()
{
    Token token = { TokenType::Number, entryValue(), 0 };
    tokens.push_back(token);
    entry.clear();
    entryIsResult = false;
}

/*
 * Appends a digit to the current entry.
 *
 * Parameters:
 * - digit: Character '0' to '9'.
 */
void Calculator::inputDigit(char digit)
{
    startInput();

    if (entryIsResult)
    {
        entry.clear();
        entryIsResult = false;
    }

    if (entry.empty() && !tokens.empty() && tokens.back().type == TokenType::RightParen)
    {
        // Implicit multiplication after a closing parenthesis
        Token token = { TokenType::Operator, 0.0, '*' };
        tokens.push_back(token);
    }

    if (entry == "0")
    {
        entry = std::string(1, digit);

        return;
    }

    if (entry == "-0")
    {
        entry = std::string("-") + digit;

        return;
    }

    size_t exponentPos = entry.find('e');

    if (exponentPos != std::string::npos)
    {
        int exponentDigits = 0;

        for (size_t index = exponentPos + 1; index < entry.size(); index++)
        {
            if (entry[index] >= '0' && entry[index] <= '9')
            {
                exponentDigits++;
            }
        }

        if (exponentDigits < MAX_EXPONENT_DIGITS)
        {
            entry += digit;
        }

        return;
    }

    int digits = 0;

    for (char character : entry)
    {
        if (character >= '0' && character <= '9')
        {
            digits++;
        }
    }

    if (digits < MAX_ENTRY_DIGITS)
    {
        entry += digit;
    }
}

/*
 * Starts the exponent part of the current entry (EXP), e.g. 1.5e3.
 */
void Calculator::inputExponent()
{
    startInput();

    if (entryIsResult)
    {
        if (entryHasExponent())
        {
            return;
        }

        entryIsResult = false;
    }

    if (entry.empty())
    {
        if (!tokens.empty() && tokens.back().type == TokenType::RightParen)
        {
            Token token = { TokenType::Operator, 0.0, '*' };
            tokens.push_back(token);
        }

        entry = "1";
    }

    if (entryHasExponent())
    {
        return;
    }

    if (entry.back() == '.')
    {
        entry.pop_back();
    }

    entry += 'e';
}

/*
 * Enters a constant value as the current entry.
 *
 * Parameters:
 * - value: Constant (pi, e, random number or memory).
 */
void Calculator::inputConstant(double value)
{
    startInput();

    if (entry.empty() && !tokens.empty() && tokens.back().type == TokenType::RightParen)
    {
        // Implicit multiplication after a closing parenthesis
        Token token = { TokenType::Operator, 0.0, '*' };
        tokens.push_back(token);
    }

    setResult(value);
}

/*
 * Appends a decimal point to the current entry.
 */
void Calculator::inputDot()
{
    startInput();

    if (entryIsResult)
    {
        entry.clear();
        entryIsResult = false;
    }

    if (entry.empty())
    {
        if (!tokens.empty() && tokens.back().type == TokenType::RightParen)
        {
            Token token = { TokenType::Operator, 0.0, '*' };
            tokens.push_back(token);
        }

        entry = "0";
    }

    if (entry.find('.') == std::string::npos && !entryHasExponent())
    {
        entry += '.';
    }
}

/*
 * Enters a binary operator.
 *
 * Parameters:
 * - op: One of '+', '-', '*', '/'.
 */
void Calculator::inputOperator(char op)
{
    startInput();

    if (!entry.empty())
    {
        pushEntry();
    }
    else if (!tokens.empty() && tokens.back().type == TokenType::Operator)
    {
        // Replace the previous operator
        tokens.back().op = op;

        return;
    }
    else if (tokens.empty())
    {
        Token token = { TokenType::Number, lastValue, 0 };
        tokens.push_back(token);
    }
    else if (tokens.back().type == TokenType::LeftParen)
    {
        if (op != '+' && op != '-')
        {
            return;
        }

        Token token = { TokenType::Number, 0.0, 0 };
        tokens.push_back(token);
    }

    Token token = { TokenType::Operator, 0.0, op };
    tokens.push_back(token);

    try
    {
        lastValue = evaluatePrefix();
    }
    catch (const std::exception &error)
    {
        setError(error.what());
    }
}

/*
 * Opens a parenthesis.
 */
void Calculator::inputLeftParen()
{
    bool wasEvaluated = justEvaluated;
    startInput();

    if (openParens >= MAX_PAREN_DEPTH)
    {
        return;
    }

    if (wasEvaluated || (entry == "0" && !entryIsResult))
    {
        entry.clear();
        entryIsResult = false;
    }

    if (!entry.empty())
    {
        // Implicit multiplication: 2(3) means 2 * (3)
        pushEntry();
        Token token = { TokenType::Operator, 0.0, '*' };
        tokens.push_back(token);
    }
    else if (!tokens.empty() && tokens.back().type == TokenType::RightParen)
    {
        Token token = { TokenType::Operator, 0.0, '*' };
        tokens.push_back(token);
    }

    Token token = { TokenType::LeftParen, 0.0, 0 };
    tokens.push_back(token);
    openParens++;
}

/*
 * Closes the innermost open parenthesis.
 */
void Calculator::inputRightParen()
{
    startInput();

    if (openParens <= 0)
    {
        return;
    }

    if (entry.empty())
    {
        if (tokens.empty() || tokens.back().type == TokenType::Operator || tokens.back().type == TokenType::LeftParen)
        {
            return;
        }
    }
    else
    {
        pushEntry();
    }

    Token token = { TokenType::RightParen, 0.0, 0 };
    tokens.push_back(token);
    openParens--;
    size_t start = findMatchingLeftParen();

    try
    {
        lastValue = evaluateTokens(std::vector<Token>(tokens.begin() + static_cast<long>(start), tokens.end()));
    }
    catch (const std::exception &error)
    {
        setError(error.what());
    }
}

/*
 * Evaluates the whole expression.
 */
void Calculator::inputEquals()
{
    startInput();

    if (!entry.empty())
    {
        pushEntry();
    }

    while (!tokens.empty()
        && (tokens.back().type == TokenType::Operator || tokens.back().type == TokenType::LeftParen))
    {
        if (tokens.back().type == TokenType::LeftParen)
        {
            openParens--;
        }

        tokens.pop_back();
    }

    if (tokens.empty())
    {
        setResult(lastValue);

        return;
    }

    while (openParens > 0)
    {
        Token token = { TokenType::RightParen, 0.0, 0 };
        tokens.push_back(token);
        openParens--;
    }

    std::string expression = tokensToString(tokens) + " =";

    try
    {
        double result = evaluateTokens(tokens);
        tokens.clear();
        setResult(result);
        lastValue = result;
        justEvaluated = true;
        history = expression;
    }
    catch (const std::exception &error)
    {
        setError(error.what());
        history = expression;
    }
}

/*
 * Finds the opening parenthesis matching the closing one at the end of the token list.
 *
 * Returns: Index of the matching LeftParen token.
 */
size_t Calculator::findMatchingLeftParen() const
{
    int depth = 0;
    size_t index = tokens.size();

    while (index > 0)
    {
        index--;

        if (tokens[index].type == TokenType::RightParen)
        {
            depth++;
        }
        else if (tokens[index].type == TokenType::LeftParen)
        {
            depth--;

            if (depth == 0)
            {
                return index;
            }
        }
    }

    return 0;
}

/*
 * Takes the operand for a unary function: the entry, a closed parenthesis group or the last value.
 *
 * Returns: Operand value.
 */
double Calculator::takeOperand()
{
    if (!entry.empty())
    {
        return entryValue();
    }

    if (!tokens.empty() && tokens.back().type == TokenType::RightParen)
    {
        // The function applies to the whole parenthesis group, which becomes a single value
        size_t start = findMatchingLeftParen();
        double value = evaluateTokens(std::vector<Token>(tokens.begin() + static_cast<long>(start), tokens.end()));
        tokens.erase(tokens.begin() + static_cast<long>(start), tokens.end());

        return value;
    }

    return lastValue;
}

/*
 * Converts an angle in the current angle mode to radians.
 *
 * Parameters:
 * - value: Angle in the current unit.
 *
 * Returns: Angle in radians.
 */
double Calculator::toRadians(double value) const
{
    switch (angleMode)
    {
        case AngleMode::Degrees:

            return value * PI / 180.0;

        case AngleMode::Gradians:

            return value * PI / 200.0;

        case AngleMode::Radians:
            break;
    }

    return value;
}

/*
 * Converts an angle in radians to the current angle mode.
 *
 * Parameters:
 * - value: Angle in radians.
 *
 * Returns: Angle in the current unit.
 */
double Calculator::fromRadians(double value) const
{
    switch (angleMode)
    {
        case AngleMode::Degrees:

            return value * 180.0 / PI;

        case AngleMode::Gradians:

            return value * 200.0 / PI;

        case AngleMode::Radians:
            break;
    }

    return value;
}

/*
 * Computes sine, cosine or tangent with exact results at multiples of a quarter turn.
 *
 * Parameters:
 * - function: Function::Sin, Function::Cos or Function::Tan.
 * - value: Angle in the current unit.
 *
 * Returns: Result (throws std::runtime_error when undefined).
 */
double Calculator::computeTrig(Function function, double value) const
{
    // Exact values of sine and cosine at 0, 1, 2 and 3 quarter turns
    static const double QUARTER_SIN[] = { 0.0, 1.0, 0.0, -1.0 };
    static const double QUARTER_COS[] = { 1.0, 0.0, -1.0, 0.0 };
    double quarter = toRadians(value) / (PI / 2.0);

    if (angleMode == AngleMode::Degrees)
    {
        quarter = value / 90.0;
    }
    else if (angleMode == AngleMode::Gradians)
    {
        quarter = value / 100.0;
    }

    double nearest = std::round(quarter);

    if (std::fabs(nearest) < 1e15 && std::fabs(quarter - nearest) < QUARTER_TURN_EPSILON)
    {
        int index = static_cast<int>(std::fmod(std::fmod(nearest, 4.0) + 4.0, 4.0));

        if (function == Function::Sin)
        {
            return QUARTER_SIN[index];
        }

        if (function == Function::Cos)
        {
            return QUARTER_COS[index];
        }

        if (index % 2 == 1)
        {
            throw std::runtime_error(ERROR_UNDEFINED_ptr);
        }

        return 0.0;
    }

    double radians = toRadians(value);

    if (angleMode == AngleMode::Degrees)
    {
        radians = toRadians(std::fmod(value, 360.0));
    }
    else if (angleMode == AngleMode::Gradians)
    {
        radians = toRadians(std::fmod(value, 400.0));
    }

    if (function == Function::Sin)
    {
        return std::sin(radians);
    }

    if (function == Function::Cos)
    {
        return std::cos(radians);
    }

    return std::tan(radians);
}

/*
 * Computes a unary function.
 *
 * Parameters:
 * - function: Function to compute.
 * - value: Operand.
 *
 * Returns: Result (throws std::runtime_error on errors).
 */
double Calculator::computeFunction(Function function, double value) const
{
    switch (function)
    {
        case Function::Negate:

            return -value;

        case Function::Square:

            return value * value;

        case Function::Cube:

            return value * value * value;

        case Function::SquareRoot:
            if (value < 0.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            return std::sqrt(value);

        case Function::CubeRoot:

            return std::cbrt(value);

        case Function::Reciprocal:
            if (value == 0.0)
            {
                throw std::runtime_error(ERROR_DIVIDE_BY_ZERO_ptr);
            }

            return 1.0 / value;

        case Function::Sin:

        case Function::Cos:

        case Function::Tan:

            return computeTrig(function, value);

        case Function::ArcSin:
            if (value < -1.0 || value > 1.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            return fromRadians(std::asin(value));

        case Function::ArcCos:
            if (value < -1.0 || value > 1.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            return fromRadians(std::acos(value));

        case Function::ArcTan:

            return fromRadians(std::atan(value));

        case Function::Sinh:

            return std::sinh(value);

        case Function::Cosh:

            return std::cosh(value);

        case Function::Tanh:

            return std::tanh(value);

        case Function::ArcSinh:

            return std::asinh(value);

        case Function::ArcCosh:
            if (value < 1.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            return std::acosh(value);

        case Function::ArcTanh:
            if (value <= -1.0 || value >= 1.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            return std::atanh(value);

        case Function::Log10:
            if (value <= 0.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            return std::log10(value);

        case Function::Pow10:

            return std::pow(10.0, value);

        case Function::Ln:
            if (value <= 0.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            return std::log(value);

        case Function::Exp:

            return std::exp(value);

        case Function::Log2:
            if (value <= 0.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            return std::log2(value);

        case Function::Pow2:

            return std::exp2(value);

        case Function::Factorial:
            if (isInteger(value) && value < 0.0)
            {
                throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
            }

            if (value > MAX_FACTORIAL_ARGUMENT + 1.0)
            {
                throw std::runtime_error(ERROR_OVERFLOW_ptr);
            }

            if (isInteger(value))
            {
                double result = 1.0;

                for (double factor = 2.0; factor <= value; factor += 1.0)
                {
                    result *= factor;
                }

                return result;
            }

            // Gamma function extends the factorial to real numbers
            return std::tgamma(value + 1.0);

        case Function::Abs:

            return std::fabs(value);

        case Function::Floor:

            return std::floor(value);

        case Function::Ceil:

            return std::ceil(value);
    }

    throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
}

/*
 * Applies a unary function to the current value.
 *
 * Parameters:
 * - function: Function to apply.
 */
void Calculator::applyFunction(Function function)
{
    if (function == Function::Negate)
    {
        negate();

        return;
    }

    startInput();

    try
    {
        double value = takeOperand();
        double result = computeFunction(function, value);

        // Avoid showing -0
        if (result == 0.0)
        {
            result = 0.0;
        }

        setResult(checkFinite(result));
    }
    catch (const std::exception &error)
    {
        setError(error.what());
    }
}

/*
 * Changes the sign of the current value (+/-), or of the exponent while typing it.
 */
void Calculator::negate()
{
    startInput();

    if (!entry.empty() && !entryIsResult)
    {
        size_t exponentPos = entry.find('e');

        if (exponentPos != std::string::npos)
        {
            // Toggle the sign of the exponent
            if (exponentPos + 1 < entry.size() && entry[exponentPos + 1] == '-')
            {
                entry.erase(exponentPos + 1, 1);
            }
            else
            {
                entry.insert(exponentPos + 1, "-");
            }

            return;
        }

        // Toggle the sign of the number being typed
        if (entry[0] == '-')
        {
            entry.erase(0, 1);
        }
        else if (entry != "0")
        {
            entry.insert(0, "-");
        }

        return;
    }

    try
    {
        setResult(-takeOperand());
    }
    catch (const std::exception &error)
    {
        setError(error.what());
    }
}

/*
 * Squares the current value (pow2).
 */
void Calculator::square()
{
    applyFunction(Function::Square);
}

/*
 * Takes the square root of the current value (sqrt2).
 */
void Calculator::squareRoot()
{
    applyFunction(Function::SquareRoot);
}

/*
 * Replaces the current value with its reciprocal (1/x).
 */
void Calculator::reciprocal()
{
    applyFunction(Function::Reciprocal);
}

/*
 * Applies percent to the current value.
 * After + or - the value becomes that percent of the running total (200 + 10% = 220),
 * otherwise it is divided by 100 (50 * 10% = 5).
 */
void Calculator::percent()
{
    startInput();

    try
    {
        double value = takeOperand();
        double result = value / 100.0;

        if (!tokens.empty() && tokens.back().type == TokenType::Operator
            && (tokens.back().op == '+' || tokens.back().op == '-'))
        {
            // Find the start of the current parenthesis level
            size_t start = 0;
            int depth = 0;
            size_t index = tokens.size();

            while (index > 0)
            {
                index--;

                if (tokens[index].type == TokenType::RightParen)
                {
                    depth++;
                }
                else if (tokens[index].type == TokenType::LeftParen)
                {
                    if (depth == 0)
                    {
                        start = index + 1;
                        break;
                    }

                    depth--;
                }
            }

            std::vector<Token> level(tokens.begin() + static_cast<long>(start), tokens.end() - 1);

            if (!level.empty())
            {
                result = evaluateTokens(level) * value / 100.0;
            }
        }

        setResult(checkFinite(result));
    }
    catch (const std::exception &error)
    {
        setError(error.what());
    }
}

/*
 * Clears the current entry (CE).
 */
void Calculator::clearEntry()
{
    startInput();
    entry = "0";
    entryIsResult = false;
}

/*
 * Clears everything (C).
 */
void Calculator::clearAll()
{
    tokens.clear();
    entry = "0";
    entryIsResult = false;
    justEvaluated = false;
    lastValue = 0.0;
    openParens = 0;
    history.clear();
    errorText.clear();
}

/*
 * Removes the last typed character of the current entry.
 */
void Calculator::backspace()
{
    startInput();

    if (entry.empty() || entryIsResult)
    {
        return;
    }

    entry.pop_back();

    if (entry.empty() || entry == "-")
    {
        entry = "0";
    }
}

/*
 * Evaluates the expression typed so far (ignoring a trailing operator).
 *
 * Returns: Value of the complete part of the expression.
 */
double Calculator::evaluatePrefix() const
{
    std::vector<Token> list = tokens;

    while (!list.empty()
        && (list.back().type == TokenType::Operator || list.back().type == TokenType::LeftParen))
    {
        list.pop_back();
    }

    if (list.empty())
    {
        return 0.0;
    }

    return evaluateTokens(list);
}

/*
 * Evaluates a token list using operator precedence.
 *
 * Parameters:
 * - list: Tokens to evaluate (unclosed parentheses are allowed).
 *
 * Returns: Result value (throws std::runtime_error on errors).
 */
double Calculator::evaluateTokens(const std::vector<Token> &list)
{
    std::vector<double> values;
    std::vector<char> operators;

    for (const Token &token : list)
    {
        switch (token.type)
        {
            case TokenType::Number:
                values.push_back(token.value);
                break;

            case TokenType::LeftParen:
                operators.push_back('(');
                break;

            case TokenType::RightParen:
                while (!operators.empty() && operators.back() != '(')
                {
                    applyTopOperator(values, operators);
                }

                if (!operators.empty())
                {
                    operators.pop_back();
                }

                break;

            case TokenType::Operator:
                while (!operators.empty() && operators.back() != '('
                    && (precedence(operators.back()) > precedence(token.op)
                        || (precedence(operators.back()) == precedence(token.op) && !isRightAssociative(token.op))))
                {
                    applyTopOperator(values, operators);
                }

                operators.push_back(token.op);
                break;
        }
    }

    while (!operators.empty())
    {
        if (operators.back() == '(')
        {
            operators.pop_back();
        }
        else
        {
            applyTopOperator(values, operators);
        }
    }

    if (values.size() != 1)
    {
        throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
    }

    return values.back();
}

/*
 * Converts tokens into readable text.
 *
 * Parameters:
 * - list: Tokens to convert.
 *
 * Returns: Expression text.
 */
std::string Calculator::tokensToString(const std::vector<Token> &list)
{
    std::string text;
    bool afterLeftParen = true;

    for (const Token &token : list)
    {
        if (!afterLeftParen && token.type != TokenType::RightParen)
        {
            text += ' ';
        }

        switch (token.type)
        {
            case TokenType::Number:
                text += formatNumber(token.value);
                break;

            case TokenType::LeftParen:
                text += '(';
                break;

            case TokenType::RightParen:
                text += ')';
                break;

            case TokenType::Operator:
                if (token.op == '*')
                {
                    text += "×";
                }
                else if (token.op == '/')
                {
                    text += "÷";
                }
                else if (token.op == 'r')
                {
                    text += "yroot";
                }
                else if (token.op == 'm')
                {
                    text += "mod";
                }
                else
                {
                    text += token.op;
                }

                break;
        }

        afterLeftParen = token.type == TokenType::LeftParen;
    }

    return text;
}

/*
 * Enters error state.
 *
 * Parameters:
 * - message: Error text shown on the display.
 */
void Calculator::setError(const std::string &message)
{
    history = tokensToString(tokens);
    errorText = message;
    tokens.clear();
    entry.clear();
    entryIsResult = false;
    justEvaluated = false;
    openParens = 0;
}

/*
 * Returns the expression line shown above the value.
 *
 * Returns: Expression text.
 */
std::string Calculator::getExpressionText() const
{
    if (justEvaluated || !errorText.empty())
    {
        return history;
    }

    return tokensToString(tokens);
}

/*
 * Returns the main display value or error message.
 *
 * Returns: Display text.
 */
std::string Calculator::getDisplayText() const
{
    if (!errorText.empty())
    {
        return errorText;
    }

    if (!entry.empty() && !entryIsResult)
    {
        return entry;
    }

    double value = entry.empty() ? lastValue : resultValue;

    if (scientificNotation)
    {
        return formatScientific(value);
    }

    return formatNumber(value);
}

/*
 * Tells whether the calculator is in error state.
 *
 * Returns: True on error.
 */
bool Calculator::hasError() const
{
    return !errorText.empty();
}

/*
 * Returns the number of open parentheses.
 *
 * Returns: Count of unclosed parentheses.
 */
int Calculator::getOpenParens() const
{
    return openParens;
}


/*
 * Stores the current value into memory (MS).
 */
void Calculator::memoryStore()
{
    if (hasError())
    {
        return;
    }

    memory = currentValue();
    memorySet = true;

    if (!entry.empty())
    {
        // Typing after a memory operation starts a new number
        setResult(entryValue());
    }
}

/*
 * Clears the memory (MC).
 */
void Calculator::memoryClear()
{
    memory = 0.0;
    memorySet = false;
}

/*
 * Recalls the memory value as the current entry (MR).
 */
void Calculator::memoryRecall()
{
    inputConstant(memory);
}

/*
 * Adds the current value to memory (M+), or subtracts it (M-).
 *
 * Parameters:
 * - subtract: True for M-, false for M+.
 */
void Calculator::memoryAdd(bool subtract)
{
    if (hasError())
    {
        return;
    }

    double value = currentValue();
    double result = subtract ? memory - value : memory + value;

    if (!std::isfinite(result))
    {
        setError(ERROR_OVERFLOW_ptr);

        return;
    }

    memory = result;
    memorySet = true;

    if (!entry.empty())
    {
        setResult(entryValue());
    }
}

/*
 * Tells whether a value is stored in memory.
 *
 * Returns: True when memory holds a value.
 */
bool Calculator::hasMemory() const
{
    return memorySet;
}

/*
 * Returns the stored memory value.
 *
 * Returns: Memory value (0 when empty).
 */
double Calculator::getMemory() const
{
    return memory;
}

/*
 * Switches to the next angle mode (DEG, RAD, GRAD).
 */
void Calculator::cycleAngleMode()
{
    switch (angleMode)
    {
        case AngleMode::Degrees:
            angleMode = AngleMode::Radians;
            break;

        case AngleMode::Radians:
            angleMode = AngleMode::Gradians;
            break;

        case AngleMode::Gradians:
            angleMode = AngleMode::Degrees;
            break;
    }
}

/*
 * Returns the angle mode.
 *
 * Returns: Current angle mode.
 */
AngleMode Calculator::getAngleMode() const
{
    return angleMode;
}

/*
 * Returns the short name of the angle mode.
 *
 * Returns: "DEG", "RAD" or "GRAD".
 */
std::string Calculator::getAngleModeText() const
{
    switch (angleMode)
    {
        case AngleMode::Degrees:

            return "DEG";

        case AngleMode::Radians:

            return "RAD";

        case AngleMode::Gradians:

            return "GRAD";
    }

    return "";
}

/*
 * Toggles fixed / scientific (F-E) display notation.
 */
void Calculator::toggleScientificNotation()
{
    scientificNotation = !scientificNotation;
}

/*
 * Tells whether results are displayed in scientific notation.
 *
 * Returns: True for scientific notation.
 */
bool Calculator::isScientificNotation() const
{
    return scientificNotation;
}
