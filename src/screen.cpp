#include "screen.hpp"

/*
 * Returns the byte length of a UTF-8 character from its lead byte.
 *
 * Parameters:
 * - lead: First byte of the character.
 *
 * Returns: Number of bytes (1 to 4).
 */
static size_t utf8CharBytes(unsigned char lead)
{
    if (lead < 0x80)
    {
        return 1;
    }

    if ((lead & 0xE0) == 0xC0)
    {
        return 2;
    }

    if ((lead & 0xF0) == 0xE0)
    {
        return 3;
    }

    if ((lead & 0xF8) == 0xF0)
    {
        return 4;
    }

    return 1;
}

/*
 * Counts the number of characters (code points) in a UTF-8 string.
 *
 * Parameters:
 * - text: UTF-8 string.
 *
 * Returns: Number of characters.
 */
int utf8Length(const std::string &text)
{
    int count = 0;
    size_t index = 0;

    while (index < text.size())
    {
        index += utf8CharBytes(static_cast<unsigned char>(text[index]));
        count++;
    }

    return count;
}

/*
 * Returns the last characters of a UTF-8 string.
 *
 * Parameters:
 * - text: UTF-8 string.
 * - count: Number of characters to keep.
 *
 * Returns: Substring containing at most count trailing characters.
 */
std::string utf8Tail(const std::string &text, int count)
{
    int skip = utf8Length(text) - count;
    size_t index = 0;

    while (skip > 0 && index < text.size())
    {
        index += utf8CharBytes(static_cast<unsigned char>(text[index]));
        skip--;
    }

    return text.substr(index);
}

/*
 * Creates an empty screen buffer.
 */
Screen::Screen() : columns(0), rows(0), fullRedraw(true)
{
}

/*
 * Changes the buffer size and forces a full repaint.
 *
 * Parameters:
 * - newWidth: Number of columns.
 * - newHeight: Number of rows.
 */
void Screen::resize(int newWidth, int newHeight)
{
    if (newWidth == columns && newHeight == rows)
    {
        return;
    }

    columns = newWidth > 0 ? newWidth : 1;
    rows = newHeight > 0 ? newHeight : 1;
    cells.assign(static_cast<size_t>(columns * rows), Cell());
    previous.assign(static_cast<size_t>(columns * rows), Cell());
    fullRedraw = true;
}

/*
 * Returns the buffer width.
 *
 * Returns: Number of columns.
 */
int Screen::width() const
{
    return columns;
}

/*
 * Returns the buffer height.
 *
 * Returns: Number of rows.
 */
int Screen::height() const
{
    return rows;
}

/*
 * Forces the next render to repaint every cell.
 */
void Screen::invalidate()
{
    fullRedraw = true;
}

/*
 * Returns the cell at a position or nullptr when outside the buffer.
 *
 * Parameters:
 * - x: Column.
 * - y: Row.
 *
 * Returns: Pointer to the cell or nullptr.
 */
Cell *Screen::cellAt(int x, int y)
{
    if (x < 0 || y < 0 || x >= columns || y >= rows)
    {
        return nullptr;
    }

    return &cells[static_cast<size_t>(y * columns + x)];
}

/*
 * Fills the whole buffer with spaces.
 *
 * Parameters:
 * - style: Style of the cleared cells.
 */
void Screen::clear(const Style &style)
{
    for (Cell &cell : cells)
    {
        cell.text = " ";
        cell.style = style;
    }
}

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
int Screen::putText(int x, int y, const std::string &text, const Style &style)
{
    size_t index = 0;
    int column = x;

    while (index < text.size())
    {
        size_t length = utf8CharBytes(static_cast<unsigned char>(text[index]));
        Cell *cell_ptr = cellAt(column, y);

        if (cell_ptr != nullptr)
        {
            cell_ptr->text = text.substr(index, length);
            cell_ptr->style = style;
        }

        index += length;
        column++;
    }

    return column - x;
}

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
void Screen::fillRect(int x, int y, int w, int h, const Style &style)
{
    for (int row = y; row < y + h; row++)
    {
        for (int column = x; column < x + w; column++)
        {
            Cell *cell_ptr = cellAt(column, row);

            if (cell_ptr != nullptr)
            {
                cell_ptr->text = " ";
                cell_ptr->style = style;
            }
        }
    }
}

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
void Screen::drawBox(int x, int y, int w, int h, const Style &style, BoxType type)
{
    if (w < 2 || h < 2)
    {
        return;
    }

    bool isDouble = type == BoxType::Double;
    std::string horizontal = isDouble ? "═" : "─";
    std::string vertical = isDouble ? "║" : "│";

    for (int column = x + 1; column < x + w - 1; column++)
    {
        putText(column, y, horizontal, style);
        putText(column, y + h - 1, horizontal, style);
    }

    for (int row = y + 1; row < y + h - 1; row++)
    {
        putText(x, row, vertical, style);
        putText(x + w - 1, row, vertical, style);
    }

    putText(x, y, isDouble ? "╔" : "┌", style);
    putText(x + w - 1, y, isDouble ? "╗" : "┐", style);
    putText(x, y + h - 1, isDouble ? "╚" : "└", style);
    putText(x + w - 1, y + h - 1, isDouble ? "╝" : "┘", style);
}

/*
 * Builds the SGR escape sequence for a style.
 *
 * Parameters:
 * - style: Style to encode.
 *
 * Returns: Escape sequence string.
 */
static std::string styleSequence(const Style &style)
{
    std::string sequence = "\x1b[0;";

    if (style.bold)
    {
        sequence += "1;";
    }

    sequence += std::to_string(style.fg) + ";" + std::to_string(style.bg) + "m";

    return sequence;
}

/*
 * Builds the escape sequences that bring the terminal up to date.
 *
 * Returns: Output to write to the terminal.
 */
std::string Screen::render()
{
    std::string output;
    output.reserve(static_cast<size_t>(columns * rows * 2));
    Style current;
    bool styleKnown = false;
    int cursorX = -1;
    int cursorY = -1;

    for (int row = 0; row < rows; row++)
    {
        for (int column = 0; column < columns; column++)
        {
            size_t index = static_cast<size_t>(row * columns + column);
            const Cell &cell = cells[index];

            if (!fullRedraw && cell == previous[index])
            {
                continue;
            }

            if (cursorX != column || cursorY != row)
            {
                output += "\x1b[" + std::to_string(row + 1) + ";" + std::to_string(column + 1) + "H";
            }

            if (!styleKnown || cell.style != current)
            {
                output += styleSequence(cell.style);
                current = cell.style;
                styleKnown = true;
            }

            output += cell.text;
            cursorX = column + 1;
            cursorY = row;
            previous[index] = cell;
        }
    }

    if (!output.empty())
    {
        output += "\x1b[0m";
    }

    fullRedraw = false;

    return output;
}
