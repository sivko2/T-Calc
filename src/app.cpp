#include "app.hpp"

#include <algorithm>
#include <cstdio>

#include "version.hpp"

// Number of rows in the button grid
static const int GRID_ROWS = 7;

// Number of columns in the button grid
static const int GRID_COLUMNS = 4;

// Maximum width of one button in columns
static const int MAX_BUTTON_WIDTH = 12;

// Minimum width of one button in columns
static const int MIN_BUTTON_WIDTH = 5;

// Height of the display box in rows
static const int DISPLAY_HEIGHT = 4;

// Time in milliseconds a pressed button stays highlighted
static const int FLASH_MS = 150;

// Calculator buttons and their position in the grid
static const ButtonDef BUTTONS[] =
{
    { "(", Action::LeftParen, ButtonKind::Function, 0, 0, 2 },
    { ")", Action::RightParen, ButtonKind::Function, 0, 2, 2 },
    { "%", Action::Percent, ButtonKind::Function, 1, 0, 1 },
    { "CE", Action::ClearEntry, ButtonKind::Clear, 1, 1, 1 },
    { "C", Action::Clear, ButtonKind::Clear, 1, 2, 1 },
    { "←", Action::Backspace, ButtonKind::Clear, 1, 3, 1 },
    { "1/x", Action::Reciprocal, ButtonKind::Function, 2, 0, 1 },
    { "x²", Action::Square, ButtonKind::Function, 2, 1, 1 },
    { "√x", Action::SquareRoot, ButtonKind::Function, 2, 2, 1 },
    { "÷", Action::Divide, ButtonKind::Operator, 2, 3, 1 },
    { "7", Action::Digit7, ButtonKind::Digit, 3, 0, 1 },
    { "8", Action::Digit8, ButtonKind::Digit, 3, 1, 1 },
    { "9", Action::Digit9, ButtonKind::Digit, 3, 2, 1 },
    { "×", Action::Multiply, ButtonKind::Operator, 3, 3, 1 },
    { "4", Action::Digit4, ButtonKind::Digit, 4, 0, 1 },
    { "5", Action::Digit5, ButtonKind::Digit, 4, 1, 1 },
    { "6", Action::Digit6, ButtonKind::Digit, 4, 2, 1 },
    { "-", Action::Subtract, ButtonKind::Operator, 4, 3, 1 },
    { "1", Action::Digit1, ButtonKind::Digit, 5, 0, 1 },
    { "2", Action::Digit2, ButtonKind::Digit, 5, 1, 1 },
    { "3", Action::Digit3, ButtonKind::Digit, 5, 2, 1 },
    { "+", Action::Add, ButtonKind::Operator, 5, 3, 1 },
    { "±", Action::Negate, ButtonKind::Digit, 6, 0, 1 },
    { "0", Action::Digit0, ButtonKind::Digit, 6, 1, 1 },
    { ".", Action::Dot, ButtonKind::Digit, 6, 2, 1 },
    { "=", Action::Equals, ButtonKind::Equals, 6, 3, 1 }
};

// Number of calculator buttons
static const int BUTTON_COUNT = static_cast<int>(sizeof(BUTTONS) / sizeof(BUTTONS[0]));

// Shortcut keys shown on the bottom border
static const char *const SHORTCUT_KEYS[] = { "F8", "F9", "F10" };

// Shortcut descriptions shown on the bottom border
static const char *const SHORTCUT_LABELS[] = { "About", "Help", "Exit" };

// Number of shortcuts on the bottom border
static const int SHORTCUT_COUNT = 3;

// Help dialog text
static const char *const HELP_LINES[] =
{
    "Keyboard:",
    "  0-9 .          Digits and decimal point",
    "  + - * /        Add, subtract, multiply, divide",
    "  ( )            Parentheses",
    "  Enter or =     Calculate result",
    "  %              Percent",
    "  N              Change sign (+/-)",
    "  Q              Square (x²)",
    "  S              Square root (√x)",
    "  R              Reciprocal (1/x)",
    "  Backspace      Delete last digit",
    "  Delete or E    Clear entry (CE)",
    "  Esc or C       Clear all (C)",
    "",
    "Mouse:",
    "  Click calculator buttons and shortcut labels.",
    "",
    "  F8 About    F9 Help    F10 Exit"
};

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

// Style of a button that was just pressed
static const Style STYLE_PRESSED(FG_BRIGHT_WHITE, BG_GREEN, true);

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

            return hover ? Style(FG_BRIGHT_WHITE, BG_BRIGHT_BLUE, true) : Style(FG_BRIGHT_WHITE, BG_BLUE, true);

        case ButtonKind::Clear:

            return hover ? Style(FG_BRIGHT_WHITE, BG_BRIGHT_RED, true) : Style(FG_BRIGHT_WHITE, BG_RED, true);

        case ButtonKind::Equals:

            return hover ? Style(FG_BRIGHT_WHITE, BG_MAGENTA, true) : Style(FG_BRIGHT_WHITE, BG_YELLOW, true);
    }

    return STYLE_BASE;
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
 * Creates the application.
 */
App::App()
    : dialog(DialogType::None), running(false), tooSmall(false), buttonHeight(1), hoverButton(-1), hoverClose(false),
      hoverShortcut(-1), flashButton(-1)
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

    int horizontalGap = innerWidth >= GRID_COLUMNS * 9 + (GRID_COLUMNS - 1) * 2 ? 2 : 1;
    int buttonWidth = std::min(MAX_BUTTON_WIDTH, (innerWidth - (GRID_COLUMNS - 1) * horizontalGap) / GRID_COLUMNS);

    if (buttonWidth < MIN_BUTTON_WIDTH)
    {
        return;
    }

    tooSmall = false;
    int totalWidth = GRID_COLUMNS * buttonWidth + (GRID_COLUMNS - 1) * horizontalGap;
    int left = (width - totalWidth) / 2;
    int top = (height - totalHeight) / 2;
    displayRect = { left, top, totalWidth, DISPLAY_HEIGHT };
    int gridTop = top + DISPLAY_HEIGHT + 1;

    for (int index = 0; index < BUTTON_COUNT; index++)
    {
        const ButtonDef &def = BUTTONS[index];
        Rect &rect = buttonRects[static_cast<size_t>(index)];
        rect.x = left + def.column * (buttonWidth + horizontalGap);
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

    // Buttons
    for (int index = 0; index < BUTTON_COUNT; index++)
    {
        const ButtonDef &def = BUTTONS[index];
        const Rect &rect = buttonRects[static_cast<size_t>(index)];
        Style style = buttonStyle(def.kind, index == hoverButton && dialog == DialogType::None);

        if (index == flashButton)
        {
            style = STYLE_PRESSED;
        }

        screen.fillRect(rect.x, rect.y, rect.w, rect.h, style);
        std::string label = def.label_ptr;
        int labelX = rect.x + (rect.w - utf8Length(label)) / 2;
        screen.putText(labelX, rect.y + rect.h / 2, label, style);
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
        lines.push_back("Standard terminal calculator");
        lines.push_back("");
        lines.push_back("Version " + getVersionString());
        lines.push_back("");
        lines.push_back(std::string("Copyright © ") + APP_COPYRIGHT);
    }
    else
    {
        title = " Help ";

        for (const char *line_ptr : HELP_LINES)
        {
            lines.push_back(line_ptr);
        }
    }

    std::string closeLabel = "[ CLOSE ]";
    int contentWidth = utf8Length(title) + 4;

    for (const std::string &line : lines)
    {
        contentWidth = std::max(contentWidth, utf8Length(line));
    }

    int dialogWidth = contentWidth + 6;
    int dialogHeight = static_cast<int>(lines.size()) + 6;
    int dialogX = (screen.width() - dialogWidth) / 2;
    int dialogY = (screen.height() - dialogHeight) / 2;
    screen.fillRect(dialogX, dialogY, dialogWidth, dialogHeight, STYLE_DIALOG);
    screen.drawBox(dialogX, dialogY, dialogWidth, dialogHeight, STYLE_DIALOG_BORDER, BoxType::Double);
    screen.putText(dialogX + (dialogWidth - utf8Length(title)) / 2, dialogY, title, STYLE_DIALOG_TITLE);

    for (size_t index = 0; index < lines.size(); index++)
    {
        const std::string &line = lines[index];
        int x = dialogX + 3;

        if (centered)
        {
            x = dialogX + (dialogWidth - utf8Length(line)) / 2;
        }

        Style style = (centered && index == 0) ? STYLE_DIALOG_TITLE : STYLE_DIALOG;
        screen.putText(x, dialogY + 2 + static_cast<int>(index), line, style);
    }

    closeRect.w = utf8Length(closeLabel);
    closeRect.h = 1;
    closeRect.x = dialogX + (dialogWidth - closeRect.w) / 2;
    closeRect.y = dialogY + dialogHeight - 3;
    screen.putText(closeRect.x, closeRect.y, closeLabel, hoverClose ? STYLE_CLOSE_HOVER : STYLE_CLOSE);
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

        return false;
    }

    Action action = keyToAction(key);

    if (action == Action::None)
    {
        return false;
    }

    performAction(action);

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
        performAction(BUTTONS[hoverButton].action);

        return true;
    }

    return changed;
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

    if (actionIndex >= digit0Index && actionIndex <= digit9Index)
    {
        calculator.inputDigit(static_cast<char>('0' + actionIndex - digit0Index));
    }
    else
    {
        switch (action)
        {
            case Action::Dot:
                calculator.inputDot();
                break;

            case Action::Add:
                calculator.inputOperator('+');
                break;

            case Action::Subtract:
                calculator.inputOperator('-');
                break;

            case Action::Multiply:
                calculator.inputOperator('*');
                break;

            case Action::Divide:
                calculator.inputOperator('/');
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

            case Action::Negate:
                calculator.negate();
                break;

            case Action::Square:
                calculator.square();
                break;

            case Action::SquareRoot:
                calculator.squareRoot();
                break;

            case Action::Reciprocal:
                calculator.reciprocal();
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

            default:
                break;
        }
    }

    for (int index = 0; index < BUTTON_COUNT; index++)
    {
        if (BUTTONS[index].action == action)
        {
            flashButton = index;
            flashStart = std::chrono::steady_clock::now();
            break;
        }
    }
}
