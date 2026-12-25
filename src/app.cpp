#include "app.hpp"

#include <algorithm>
#include <cstdio>
#include <random>

#include "version.hpp"

// Number of rows in the button grid
static const int GRID_ROWS = 7;

// Number of columns of the standard panel
static const int STANDARD_COLUMNS = 4;

// Number of columns of the scientific panel
static const int SCIENTIFIC_COLUMNS = 3;

// Maximum width of one button in columns
static const int MAX_BUTTON_WIDTH = 12;

// Minimum width of one button in the standard-only layout
static const int MIN_BUTTON_WIDTH = 5;

// Minimum width of one button when the scientific panel is shown (longest label is "sinh⁻¹")
static const int MIN_SCIENTIFIC_BUTTON_WIDTH = 7;

// Height of the display box in rows
static const int DISPLAY_HEIGHT = 4;

// Time in milliseconds a pressed button stays highlighted
static const int FLASH_MS = 150;

// Number of help lines scrolled by one mouse wheel step
static const int WHEEL_SCROLL_LINES = 3;

// Value of pi
static const double PI = 3.14159265358979323846;

// Value of Euler's number e
static const double EULER = 2.71828182845904523536;

// Calculator buttons and their position in the grid
static const ButtonDef BUTTONS[] =
{
    // Scientific panel
    { "SHIFT", Action::Shift, nullptr, Action::None, ButtonKind::Shift, true, 0, 0, 1 },
    { "DRG", Action::AngleMode, "F-E", Action::FixedExponent, ButtonKind::Memory, true, 0, 1, 1 },
    { "MS", Action::MemoryStore, "MC", Action::MemoryClear, ButtonKind::Memory, true, 0, 2, 1 },
    { "M+", Action::MemoryAdd, "M-", Action::MemorySubtract, ButtonKind::Memory, true, 1, 0, 1 },
    { "MR", Action::MemoryRecall, "RND", Action::Random, ButtonKind::Memory, true, 1, 1, 1 },
    { "π", Action::Pi, "e", Action::Euler, ButtonKind::Memory, true, 1, 2, 1 },
    { "sin", Action::Sin, "sin⁻¹", Action::ArcSin, ButtonKind::Scientific, true, 2, 0, 1 },
    { "cos", Action::Cos, "cos⁻¹", Action::ArcCos, ButtonKind::Scientific, true, 2, 1, 1 },
    { "tan", Action::Tan, "tan⁻¹", Action::ArcTan, ButtonKind::Scientific, true, 2, 2, 1 },
    { "sinh", Action::Sinh, "sinh⁻¹", Action::ArcSinh, ButtonKind::Scientific, true, 3, 0, 1 },
    { "cosh", Action::Cosh, "cosh⁻¹", Action::ArcCosh, ButtonKind::Scientific, true, 3, 1, 1 },
    { "tanh", Action::Tanh, "tanh⁻¹", Action::ArcTanh, ButtonKind::Scientific, true, 3, 2, 1 },
    { "xʸ", Action::Power, "ʸ√x", Action::Root, ButtonKind::Scientific, true, 4, 0, 1 },
    { "x³", Action::Cube, "∛x", Action::CubeRoot, ButtonKind::Scientific, true, 4, 1, 1 },
    { "n!", Action::Factorial, "|x|", Action::Abs, ButtonKind::Scientific, true, 4, 2, 1 },
    { "log", Action::Log10, "10ˣ", Action::Pow10, ButtonKind::Scientific, true, 5, 0, 1 },
    { "ln", Action::Ln, "eˣ", Action::Exp, ButtonKind::Scientific, true, 5, 1, 1 },
    { "log₂", Action::Log2, "2ˣ", Action::Pow2, ButtonKind::Scientific, true, 5, 2, 1 },
    { "mod", Action::Modulo, "EXP", Action::Exponent, ButtonKind::Scientific, true, 6, 0, 1 },
    { "nPr", Action::Permutation, "nCr", Action::Combination, ButtonKind::Scientific, true, 6, 1, 1 },
    { "⌊x⌋", Action::Floor, "⌈x⌉", Action::Ceil, ButtonKind::Scientific, true, 6, 2, 1 },

    // Standard panel
    { "(", Action::LeftParen, nullptr, Action::None, ButtonKind::Function, false, 0, 0, 2 },
    { ")", Action::RightParen, nullptr, Action::None, ButtonKind::Function, false, 0, 2, 2 },
    { "%", Action::Percent, nullptr, Action::None, ButtonKind::Function, false, 1, 0, 1 },
    { "CE", Action::ClearEntry, nullptr, Action::None, ButtonKind::Clear, false, 1, 1, 1 },
    { "C", Action::Clear, nullptr, Action::None, ButtonKind::Clear, false, 1, 2, 1 },
    { "←", Action::Backspace, nullptr, Action::None, ButtonKind::Clear, false, 1, 3, 1 },
    { "1/x", Action::Reciprocal, nullptr, Action::None, ButtonKind::Function, false, 2, 0, 1 },
    { "x²", Action::Square, nullptr, Action::None, ButtonKind::Function, false, 2, 1, 1 },
    { "√x", Action::SquareRoot, nullptr, Action::None, ButtonKind::Function, false, 2, 2, 1 },
    { "÷", Action::Divide, nullptr, Action::None, ButtonKind::Operator, false, 2, 3, 1 },
    { "7", Action::Digit7, nullptr, Action::None, ButtonKind::Digit, false, 3, 0, 1 },
    { "8", Action::Digit8, nullptr, Action::None, ButtonKind::Digit, false, 3, 1, 1 },
    { "9", Action::Digit9, nullptr, Action::None, ButtonKind::Digit, false, 3, 2, 1 },
    { "×", Action::Multiply, nullptr, Action::None, ButtonKind::Operator, false, 3, 3, 1 },
    { "4", Action::Digit4, nullptr, Action::None, ButtonKind::Digit, false, 4, 0, 1 },
    { "5", Action::Digit5, nullptr, Action::None, ButtonKind::Digit, false, 4, 1, 1 },
    { "6", Action::Digit6, nullptr, Action::None, ButtonKind::Digit, false, 4, 2, 1 },
    { "-", Action::Subtract, nullptr, Action::None, ButtonKind::Operator, false, 4, 3, 1 },
    { "1", Action::Digit1, nullptr, Action::None, ButtonKind::Digit, false, 5, 0, 1 },
    { "2", Action::Digit2, nullptr, Action::None, ButtonKind::Digit, false, 5, 1, 1 },
    { "3", Action::Digit3, nullptr, Action::None, ButtonKind::Digit, false, 5, 2, 1 },
    { "+", Action::Add, nullptr, Action::None, ButtonKind::Operator, false, 5, 3, 1 },
    { "±", Action::Negate, nullptr, Action::None, ButtonKind::Digit, false, 6, 0, 1 },
    { "0", Action::Digit0, nullptr, Action::None, ButtonKind::Digit, false, 6, 1, 1 },
    { ".", Action::Dot, nullptr, Action::None, ButtonKind::Digit, false, 6, 2, 1 },
    { "=", Action::Equals, nullptr, Action::None, ButtonKind::Equals, false, 6, 3, 1 }
};

// Number of calculator buttons
static const int BUTTON_COUNT = static_cast<int>(sizeof(BUTTONS) / sizeof(BUTTONS[0]));

// Mapping of an action to the calculator function it applies
struct FunctionAction
{
    Action action;           // Button or key action
    Function function;       // Calculator function
};

// Actions that apply a unary calculator function
static const FunctionAction FUNCTION_ACTIONS[] =
{
    { Action::Negate, Function::Negate },
    { Action::Square, Function::Square },
    { Action::SquareRoot, Function::SquareRoot },
    { Action::Reciprocal, Function::Reciprocal },
    { Action::Sin, Function::Sin },
    { Action::ArcSin, Function::ArcSin },
    { Action::Cos, Function::Cos },
    { Action::ArcCos, Function::ArcCos },
    { Action::Tan, Function::Tan },
    { Action::ArcTan, Function::ArcTan },
    { Action::Sinh, Function::Sinh },
    { Action::ArcSinh, Function::ArcSinh },
    { Action::Cosh, Function::Cosh },
    { Action::ArcCosh, Function::ArcCosh },
    { Action::Tanh, Function::Tanh },
    { Action::ArcTanh, Function::ArcTanh },
    { Action::Cube, Function::Cube },
    { Action::CubeRoot, Function::CubeRoot },
    { Action::Factorial, Function::Factorial },
    { Action::Abs, Function::Abs },
    { Action::Log10, Function::Log10 },
    { Action::Pow10, Function::Pow10 },
    { Action::Ln, Function::Ln },
    { Action::Exp, Function::Exp },
    { Action::Log2, Function::Log2 },
    { Action::Pow2, Function::Pow2 },
    { Action::Floor, Function::Floor },
    { Action::Ceil, Function::Ceil }
};

// Mapping of a binary operator action to its calculator operator character
struct OperatorAction
{
    Action action;           // Button or key action
    char op;                 // Calculator operator character
};

// Actions that enter a binary operator
static const OperatorAction OPERATOR_ACTIONS[] =
{
    { Action::Add, '+' },
    { Action::Subtract, '-' },
    { Action::Multiply, '*' },
    { Action::Divide, '/' },
    { Action::Power, '^' },
    { Action::Root, 'r' },
    { Action::Modulo, 'm' },
    { Action::Permutation, 'P' },
    { Action::Combination, 'C' }
};

// Keyboard key bound to an action
struct KeyBinding
{
    int key;                 // Key code
    Action action;           // Action triggered by the key
};

// Keyboard shortcuts of the scientific functions (lower case: first function, upper case: second function)
static const KeyBinding SCIENTIFIC_KEYS[] =
{
    { TK_TAB, Action::Shift },
    { TK_BACKTAB, Action::Shift },
    { 'd', Action::AngleMode },
    { 'D', Action::FixedExponent },
    { 'z', Action::MemoryStore },
    { 'Z', Action::MemoryClear },
    { 'm', Action::MemoryAdd },
    { 'M', Action::MemorySubtract },
    { 'v', Action::MemoryRecall },
    { 'V', Action::Random },
    { 'p', Action::Pi },
    { 'P', Action::Euler },
    { 'i', Action::Sin },
    { 'I', Action::ArcSin },
    { 'o', Action::Cos },
    { 'O', Action::ArcCos },
    { 't', Action::Tan },
    { 'T', Action::ArcTan },
    { 'j', Action::Sinh },
    { 'J', Action::ArcSinh },
    { 'k', Action::Cosh },
    { 'K', Action::ArcCosh },
    { 'u', Action::Tanh },
    { 'U', Action::ArcTanh },
    { 'y', Action::Power },
    { '^', Action::Power },
    { 'Y', Action::Root },
    { 'w', Action::Cube },
    { 'W', Action::CubeRoot },
    { 'f', Action::Factorial },
    { '!', Action::Factorial },
    { 'F', Action::Abs },
    { 'g', Action::Log10 },
    { 'G', Action::Pow10 },
    { 'l', Action::Ln },
    { 'L', Action::Exp },
    { 'b', Action::Log2 },
    { 'B', Action::Pow2 },
    { 'a', Action::Modulo },
    { 'A', Action::Exponent },
    { 'h', Action::Permutation },
    { 'H', Action::Combination },
    { '[', Action::Floor },
    { ']', Action::Ceil }
};

// Shortcut keys shown on the bottom border
static const char *const SHORTCUT_KEYS[] = { "F8", "F9", "F10" };

// Shortcut descriptions shown on the bottom border
static const char *const SHORTCUT_LABELS[] = { "About", "Help", "Exit" };

// Number of shortcuts on the bottom border
static const int SHORTCUT_COUNT = 3;

// One row of the help dialog: a key and its description
struct HelpEntry
{
    const char *key_ptr;           // Key or key combination
    const char *description_ptr;   // What the key does
};

// Help entries of the standard keys (left column of the help dialog)
static const HelpEntry HELP_STANDARD[] =
{
    { "0-9 . ,", "Digits and decimal point" },
    { "+ -", "Add, subtract" },
    { "* x /", "Multiply, divide" },
    { "( )", "Parentheses" },
    { "Enter =", "Calculate result" },
    { "%", "Percent" },
    { "N", "Change sign (±)" },
    { "Q", "Square (x²)" },
    { "S", "Square root (√x)" },
    { "R", "Reciprocal (1/x)" },
    { "Backspace", "Delete last digit" },
    { "Delete E", "Clear entry (CE)" },
    { "Esc C", "Clear all (C)" },
    { "", "" },
    { "F8", "About" },
    { "F9", "Help" },
    { "F10", "Exit" }
};

// Help entries of the scientific keys (right column of the help dialog)
static const HelpEntry HELP_SCIENTIFIC[] =
{
    { "Tab", "SHIFT on / off" },
    { "d D", "DRG / F-E" },
    { "z Z", "MS / MC" },
    { "m M", "M+ / M-" },
    { "v V", "MR / RND" },
    { "p P", "π / e" },
    { "i I", "sin / sin⁻¹" },
    { "o O", "cos / cos⁻¹" },
    { "t T", "tan / tan⁻¹" },
    { "j J", "sinh / sinh⁻¹" },
    { "k K", "cosh / cosh⁻¹" },
    { "u U", "tanh / tanh⁻¹" },
    { "y ^ Y", "xʸ / ʸ√x" },
    { "w W", "x³ / ∛x" },
    { "f ! F", "n! / |x|" },
    { "g G", "log / 10ˣ" },
    { "l L", "ln / eˣ" },
    { "b B", "log₂ / 2ˣ" },
    { "a A", "mod / EXP" },
    { "h H", "nPr / nCr" },
    { "[ ]", "⌊x⌋ / ⌈x⌉" }
};

// Explanations shown below the key tables in the help dialog
static const char *const HELP_NOTES[] =
{
    "Using SHIFT:",
    "  Press Tab or click SHIFT, then a key to run its second",
    "  function. SHIFT turns off after one key. Upper case",
    "  letters run the second function directly (I = sin⁻¹).",
    "",
    "Calculation rules:",
    "  Functions apply to the shown value or the last ( ) group.",
    "  Order:  xʸ ʸ√x  >  nPr nCr  >  × ÷ mod  >  + -",
    "  xʸ is right associative: 2 ^ 3 ^ 2 = 2 ^ 9 = 512.",
    "  Missing ) are closed automatically by Enter.",
    "  2(3) and (2)(3) multiply implicitly.",
    "  Percent: 200 + 10 % = 220,  50 × 10 % = 5.",
    "  n! of a non-integer uses the gamma function.",
    "",
    "Number entry and modes:",
    "  EXP enters an exponent: 1.5 A 3 N gives 1.5e-3.",
    "  DRG cycles DEG → RAD → GRAD for trigonometric functions.",
    "  F-E switches the display to scientific notation.",
    "  Memory (MS MR M+ M- MC) is kept when C clears all.",
    "",
    "Examples:",
    "  2 y 1 0 Enter      1024",
    "  2 7 Y 3 Enter      3      (cube root of 27)",
    "  9 0 i              1      (sin 90° in DEG)",
    "  5 H 2 Enter        10     (5 choose 2)",
    "",
    "Status line on the display:",
    "  DEG RAD GRAD  Angle unit       SHIFT  Second functions on",
    "  M             Memory in use    F-E    Scientific notation",
    "",
    "Mouse:",
    "  Click buttons and the shortcut labels on the bottom",
    "  border. The mouse wheel scrolls this help."
};

// Width of the key column in the help dialog
static const int HELP_KEY_WIDTH = 13;

// Width of one column (key and description) in the help dialog
static const int HELP_COLUMN_WIDTH = 46;

// Default style of the main window
static const Style STYLE_BASE(FG_DEFAULT, BG_DEFAULT);

// Style of the main border
static const Style STYLE_BORDER(FG_CYAN, BG_DEFAULT, true);

// Style of the application title
static const Style STYLE_TITLE(FG_BRIGHT_YELLOW, BG_DEFAULT, true);

// Style of shortcut keys on the bottom border
static const Style STYLE_SHORTCUT_KEY(FG_BRIGHT_YELLOW, BG_DEFAULT, true);

// Style of shortcut descriptions on the bottom border
static const Style STYLE_SHORTCUT_LABEL(FG_DEFAULT, BG_DEFAULT);

// Style of a hovered shortcut on the bottom border
static const Style STYLE_SHORTCUT_HOVER(FG_BLACK, BG_CYAN, true);

// Style of the display background and border
static const Style STYLE_DISPLAY(FG_WHITE, BG_BLACK);

// Style of the expression line in the display
static const Style STYLE_EXPRESSION(FG_WHITE, BG_BLACK);

// Style of the value line in the display
static const Style STYLE_VALUE(FG_BRIGHT_WHITE, BG_BLACK, true);

// Style of an error message in the display
static const Style STYLE_ERROR(FG_BRIGHT_RED, BG_BLACK, true);

// Style of the open parenthesis indicator in the display
static const Style STYLE_PARENS(FG_BRIGHT_YELLOW, BG_BLACK, true);

// Style of status indicators on the display border
static const Style STYLE_STATUS(FG_BRIGHT_CYAN, BG_BLACK, true);

// Style of the SHIFT indicator on the display border
static const Style STYLE_STATUS_SHIFT(FG_BLACK, BG_BRIGHT_YELLOW, true);

// Style of a button that was just pressed
static const Style STYLE_PRESSED(FG_BRIGHT_WHITE, BG_GREEN, true);

// Style of the SHIFT button while SHIFT is active
static const Style STYLE_SHIFT_ACTIVE(FG_BLACK, BG_BRIGHT_YELLOW, true);

// Style of dialog background and text
static const Style STYLE_DIALOG(FG_BRIGHT_WHITE, BG_BLUE);

// Style of dialog border
static const Style STYLE_DIALOG_BORDER(FG_BRIGHT_WHITE, BG_BLUE, true);

// Style of dialog title
static const Style STYLE_DIALOG_TITLE(FG_BRIGHT_YELLOW, BG_BLUE, true);

// Style of the dialog CLOSE button
static const Style STYLE_CLOSE(FG_BRIGHT_WHITE, BG_CYAN, true);

// Style of the hovered dialog CLOSE button
static const Style STYLE_CLOSE_HOVER(FG_BRIGHT_WHITE, BG_MAGENTA, true);

/*
 * Returns the style of a button.
 *
 * Parameters:
 * - kind: Visual group of the button.
 * - hover: True when the mouse is over the button.
 *
 * Returns: Button style.
 */
static Style buttonStyle(ButtonKind kind, bool hover)
{
    switch (kind)
    {
        case ButtonKind::Digit:

            return hover ? Style(FG_BRIGHT_WHITE, BG_MAGENTA, true) : Style(FG_BRIGHT_WHITE, BG_GRAY, true);

        case ButtonKind::Operator:

            return hover ? Style(FG_BRIGHT_WHITE, BG_MAGENTA, true) : Style(FG_BRIGHT_WHITE, BG_CYAN, true);

        case ButtonKind::Function:

        case ButtonKind::Scientific:

            return hover ? Style(FG_BRIGHT_WHITE, BG_BRIGHT_BLUE, true) : Style(FG_BRIGHT_WHITE, BG_BLUE, true);

        case ButtonKind::Clear:

            return hover ? Style(FG_BRIGHT_WHITE, BG_BRIGHT_RED, true) : Style(FG_BRIGHT_WHITE, BG_RED, true);

        case ButtonKind::Equals:

            return hover ? Style(FG_BRIGHT_WHITE, BG_MAGENTA, true) : Style(FG_BRIGHT_WHITE, BG_YELLOW, true);

        case ButtonKind::Memory:

            return hover ? Style(FG_BRIGHT_WHITE, BG_MAGENTA, true) : Style(FG_BRIGHT_CYAN, BG_BLACK, true);

        case ButtonKind::Shift:

            return hover ? Style(FG_BLACK, BG_BRIGHT_YELLOW, true) : Style(FG_BLACK, BG_YELLOW, true);
    }

    return STYLE_BASE;
}

/*
 * Pads a UTF-8 string with spaces to a given number of characters.
 *
 * Parameters:
 * - text: Text to pad.
 * - width: Wanted number of characters.
 *
 * Returns: Padded text (unchanged when already long enough).
 */
static std::string padRight(const std::string &text, int width)
{
    int length = utf8Length(text);

    if (length >= width)
    {
        return text;
    }

    return text + std::string(static_cast<size_t>(width - length), ' ');
}

/*
 * Formats one help entry as key column followed by description.
 *
 * Parameters:
 * - entry: Help entry.
 *
 * Returns: Formatted text.
 */
static std::string formatHelpEntry(const HelpEntry &entry)
{
    std::string text = padRight(std::string("  ") + entry.key_ptr, HELP_KEY_WIDTH + 2);

    return text + entry.description_ptr;
}

/*
 * Builds the lines of the help dialog: standard and scientific keys side by side when they fit,
 * otherwise one below the other.
 *
 * Parameters:
 * - maxWidth: Maximum width of a line in characters.
 *
 * Returns: Help lines.
 */
static std::vector<std::string> buildHelpLines(int maxWidth)
{
    std::vector<std::string> lines;
    size_t leftCount = sizeof(HELP_STANDARD) / sizeof(HELP_STANDARD[0]);
    size_t rightCount = sizeof(HELP_SCIENTIFIC) / sizeof(HELP_SCIENTIFIC[0]);
    size_t count = std::max(leftCount, rightCount);
    std::string footer = "↑ ↓ PgUp PgDn Home End scroll    Enter Esc Space close";

    if (maxWidth < 2 * HELP_COLUMN_WIDTH)
    {
        lines.push_back("Standard keys:");
        lines.push_back("");

        for (const HelpEntry &entry : HELP_STANDARD)
        {
            lines.push_back(formatHelpEntry(entry));
        }

        lines.push_back("");
        lines.push_back("Scientific keys (first / second function):");
        lines.push_back("");

        for (const HelpEntry &entry : HELP_SCIENTIFIC)
        {
            lines.push_back(formatHelpEntry(entry));
        }

        lines.push_back("");

        for (const char *note_ptr : HELP_NOTES)
        {
            lines.push_back(note_ptr);
        }

        lines.push_back("");
        lines.push_back("↑ ↓ PgUp PgDn Home End scroll");
        lines.push_back("Enter Esc Space close");

        return lines;
    }

    lines.push_back(padRight("Standard keys:", HELP_COLUMN_WIDTH) + "Scientific keys (first / second function):");
    lines.push_back("");

    for (size_t index = 0; index < count; index++)
    {
        std::string left;
        std::string right;

        if (index < leftCount)
        {
            left = formatHelpEntry(HELP_STANDARD[index]);
        }

        if (index < rightCount)
        {
            right = formatHelpEntry(HELP_SCIENTIFIC[index]);
        }

        std::string line = padRight(left, HELP_COLUMN_WIDTH) + right;

        while (!line.empty() && line.back() == ' ')
        {
            line.pop_back();
        }

        lines.push_back(line);
    }

    lines.push_back("");

    for (const char *note_ptr : HELP_NOTES)
    {
        lines.push_back(note_ptr);
    }

    lines.push_back("");
    lines.push_back(footer);

    return lines;
}

/*
 * Maps a key to a calculator action.
 *
 * Parameters:
 * - key: Key code.
 *
 * Returns: Action or Action::None.
 */
static Action keyToAction(int key)
{
    if (key >= '0' && key <= '9')
    {
        return static_cast<Action>(static_cast<int>(Action::Digit0) + (key - '0'));
    }

    for (const KeyBinding &binding : SCIENTIFIC_KEYS)
    {
        if (binding.key == key)
        {
            return binding.action;
        }
    }

    switch (key)
    {
        case '.':

        case ',':

            return Action::Dot;

        case '+':

            return Action::Add;

        case '-':

            return Action::Subtract;

        case '*':

        case 'x':

        case 'X':

            return Action::Multiply;

        case '/':

            return Action::Divide;

        case '=':

        case TK_ENTER:

            return Action::Equals;

        case '(':

            return Action::LeftParen;

        case ')':

            return Action::RightParen;

        case '%':

            return Action::Percent;

        case 'n':

        case 'N':

            return Action::Negate;

        case 'q':

        case 'Q':

            return Action::Square;

        case 's':

        case 'S':

            return Action::SquareRoot;

        case 'r':

        case 'R':

            return Action::Reciprocal;

        case TK_BACKSPACE:

            return Action::Backspace;

        case TK_DELETE:

        case 'e':

        case 'E':

            return Action::ClearEntry;

        case TK_ESCAPE:

        case 'c':

        case 'C':

            return Action::Clear;

        default:

            return Action::None;
    }
}

/*
 * Returns a random number from 0 (inclusive) to 1 (exclusive).
 *
 * Returns: Random number.
 */
static double randomValue()
{
    // Random number generator seeded once from the system
    static std::mt19937_64 generator(std::random_device{}());
    std::uniform_real_distribution<double> distribution(0.0, 1.0);

    return distribution(generator);
}

/*
 * Creates the application.
 */
App::App()
    : dialog(DialogType::None), running(false), tooSmall(false), showScientific(false), shiftActive(false),
      helpScroll(0), helpMaxScroll(0), buttonHeight(1), hoverButton(-1), hoverClose(false), hoverShortcut(-1),
      flashButton(-1)
{
    buttonRects.resize(static_cast<size_t>(BUTTON_COUNT));
    shortcutRects.resize(static_cast<size_t>(SHORTCUT_COUNT));
}

/*
 * Runs the application until the user exits.
 *
 * Returns: Process exit code.
 */
int App::run()
{
    if (!terminal.open())
    {
        std::fprintf(stderr, "%s: an interactive terminal is required.\n", APP_NAME);

        return 1;
    }

    running = true;
    bool redraw = true;

    while (running && !Terminal::quitRequested())
    {
        if (redraw)
        {
            render();
            redraw = false;
        }

        InputEvent event;
        int timeout = flashButton >= 0 ? FLASH_MS / 3 : 1000;

        if (terminal.readEvent(event, timeout))
        {
            redraw = handleEvent(event);
        }

        if (flashButton >= 0)
        {
            auto elapsed = std::chrono::steady_clock::now() - flashStart;

            if (elapsed >= std::chrono::milliseconds(FLASH_MS))
            {
                flashButton = -1;
                redraw = true;
            }
        }
    }

    terminal.close();

    return 0;
}

/*
 * Calculates positions of the display and the buttons for the current screen size.
 * The scientific panel is shown left of the standard panel when the terminal is wide enough.
 */
void App::computeLayout()
{
    // Candidate button heights and vertical gaps, from the most to the least spacious
    static const int OPTIONS[][2] = { { 3, 1 }, { 1, 1 }, { 1, 0 } };
    int width = screen.width();
    int height = screen.height();
    int innerWidth = width - 4;
    int innerHeight = height - 4;
    int verticalGap = -1;
    int totalHeight = 0;
    tooSmall = true;

    for (const auto &option : OPTIONS)
    {
        int needed = DISPLAY_HEIGHT + 1 + GRID_ROWS * option[0] + (GRID_ROWS - 1) * option[1];

        if (needed <= innerHeight)
        {
            buttonHeight = option[0];
            verticalGap = option[1];
            totalHeight = needed;
            break;
        }
    }

    if (verticalGap < 0)
    {
        return;
    }

    int columns = 0;
    int horizontalGap = 0;
    int panelGap = 0;
    int buttonWidth = 0;

    // First try the scientific layout, then fall back to the standard panel only
    for (int attempt = 0; attempt < 2; attempt++)
    {
        showScientific = attempt == 0;
        columns = showScientific ? SCIENTIFIC_COLUMNS + STANDARD_COLUMNS : STANDARD_COLUMNS;
        int minWidth = showScientific ? MIN_SCIENTIFIC_BUTTON_WIDTH : MIN_BUTTON_WIDTH;
        horizontalGap = innerWidth >= columns * 9 + (columns - 1) * 2 + 2 ? 2 : 1;
        panelGap = showScientific ? horizontalGap : 0;
        buttonWidth = std::min(MAX_BUTTON_WIDTH, (innerWidth - (columns - 1) * horizontalGap - panelGap) / columns);

        if (buttonWidth >= minWidth)
        {
            tooSmall = false;
            break;
        }
    }

    if (tooSmall)
    {
        showScientific = false;

        return;
    }

    int totalWidth = columns * buttonWidth + (columns - 1) * horizontalGap + panelGap;
    int left = (width - totalWidth) / 2;
    int top = (height - totalHeight) / 2;
    displayRect = { left, top, totalWidth, DISPLAY_HEIGHT };
    int gridTop = top + DISPLAY_HEIGHT + 1;
    int standardLeft = left;

    if (showScientific)
    {
        standardLeft = left + SCIENTIFIC_COLUMNS * (buttonWidth + horizontalGap) + panelGap;
    }

    for (int index = 0; index < BUTTON_COUNT; index++)
    {
        const ButtonDef &def = BUTTONS[index];
        Rect &rect = buttonRects[static_cast<size_t>(index)];

        if (def.scientific && !showScientific)
        {
            rect = Rect();
            continue;
        }

        int panelLeft = def.scientific ? left : standardLeft;
        rect.x = panelLeft + def.column * (buttonWidth + horizontalGap);
        rect.y = gridTop + def.row * (buttonHeight + verticalGap);
        rect.w = def.span * buttonWidth + (def.span - 1) * horizontalGap;
        rect.h = buttonHeight;
    }
}

/*
 * Draws the whole frame and sends it to the terminal.
 */
void App::render()
{
    int width = 0;
    int height = 0;
    terminal.getSize(width, height);
    screen.resize(width, height);
    computeLayout();
    screen.clear(STYLE_BASE);
    drawFrame();

    if (tooSmall)
    {
        std::string message = "Terminal too small";
        int x = std::max(0, (width - utf8Length(message)) / 2);
        screen.putText(x, height / 2, message, STYLE_TITLE);
    }
    else
    {
        drawCalculator();
    }

    if (dialog != DialogType::None)
    {
        drawDialog();
    }

    terminal.write(screen.render());
}

/*
 * Draws the outer border, title and shortcut bar.
 */
void App::drawFrame()
{
    int width = screen.width();
    int height = screen.height();
    screen.drawBox(0, 0, width, height, STYLE_BORDER, BoxType::Double);
    std::string title = std::string(" ") + APP_NAME + " " + getVersionString() + " ";
    int titleX = std::max(1, (width - utf8Length(title)) / 2);
    screen.putText(titleX, 0, title, STYLE_TITLE);
    int x = 2;

    for (int index = 0; index < SHORTCUT_COUNT; index++)
    {
        bool hover = index == hoverShortcut;
        Style keyStyle = hover ? STYLE_SHORTCUT_HOVER : STYLE_SHORTCUT_KEY;
        Style labelStyle = hover ? STYLE_SHORTCUT_HOVER : STYLE_SHORTCUT_LABEL;
        Rect &rect = shortcutRects[static_cast<size_t>(index)];
        rect.x = x;
        rect.y = height - 1;
        rect.h = 1;
        x += screen.putText(x, height - 1, " ", labelStyle);
        x += screen.putText(x, height - 1, SHORTCUT_KEYS[index], keyStyle);
        x += screen.putText(x, height - 1, " ", labelStyle);
        x += screen.putText(x, height - 1, SHORTCUT_LABELS[index], labelStyle);
        x += screen.putText(x, height - 1, " ", labelStyle);
        rect.w = x - rect.x;
        x += 1;
    }

    // Keep the right corner intact when the terminal is very narrow
    screen.putText(width - 1, height - 1, "╝", STYLE_BORDER);
}

/*
 * Draws the status indicators (angle mode, SHIFT, memory, notation) on the display border.
 */
void App::drawStatus()
{
    int y = displayRect.y + displayRect.h - 1;
    int x = displayRect.x + 2;
    int right = displayRect.x + displayRect.w - 2;
    std::vector<std::string> items;
    items.push_back(calculator.getAngleModeText());

    if (shiftActive)
    {
        items.push_back("SHIFT");
    }

    if (calculator.hasMemory())
    {
        items.push_back("M");
    }

    if (calculator.isScientificNotation())
    {
        items.push_back("F-E");
    }

    for (const std::string &item : items)
    {
        std::string text = " " + item + " ";

        if (x + utf8Length(text) > right)
        {
            break;
        }

        x += screen.putText(x, y, text, item == "SHIFT" ? STYLE_STATUS_SHIFT : STYLE_STATUS);
        x += 1;
    }
}

/*
 * Draws the calculator display and buttons.
 */
void App::drawCalculator()
{
    // Display
    screen.fillRect(displayRect.x, displayRect.y, displayRect.w, displayRect.h, STYLE_DISPLAY);
    screen.drawBox(displayRect.x, displayRect.y, displayRect.w, displayRect.h, STYLE_DISPLAY, BoxType::Single);
    int innerLeft = displayRect.x + 2;
    int innerWidth = displayRect.w - 4;
    int innerRight = innerLeft + innerWidth;
    int parens = calculator.getOpenParens();
    int expressionWidth = innerWidth;

    if (parens > 0)
    {
        std::string indicator = "(" + std::to_string(parens);
        screen.putText(innerLeft, displayRect.y + 1, indicator, STYLE_PARENS);
        expressionWidth -= utf8Length(indicator) + 1;
    }

    std::string expression = calculator.getExpressionText();

    if (utf8Length(expression) > expressionWidth)
    {
        expression = "…" + utf8Tail(expression, expressionWidth - 1);
    }

    screen.putText(innerRight - utf8Length(expression), displayRect.y + 1, expression, STYLE_EXPRESSION);
    std::string value = calculator.getDisplayText();

    if (utf8Length(value) > innerWidth)
    {
        value = "…" + utf8Tail(value, innerWidth - 1);
    }

    Style valueStyle = calculator.hasError() ? STYLE_ERROR : STYLE_VALUE;
    screen.putText(innerRight - utf8Length(value), displayRect.y + 2, value, valueStyle);
    drawStatus();

    // Buttons
    for (int index = 0; index < BUTTON_COUNT; index++)
    {
        const ButtonDef &def = BUTTONS[index];

        if (def.scientific && !showScientific)
        {
            continue;
        }

        const Rect &rect = buttonRects[static_cast<size_t>(index)];
        bool hasShift = def.shiftLabel_ptr != nullptr;
        Style style = buttonStyle(def.kind, index == hoverButton && dialog == DialogType::None);
        Style altStyle = style;
        altStyle.bold = false;
        altStyle.fg = FG_BRIGHT_YELLOW;
        std::string label = def.label_ptr;
        std::string altLabel = hasShift ? def.shiftLabel_ptr : "";

        if (shiftActive && hasShift)
        {
            // The second function is active: show it as the main caption
            std::swap(label, altLabel);
            style.fg = FG_BRIGHT_YELLOW;
            altStyle.fg = FG_WHITE;
        }

        if (def.action == Action::Shift && shiftActive)
        {
            style = STYLE_SHIFT_ACTIVE;
        }

        if (index == flashButton)
        {
            style = STYLE_PRESSED;
            altStyle = STYLE_PRESSED;
            altStyle.bold = false;
        }

        screen.fillRect(rect.x, rect.y, rect.w, rect.h, style);
        int labelX = rect.x + (rect.w - utf8Length(label)) / 2;
        screen.putText(labelX, rect.y + rect.h / 2, label, style);

        if (hasShift && rect.h >= 3)
        {
            // Tall buttons also show the other function in the top row
            int altX = rect.x + (rect.w - utf8Length(altLabel)) / 2;
            screen.putText(altX, rect.y, altLabel, altStyle);
        }
    }
}

/*
 * Draws the open dialog on top of the calculator.
 */
void App::drawDialog()
{
    std::string title;
    std::vector<std::string> lines;
    bool centered = false;

    if (dialog == DialogType::About)
    {
        title = " About ";
        centered = true;
        lines.push_back(APP_NAME);
        lines.push_back("Scientific terminal calculator");
        lines.push_back("");
        lines.push_back("Version " + getVersionString());
        lines.push_back("");
        lines.push_back(std::string("Copyright © ") + APP_COPYRIGHT);
    }
    else
    {
        title = " Help ";
        lines = buildHelpLines(screen.width() - 8);
    }

    std::string closeLabel = "[ CLOSE ]";
    int contentWidth = utf8Length(title) + 4;

    for (const std::string &line : lines)
    {
        contentWidth = std::max(contentWidth, utf8Length(line));
    }

    int lineCount = static_cast<int>(lines.size());
    int dialogWidth = std::min(contentWidth + 6, screen.width());
    int dialogHeight = std::min(lineCount + 6, std::max(7, screen.height() - 2));
    int visibleLines = dialogHeight - 6;
    helpMaxScroll = std::max(0, lineCount - visibleLines);
    helpScroll = std::min(helpScroll, helpMaxScroll);
    int scroll = dialog == DialogType::Help ? helpScroll : 0;
    int dialogX = std::max(0, (screen.width() - dialogWidth) / 2);
    int dialogY = std::max(0, (screen.height() - dialogHeight) / 2);
    screen.fillRect(dialogX, dialogY, dialogWidth, dialogHeight, STYLE_DIALOG);
    screen.drawBox(dialogX, dialogY, dialogWidth, dialogHeight, STYLE_DIALOG_BORDER, BoxType::Double);
    screen.putText(dialogX + (dialogWidth - utf8Length(title)) / 2, dialogY, title, STYLE_DIALOG_TITLE);
    int textRight = dialogX + dialogWidth - 2;

    for (int row = 0; row < visibleLines && scroll + row < lineCount; row++)
    {
        int index = scroll + row;
        std::string line = lines[static_cast<size_t>(index)];
        int x = dialogX + 3;

        if (centered)
        {
            x = dialogX + (dialogWidth - utf8Length(line)) / 2;
        }

        int room = textRight - x;

        if (utf8Length(line) > room)
        {
            // Clip lines that do not fit into a narrow dialog
            std::string clipped;
            int count = 0;
            size_t position = 0;

            while (position < line.size() && count < room)
            {
                size_t next = position + 1;

                while (next < line.size() && (static_cast<unsigned char>(line[next]) & 0xC0) == 0x80)
                {
                    next++;
                }

                clipped += line.substr(position, next - position);
                position = next;
                count++;
            }

            line = clipped;
        }

        Style style = (centered && index == 0) ? STYLE_DIALOG_TITLE : STYLE_DIALOG;
        screen.putText(x, dialogY + 2 + row, line, style);
    }

    if (dialog == DialogType::Help && helpMaxScroll > 0)
    {
        // Scroll indicators on the right border
        int indicatorX = dialogX + dialogWidth - 1;

        if (helpScroll > 0)
        {
            screen.putText(indicatorX, dialogY + 2, "▲", STYLE_DIALOG_TITLE);
        }

        if (helpScroll < helpMaxScroll)
        {
            screen.putText(indicatorX, dialogY + 1 + visibleLines, "▼", STYLE_DIALOG_TITLE);
        }
    }

    closeRect.w = utf8Length(closeLabel);
    closeRect.h = 1;
    closeRect.x = dialogX + (dialogWidth - closeRect.w) / 2;
    closeRect.y = dialogY + dialogHeight - 3;
    screen.putText(closeRect.x, closeRect.y, closeLabel, hoverClose ? STYLE_CLOSE_HOVER : STYLE_CLOSE);
}

/*
 * Scrolls the help dialog.
 *
 * Parameters:
 * - delta: Number of lines to scroll (negative scrolls up).
 *
 * Returns: True if the scroll position changed.
 */
bool App::scrollHelp(int delta)
{
    int newScroll = std::max(0, std::min(helpMaxScroll, helpScroll + delta));

    if (newScroll == helpScroll)
    {
        return false;
    }

    helpScroll = newScroll;

    return true;
}

/*
 * Handles one input event.
 *
 * Parameters:
 * - event: Event to handle.
 *
 * Returns: True if the screen must be redrawn.
 */
bool App::handleEvent(const InputEvent &event)
{
    switch (event.type)
    {
        case EventType::Key:

            return handleKey(event.key);

        case EventType::Mouse:

            return handleMouse(event);

        case EventType::Resize:
            screen.invalidate();

            return true;

        case EventType::None:
            break;
    }

    return false;
}

/*
 * Opens a dialog.
 *
 * Parameters:
 * - type: Dialog to open.
 */
void App::openDialog(DialogType type)
{
    dialog = type;
    hoverClose = false;
    hoverButton = -1;
    helpScroll = 0;
}

/*
 * Handles a key press.
 *
 * Parameters:
 * - key: Key code.
 *
 * Returns: True if the screen must be redrawn.
 */
bool App::handleKey(int key)
{
    if (key == TK_F10)
    {
        running = false;

        return false;
    }

    if (key == TK_F8)
    {
        openDialog(DialogType::About);

        return true;
    }

    if (key == TK_F9)
    {
        openDialog(DialogType::Help);

        return true;
    }

    if (dialog != DialogType::None)
    {
        if (key == TK_ENTER || key == TK_ESCAPE || key == ' ')
        {
            dialog = DialogType::None;

            return true;
        }

        if (dialog == DialogType::Help)
        {
            int page = std::max(1, screen.height() - 10);

            switch (key)
            {
                case TK_UP:

                    return scrollHelp(-1);

                case TK_DOWN:

                    return scrollHelp(1);

                case TK_PAGE_UP:

                    return scrollHelp(-page);

                case TK_PAGE_DOWN:

                    return scrollHelp(page);

                case TK_HOME:

                    return scrollHelp(-helpMaxScroll);

                case TK_END:

                    return scrollHelp(helpMaxScroll);

                default:
                    break;
            }
        }

        return false;
    }

    Action action = keyToAction(key);

    if (action == Action::None)
    {
        return false;
    }

    performAction(applyShift(action));

    return true;
}

/*
 * Handles a mouse event.
 *
 * Parameters:
 * - event: Mouse event.
 *
 * Returns: True if the screen must be redrawn.
 */
bool App::handleMouse(const InputEvent &event)
{
    if (event.wheel != 0)
    {
        if (dialog == DialogType::Help)
        {
            return scrollHelp(event.wheel * WHEEL_SCROLL_LINES);
        }

        return false;
    }

    int newHoverButton = -1;
    int newHoverShortcut = -1;
    bool newHoverClose = false;

    if (dialog != DialogType::None)
    {
        newHoverClose = closeRect.contains(event.x, event.y);
    }
    else if (!tooSmall)
    {
        for (int index = 0; index < BUTTON_COUNT; index++)
        {
            if (buttonRects[static_cast<size_t>(index)].contains(event.x, event.y))
            {
                newHoverButton = index;
                break;
            }
        }
    }

    for (int index = 0; index < SHORTCUT_COUNT; index++)
    {
        if (shortcutRects[static_cast<size_t>(index)].contains(event.x, event.y))
        {
            newHoverShortcut = index;
            break;
        }
    }

    bool changed = newHoverButton != hoverButton || newHoverShortcut != hoverShortcut || newHoverClose != hoverClose;
    hoverButton = newHoverButton;
    hoverShortcut = newHoverShortcut;
    hoverClose = newHoverClose;

    if (!event.pressed || event.motion || event.button != 0)
    {
        return changed;
    }

    if (hoverShortcut == 0)
    {
        openDialog(DialogType::About);

        return true;
    }

    if (hoverShortcut == 1)
    {
        openDialog(DialogType::Help);

        return true;
    }

    if (hoverShortcut == 2)
    {
        running = false;

        return false;
    }

    if (dialog != DialogType::None)
    {
        if (hoverClose)
        {
            dialog = DialogType::None;
            hoverClose = false;
            hoverButton = -1;

            return true;
        }

        return changed;
    }

    if (hoverButton >= 0)
    {
        performAction(applyShift(BUTTONS[hoverButton].action));

        return true;
    }

    return changed;
}

/*
 * Returns the action of a key with SHIFT applied: the second function when SHIFT is active.
 *
 * Parameters:
 * - action: Primary action of the key.
 *
 * Returns: Action to perform.
 */
Action App::applyShift(Action action) const
{
    if (!shiftActive)
    {
        return action;
    }

    for (const ButtonDef &def : BUTTONS)
    {
        if (def.action == action && def.shiftAction != Action::None)
        {
            return def.shiftAction;
        }
    }

    return action;
}

/*
 * Executes a calculator action and flashes its button.
 *
 * Parameters:
 * - action: Action to perform.
 */
void App::performAction(Action action)
{
    int actionIndex = static_cast<int>(action);
    int digit0Index = static_cast<int>(Action::Digit0);
    int digit9Index = static_cast<int>(Action::Digit9);
    bool handled = false;

    if (actionIndex >= digit0Index && actionIndex <= digit9Index)
    {
        calculator.inputDigit(static_cast<char>('0' + actionIndex - digit0Index));
        handled = true;
    }

    for (const FunctionAction &entry : FUNCTION_ACTIONS)
    {
        if (!handled && entry.action == action)
        {
            calculator.applyFunction(entry.function);
            handled = true;
        }
    }

    for (const OperatorAction &entry : OPERATOR_ACTIONS)
    {
        if (!handled && entry.action == action)
        {
            calculator.inputOperator(entry.op);
            handled = true;
        }
    }

    if (!handled)
    {
        switch (action)
        {
            case Action::Dot:
                calculator.inputDot();
                break;

            case Action::Equals:
                calculator.inputEquals();
                break;

            case Action::ClearEntry:
                calculator.clearEntry();
                break;

            case Action::Clear:
                calculator.clearAll();
                break;

            case Action::Backspace:
                calculator.backspace();
                break;

            case Action::LeftParen:
                calculator.inputLeftParen();
                break;

            case Action::RightParen:
                calculator.inputRightParen();
                break;

            case Action::Percent:
                calculator.percent();
                break;

            case Action::AngleMode:
                calculator.cycleAngleMode();
                break;

            case Action::FixedExponent:
                calculator.toggleScientificNotation();
                break;

            case Action::MemoryStore:
                calculator.memoryStore();
                break;

            case Action::MemoryClear:
                calculator.memoryClear();
                break;

            case Action::MemoryAdd:
                calculator.memoryAdd(false);
                break;

            case Action::MemorySubtract:
                calculator.memoryAdd(true);
                break;

            case Action::MemoryRecall:
                calculator.memoryRecall();
                break;

            case Action::Random:
                calculator.inputConstant(randomValue());
                break;

            case Action::Pi:
                calculator.inputConstant(PI);
                break;

            case Action::Euler:
                calculator.inputConstant(EULER);
                break;

            case Action::Exponent:
                calculator.inputExponent();
                break;

            default:
                break;
        }
    }

    // SHIFT toggles itself and is released by any other key
    shiftActive = action == Action::Shift ? !shiftActive : false;

    for (int index = 0; index < BUTTON_COUNT; index++)
    {
        if (BUTTONS[index].action == action || BUTTONS[index].shiftAction == action)
        {
            if (!BUTTONS[index].scientific || showScientific)
            {
                flashButton = index;
                flashStart = std::chrono::steady_clock::now();
            }

            break;
        }
    }
}
