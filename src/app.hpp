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
    Percent          // %
};

// Visual group of a calculator button (selects its colors)
enum class ButtonKind
{
    Digit,           // Digits, dot and sign
    Operator,        // Binary operators
    Function,        // Unary functions and parentheses
    Clear,           // CE, C and backspace
    Equals           // Equals button
};

// Static definition of one calculator button
struct ButtonDef
{
    const char *label_ptr;   // Button caption (UTF-8)
    Action action;           // Action triggered by the button
    ButtonKind kind;         // Visual group
    int row;                 // Grid row
    int column;              // Grid column
    int span;                // Number of grid columns occupied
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
