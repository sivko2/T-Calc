#ifndef TCALC_CALCULATOR_HPP
#define TCALC_CALCULATOR_HPP

#include <string>
#include <vector>

// Kind of a token in a calculator expression
enum class TokenType
{
    Number,          // Numeric operand
    Operator,        // Binary operator (+, -, *, /)
    LeftParen,       // Opening parenthesis
    RightParen       // Closing parenthesis
};

// One token of a calculator expression
struct Token
{
    TokenType type;  // Token kind
    double value;    // Value of a Number token
    char op;         // Operator character of an Operator token
};

// Standard calculator engine with operator precedence and parentheses
class Calculator
{
public:
    Calculator();

    /*
     * Appends a digit to the current entry.
     *
     * Parameters:
     * - digit: Character '0' to '9'.
     */
    void inputDigit(char digit);

    /*
     * Appends a decimal point to the current entry.
     */
    void inputDot();

    /*
     * Enters a binary operator.
     *
     * Parameters:
     * - op: One of '+', '-', '*', '/'.
     */
    void inputOperator(char op);

    /*
     * Opens a parenthesis.
     */
    void inputLeftParen();

    /*
     * Closes the innermost open parenthesis.
     */
    void inputRightParen();

    /*
     * Evaluates the whole expression.
     */
    void inputEquals();

    /*
     * Changes the sign of the current value (+/-).
     */
    void negate();

    /*
     * Squares the current value (pow2).
     */
    void square();

    /*
     * Takes the square root of the current value (sqrt2).
     */
    void squareRoot();

    /*
     * Replaces the current value with its reciprocal (1/x).
     */
    void reciprocal();

    /*
     * Applies percent to the current value.
     */
    void percent();

    /*
     * Clears the current entry (CE).
     */
    void clearEntry();

    /*
     * Clears everything (C).
     */
    void clearAll();

    /*
     * Removes the last typed character of the current entry.
     */
    void backspace();

    /*
     * Returns the expression line shown above the value.
     *
     * Returns: Expression text.
     */
    std::string getExpressionText() const;

    /*
     * Returns the main display value or error message.
     *
     * Returns: Display text.
     */
    std::string getDisplayText() const;

    /*
     * Tells whether the calculator is in error state.
     *
     * Returns: True on error.
     */
    bool hasError() const;

    /*
     * Returns the number of open parentheses.
     *
     * Returns: Count of unclosed parentheses.
     */
    int getOpenParens() const;

    /*
     * Formats a number for display.
     *
     * Parameters:
     * - value: Number to format.
     *
     * Returns: Formatted text.
     */
    static std::string formatNumber(double value);

private:
    // Unary function kinds applied to the current value
    enum class UnaryOp
    {
        Negate,      // Change sign
        Square,      // x * x
        SquareRoot,  // sqrt(x)
        Reciprocal   // 1 / x
    };

    /*
     * Prepares state at the start of every input (resets error and result display).
     */
    void startInput();

    /*
     * Moves the current entry into the token list as a number.
     */
    void pushEntry();

    /*
     * Takes the operand for a unary function: the entry, a closed parenthesis group or the last value.
     *
     * Returns: Operand value.
     */
    double takeOperand();

    /*
     * Applies a unary function to the current operand.
     *
     * Parameters:
     * - op: Function to apply.
     */
    void applyUnary(UnaryOp op);

    /*
     * Finds the opening parenthesis matching the closing one at the end of the token list.
     *
     * Returns: Index of the matching LeftParen token.
     */
    size_t findMatchingLeftParen() const;

    /*
     * Evaluates the expression typed so far (ignoring a trailing operator).
     *
     * Returns: Value of the complete part of the expression.
     */
    double evaluatePrefix() const;

    /*
     * Evaluates a token list using operator precedence.
     *
     * Parameters:
     * - list: Tokens to evaluate (unclosed parentheses are allowed).
     *
     * Returns: Result value (throws std::runtime_error on errors).
     */
    static double evaluateTokens(const std::vector<Token> &list);

    /*
     * Converts tokens into readable text.
     *
     * Parameters:
     * - list: Tokens to convert.
     *
     * Returns: Expression text.
     */
    static std::string tokensToString(const std::vector<Token> &list);

    /*
     * Enters error state.
     *
     * Parameters:
     * - message: Error text shown on the display.
     */
    void setError(const std::string &message);

    std::vector<Token> tokens;   // Expression entered so far (without the current entry)
    std::string entry;           // Number currently being typed or computed
    bool entryIsResult;          // True when entry is a computed value (typing replaces it)
    bool justEvaluated;          // True right after '=' was pressed
    double lastValue;            // Value shown when there is no entry
    int openParens;              // Number of unclosed parentheses
    std::string history;         // Expression shown after evaluation
    std::string errorText;       // Error message, empty when no error
};

#endif
