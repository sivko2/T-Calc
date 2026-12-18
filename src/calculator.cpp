#include "calculator.hpp"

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

/*
 * Returns the precedence of a binary operator.
 *
 * Parameters:
 * - op: Operator character.
 *
 * Returns: 2 for multiplication and division, 1 otherwise.
 */
static int precedence(char op)
{
    if (op == '*' || op == '/')
    {
        return 2;
    }

    return 1;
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

        default:
            throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
    }

    values.push_back(checkFinite(result));
}

/*
 * Creates a calculator in cleared state.
 */
Calculator::Calculator()
    : entry("0"), entryIsResult(false), justEvaluated(false), lastValue(0.0), openParens(0)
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
    Token token = { TokenType::Number, std::strtod(entry.c_str(), nullptr), 0 };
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

    if (entry.find('.') == std::string::npos)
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
        if (op == '*' || op == '/')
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
        entry = formatNumber(lastValue);
        entryIsResult = true;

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
        entry = formatNumber(result);
        entryIsResult = true;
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
        return std::strtod(entry.c_str(), nullptr);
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
 * Applies a unary function to the current operand.
 *
 * Parameters:
 * - op: Function to apply.
 */
void Calculator::applyUnary(UnaryOp op)
{
    try
    {
        double value = takeOperand();
        double result = 0.0;

        switch (op)
        {
            case UnaryOp::Negate:
                result = -value;
                break;

            case UnaryOp::Square:
                result = value * value;
                break;

            case UnaryOp::SquareRoot:
                if (value < 0.0)
                {
                    throw std::runtime_error(ERROR_INVALID_INPUT_ptr);
                }

                result = std::sqrt(value);
                break;

            case UnaryOp::Reciprocal:
                if (value == 0.0)
                {
                    throw std::runtime_error(ERROR_DIVIDE_BY_ZERO_ptr);
                }

                result = 1.0 / value;
                break;
        }

        entry = formatNumber(checkFinite(result));
        entryIsResult = true;
    }
    catch (const std::exception &error)
    {
        setError(error.what());
    }
}

/*
 * Changes the sign of the current value (+/-).
 */
void Calculator::negate()
{
    startInput();

    if (!entry.empty() && !entryIsResult)
    {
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

    applyUnary(UnaryOp::Negate);
}

/*
 * Squares the current value (pow2).
 */
void Calculator::square()
{
    startInput();
    applyUnary(UnaryOp::Square);
}

/*
 * Takes the square root of the current value (sqrt2).
 */
void Calculator::squareRoot()
{
    startInput();
    applyUnary(UnaryOp::SquareRoot);
}

/*
 * Replaces the current value with its reciprocal (1/x).
 */
void Calculator::reciprocal()
{
    startInput();
    applyUnary(UnaryOp::Reciprocal);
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

        entry = formatNumber(checkFinite(result));
        entryIsResult = true;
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
                    && precedence(operators.back()) >= precedence(token.op))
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

    if (!entry.empty())
    {
        return entry;
    }

    return formatNumber(lastValue);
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
