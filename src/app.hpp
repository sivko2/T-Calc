#ifndef TCALC_APP_HPP
#define TCALC_APP_HPP

#include <chrono>
#include <string>
#include <vector>

#include "calculator.hpp"
#include "screen.hpp"
#include "terminal.hpp"

// Calculator actions triggered by buttons or keys
enum class Action
{
    None,            // No action
    Digit0,          // Digit 0
    Digit1,          // Digit 1
    Digit2,          // Digit 2
    Digit3,          // Digit 3
    Digit4,          // Digit 4
    Digit5,          // Digit 5
    Digit6,          // Digit 6
    Digit7,          // Digit 7
    Digit8,          // Digit 8
    Digit9,          // Digit 9
    Dot,             // Decimal point
    Add,             // Addition
    Subtract,        // Subtraction
    Multiply,        // Multiplication
    Divide,          // Division
    Equals,          // Evaluate
    ClearEntry,      // CE
    Clear,           // C
    Backspace,       // Delete last digit
    Negate,          // +/-
    Square,          // pow2
    SquareRoot,      // sqrt2
    Reciprocal,      // 1/x
    LeftParen,       // (
    RightParen,      // )
    Percent,         // %
    Shift,           // SHIFT (selects the second function of a key)
    AngleMode,       // DRG: switch between degrees, radians and gradians
    FixedExponent,   // F-E: switch between fixed and scientific notation
    MemoryStore,     // MS
    MemoryClear,     // MC
    MemoryAdd,       // M+
    MemorySubtract,  // M-
    MemoryRecall,    // MR
    Random,          // RND: random number from 0 to 1
    Pi,              // Constant pi
    Euler,           // Constant e
    Sin,             // Sine
    ArcSin,          // Inverse sine
    Cos,             // Cosine
    ArcCos,          // Inverse cosine
    Tan,             // Tangent
    ArcTan,          // Inverse tangent
    Sinh,            // Hyperbolic sine
    ArcSinh,         // Inverse hyperbolic sine
    Cosh,            // Hyperbolic cosine
    ArcCosh,         // Inverse hyperbolic cosine
    Tanh,            // Hyperbolic tangent
    ArcTanh,         // Inverse hyperbolic tangent
    Power,           // x to the power of y
    Root,            // y-th root of x
    Cube,            // x³
    CubeRoot,        // Cube root
    Factorial,       // n!
    Abs,             // Absolute value
    Log10,           // Common logarithm
    Pow10,           // 10 to the power of x
    Ln,              // Natural logarithm
    Exp,             // e to the power of x
    Log2,            // Binary logarithm
    Pow2,            // 2 to the power of x
    Modulo,          // Remainder of division
    Exponent,        // EXP: enter exponent of the number (x·10ⁿ)
    Permutation,     // nPr
    Combination,     // nCr
    Floor,           // Round down
    Ceil             // Round up
};

// Visual group of a calculator button (selects its colors)
enum class ButtonKind
{
    Digit,           // Digits, dot and sign
    Operator,        // Binary operators
    Function,        // Unary functions and parentheses
    Clear,           // CE, C and backspace
    Equals,          // Equals button
    Scientific,      // Scientific functions
    Memory,          // Memory, angle mode and notation keys
    Shift            // SHIFT key
};

// Static definition of one calculator button
struct ButtonDef
{
    const char *label_ptr;       // Button caption (UTF-8)
    Action action;               // Action triggered by the button
    const char *shiftLabel_ptr;  // Caption of the second function (nullptr when there is none)
    Action shiftAction;          // Action triggered while SHIFT is active (Action::None when there is none)
    ButtonKind kind;             // Visual group
    bool scientific;             // True for buttons of the scientific panel
    int row;                     // Grid row
    int column;                  // Grid column inside its panel
    int span;                    // Number of grid columns occupied
};

// Rectangle on screen
struct Rect
{
    int x = 0;               // Left column
    int y = 0;               // Top row
    int w = 0;               // Width
    int h = 0;               // Height

    /*
     * Tells whether a point lies inside the rectangle.
     *
     * Parameters:
     * - px: Column.
     * - py: Row.
     *
     * Returns: True if inside.
     */
    bool contains(int px, int py) const
    {
        return px >= x && py >= y && px < x + w && py < y + h;
    }
};

// Currently open modal dialog
enum class DialogType
{
    None,            // No dialog
    About,           // About dialog (F8)
    Help             // Help dialog (F9)
};

// The T-Calc application: layout, rendering and event handling
class App
{
public:
    App();

    /*
     * Runs the application until the user exits.
     *
     * Returns: Process exit code.
     */
    int run();

private:
    /*
     * Calculates positions of the display and the buttons for the current screen size.
     */
    void computeLayout();

    /*
     * Draws the whole frame and sends it to the terminal.
     */
    void render();

    /*
     * Draws the outer border, title and shortcut bar.
     */
    void drawFrame();

    /*
     * Draws the calculator display and buttons.
     */
    void drawCalculator();

    /*
     * Draws the open dialog on top of the calculator.
     */
    void drawDialog();

    /*
     * Draws the status indicators (angle mode, SHIFT, memory, notation) on the display border.
     */
    void drawStatus();

    /*
     * Scrolls the help dialog.
     *
     * Parameters:
     * - delta: Number of lines to scroll (negative scrolls up).
     *
     * Returns: True if the scroll position changed.
     */
    bool scrollHelp(int delta);

    /*
     * Handles one input event.
     *
     * Parameters:
     * - event: Event to handle.
     *
     * Returns: True if the screen must be redrawn.
     */
    bool handleEvent(const InputEvent &event);

    /*
     * Handles a key press.
     *
     * Parameters:
     * - key: Key code.
     *
     * Returns: True if the screen must be redrawn.
     */
    bool handleKey(int key);

    /*
     * Handles a mouse event.
     *
     * Parameters:
     * - event: Mouse event.
     *
     * Returns: True if the screen must be redrawn.
     */
    bool handleMouse(const InputEvent &event);

    /*
     * Executes a calculator action and flashes its button.
     *
     * Parameters:
     * - action: Action to perform.
     */
    void performAction(Action action);

    /*
     * Returns the action of a key with SHIFT applied: the second function when SHIFT is active.
     *
     * Parameters:
     * - action: Primary action of the key.
     *
     * Returns: Action to perform.
     */
    Action applyShift(Action action) const;

    /*
     * Opens a dialog.
     *
     * Parameters:
     * - type: Dialog to open.
     */
    void openDialog(DialogType type);

    Terminal terminal;                   // Terminal access
    Screen screen;                       // Off-screen buffer
    Calculator calculator;               // Calculator engine
    DialogType dialog;                   // Open dialog
    bool running;                        // False when the application must exit
    bool tooSmall;                       // True when the terminal is too small for the calculator
    bool showScientific;                 // True when the scientific panel fits on the screen
    bool shiftActive;                    // True when SHIFT is active (next key uses its second function)
    int helpScroll;                      // First visible line of the help dialog
    int helpMaxScroll;                   // Largest valid value of helpScroll
    int buttonHeight;                    // Height of one button in rows
    Rect displayRect;                    // Calculator display area
    std::vector<Rect> buttonRects;       // Screen areas of buttons (same order as button table)
    Rect closeRect;                      // CLOSE button of the open dialog
    std::vector<Rect> shortcutRects;     // F8, F9, F10 labels on the bottom border
    int hoverButton;                     // Button under the mouse (-1 for none)
    bool hoverClose;                     // True when the mouse is over the CLOSE button
    int hoverShortcut;                   // Shortcut label under the mouse (-1 for none)
    int flashButton;                     // Button shown as pressed (-1 for none)
    std::chrono::steady_clock::time_point flashStart;   // Time when the flash started
};

#endif
