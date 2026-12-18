#ifndef TCALC_SCREEN_HPP
#define TCALC_SCREEN_HPP

#include <string>
#include <vector>

// ANSI SGR color codes for foreground (30-39, 90-97) and background (40-49, 100-107)
enum AnsiColor
{
    FG_BLACK = 30,           // Black text
    FG_RED = 31,             // Red text
    FG_GREEN = 32,           // Green text
    FG_YELLOW = 33,          // Yellow text
    FG_BLUE = 34,            // Blue text
    FG_CYAN = 36,            // Cyan text
    FG_WHITE = 37,           // White (light gray) text
    FG_DEFAULT = 39,         // Terminal default text color
    FG_GRAY = 90,            // Gray (bright black) text
    FG_BRIGHT_RED = 91,      // Bright red text
    FG_BRIGHT_GREEN = 92,    // Bright green text
    FG_BRIGHT_YELLOW = 93,   // Bright yellow text
    FG_BRIGHT_CYAN = 96,     // Bright cyan text
    FG_BRIGHT_WHITE = 97,    // Bright white text
    BG_BLACK = 40,           // Black background
    BG_RED = 41,             // Red background
    BG_GREEN = 42,           // Green background
    BG_YELLOW = 43,          // Yellow background
    BG_BLUE = 44,            // Blue background
    BG_MAGENTA = 45,         // Magenta background
    BG_CYAN = 46,            // Cyan background
    BG_WHITE = 47,           // White (light gray) background
    BG_DEFAULT = 49,         // Terminal default background
    BG_GRAY = 100,           // Gray (bright black) background
    BG_BRIGHT_RED = 101,     // Bright red background
    BG_BRIGHT_YELLOW = 103,  // Bright yellow background
    BG_BRIGHT_BLUE = 104,    // Bright blue background
    BG_BRIGHT_CYAN = 106,    // Bright cyan background
    BG_BRIGHT_WHITE = 107    // Bright white background
};

// Visual attributes of one screen cell
struct Style
{
    int fg = FG_DEFAULT;     // Foreground color code
    int bg = BG_DEFAULT;     // Background color code
    bool bold = false;       // Bold text flag

    Style() = default;

    Style(int foreground, int background, bool isBold = false) : fg(foreground), bg(background), bold(isBold)
    {
    }

    bool operator==(const Style &other) const
    {
        return fg == other.fg && bg == other.bg && bold == other.bold;
    }

    bool operator!=(const Style &other) const
    {
        return !(*this == other);
    }
};

// One character cell of the screen buffer
struct Cell
{
    std::string text = " ";  // UTF-8 encoded character shown in the cell
    Style style;             // Cell colors and attributes

    bool operator==(const Cell &other) const
    {
        return text == other.text && style == other.style;
    }
};

// Line set used when drawing boxes
enum class BoxType
{
    Single,                  // Single line box
    Double                   // Double line box
};

/*
 * Counts the number of characters (code points) in a UTF-8 string.
 *
 * Parameters:
 * - text: UTF-8 string.
 *
 * Returns: Number of characters.
 */
int utf8Length(const std::string &text);

/*
 * Returns the last characters of a UTF-8 string.
 *
 * Parameters:
 * - text: UTF-8 string.
 * - count: Number of characters to keep.
 *
 * Returns: Substring containing at most count trailing characters.
 */
std::string utf8Tail(const std::string &text, int count);

// Off-screen character buffer rendered to the terminal with minimal updates
class Screen
{
public:
    Screen();

    /*
     * Changes the buffer size and forces a full repaint.
     *
     * Parameters:
     * - newWidth: Number of columns.
     * - newHeight: Number of rows.
     */
    void resize(int newWidth, int newHeight);

    /*
     * Returns the buffer width.
     *
     * Returns: Number of columns.
     */
    int width() const;

    /*
     * Returns the buffer height.
     *
     * Returns: Number of rows.
     */
    int height() const;

    /*
     * Forces the next render to repaint every cell.
     */
    void invalidate();

    /*
     * Fills the whole buffer with spaces.
     *
     * Parameters:
     * - style: Style of the cleared cells.
     */
    void clear(const Style &style);

    /*
     * Writes text at a position, clipped to the buffer.
     *
     * Parameters:
     * - x: Start column.
     * - y: Row.
     * - text: UTF-8 text.
     * - style: Text style.
     *
     * Returns: Number of characters advanced.
     */
    int putText(int x, int y, const std::string &text, const Style &style);

    /*
     * Fills a rectangle with spaces.
     *
     * Parameters:
     * - x: Left column.
     * - y: Top row.
     * - w: Width.
     * - h: Height.
     * - style: Fill style.
     */
    void fillRect(int x, int y, int w, int h, const Style &style);

    /*
     * Draws a box outline.
     *
     * Parameters:
     * - x: Left column.
     * - y: Top row.
     * - w: Width (at least 2).
     * - h: Height (at least 2).
     * - style: Line style.
     * - type: Single or double lines.
     */
    void drawBox(int x, int y, int w, int h, const Style &style, BoxType type);

    /*
     * Builds the escape sequences that bring the terminal up to date.
     *
     * Returns: Output to write to the terminal.
     */
    std::string render();

private:
    /*
     * Returns the cell at a position or nullptr when outside the buffer.
     *
     * Parameters:
     * - x: Column.
     * - y: Row.
     *
     * Returns: Pointer to the cell or nullptr.
     */
    Cell *cellAt(int x, int y);

    int columns;                 // Buffer width
    int rows;                    // Buffer height
    std::vector<Cell> cells;     // Current frame
    std::vector<Cell> previous;  // Frame last sent to the terminal
    bool fullRedraw;             // True when every cell must be sent
};

#endif
