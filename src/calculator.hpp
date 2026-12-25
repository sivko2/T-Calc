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

// Unit used for angles in trigonometric functions
enum class AngleMode
{
    Degrees,         // Full circle is 360
    Radians,         // Full circle is 2 * pi
    Gradians         // Full circle is 400
};

// Unary functions applied to the current value
enum class Function
{
    Negate,          // Change sign
    Square,          // x * x
    Cube,            // x * x * x
    SquareRoot,      // Square root
    CubeRoot,        // Cube root
    Reciprocal,      // 1 / x
    Sin,             // Sine
    Cos,             // Cosine
    Tan,             // Tangent
    ArcSin,          // Inverse sine
    ArcCos,          // Inverse cosine
    ArcTan,          // Inverse tangent
    Sinh,            // Hyperbolic sine
    Cosh,            // Hyperbolic cosine
    Tanh,            // Hyperbolic tangent
    ArcSinh,         // Inverse hyperbolic sine
    ArcCosh,         // Inverse hyperbolic cosine
    ArcTanh,         // Inverse hyperbolic tangent
    Log10,           // Common (base 10) logarithm
    Pow10,           // 10 raised to x
    Ln,              // Natural logarithm
    Exp,             // e raised to x
    Log2,            // Binary (base 2) logarithm
    Pow2,            // 2 raised to x
    Factorial,       // x! (gamma function for non-integers)
    Abs,             // Absolute value
    Floor,           // Round down
    Ceil             // Round up
};

// Scientific calculator engine with operator precedence, parentheses, memory and angle modes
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
     * - op: One of '+', '-', '*', '/', '^' (power), 'r' (y-th root), 'm' (modulo), 'P' (nPr), 'C' (nCr).
     */
    void inputOperator(char op);

    /*
     * Starts the exponent part of the current entry (EXP), e.g. 1.5e3.
     */
    void inputExponent();

    /*
     * Enters a constant value as the current entry.
     *
     * Parameters:
     * - value: Constant (pi, e, random number or memory).
     */
    void inputConstant(double value);

    /*
     * Applies a unary function to the current value.
     *
     * Parameters:
     * - function: Function to apply.
     */
    void applyFunction(Function function);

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
     * Changes the sign of the current value (+/-), or of the exponent while typing it.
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
     * Stores the current value into memory (MS).
     */
    void memoryStore();

    /*
     * Clears the memory (MC).
     */
    void memoryClear();

    /*
     * Recalls the memory value as the current entry (MR).
     */
    void memoryRecall();

    /*
     * Adds the current value to memory (M+), or subtracts it (M-).
     *
     * Parameters:
     * - subtract: True for M-, false for M+.
     */
    void memoryAdd(bool subtract);

    /*
     * Tells whether a value is stored in memory.
     *
     * Returns: True when memory holds a value.
     */
    bool hasMemory() const;

    /*
     * Returns the stored memory value.
     *
     * Returns: Memory value (0 when empty).
     */
    double getMemory() const;

    /*
     * Switches to the next angle mode (DEG, RAD, GRAD).
     */
    void cycleAngleMode();

    /*
     * Returns the angle mode.
     *
     * Returns: Current angle mode.
     */
    AngleMode getAngleMode() const;

    /*
     * Returns the short name of the angle mode.
     *
     * Returns: "DEG", "RAD" or "GRAD".
     */
    std::string getAngleModeText() const;

    /*
     * Toggles fixed / scientific (F-E) display notation.
     */
    void toggleScientificNotation();

    /*
     * Tells whether results are displayed in scientific notation.
     *
     * Returns: True for scientific notation.
     */
    bool isScientificNotation() const;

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

    /*
     * Formats a number in scientific notation.
     *
     * Parameters:
     * - value: Number to format.
     *
     * Returns: Formatted text, e.g. 1.5e+3.
     */
    static std::string formatScientific(double value);

private:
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
     * Sets the current entry to a computed value.
     *
     * Parameters:
     * - value: Computed value (kept with full precision).
     */
    void setResult(double value);

    /*
     * Returns the numeric value of the current entry.
     *
     * Returns: Entry value (full precision for computed values).
     */
    double entryValue() const;

    /*
     * Returns the current value: the entry or the last computed value.
     *
     * Returns: Current value.
     */
    double currentValue() const;

    /*
     * Computes a unary function.
     *
     * Parameters:
     * - function: Function to compute.
     * - value: Operand.
     *
     * Returns: Result (throws std::runtime_error on errors).
     */
    double computeFunction(Function function, double value) const;

    /*
     * Converts an angle in the current angle mode to radians.
     *
     * Parameters:
     * - value: Angle in the current unit.
     *
     * Returns: Angle in radians.
     */
    double toRadians(double value) const;

    /*
     * Converts an angle in radians to the current angle mode.
     *
     * Parameters:
     * - value: Angle in radians.
     *
     * Returns: Angle in the current unit.
     */
    double fromRadians(double value) const;

    /*
     * Computes sine, cosine or tangent with exact results at multiples of a quarter turn.
     *
     * Parameters:
     * - function: Function::Sin, Function::Cos or Function::Tan.
     * - value: Angle in the current unit.
     *
     * Returns: Result (throws std::runtime_error when undefined).
     */
    double computeTrig(Function function, double value) const;

    /*
     * Tells whether the current entry is being typed in exponent (EXP) form.
     *
     * Returns: True when the entry contains an exponent.
     */
    bool entryHasExponent() const;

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
    double resultValue;          // Full precision value of entry when entryIsResult is true
    bool justEvaluated;          // True right after '=' was pressed
    double lastValue;            // Value shown when there is no entry
    int openParens;              // Number of unclosed parentheses
    std::string history;         // Expression shown after evaluation
    std::string errorText;       // Error message, empty when no error
    double memory;               // Memory register
    bool memorySet;              // True when memory holds a value
    AngleMode angleMode;         // Unit of angles for trigonometric functions
    bool scientificNotation;     // True when results are displayed in scientific notation
};

#endif
